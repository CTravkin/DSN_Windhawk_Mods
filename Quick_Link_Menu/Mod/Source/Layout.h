// A sibling depends on its anchor's final parent, not its original parent.
// Fixed catalog positions form a valid forest and are the last fallback.
namespace Layout {
enum class Position { Default, Before, After, FirstChild, LastChild };
enum class Source { Builtin, Custom };

struct Id {
    std::wstring_view value;
    Source source{Source::Builtin};
    bool operator==(const Id&) const = default;
};

struct Item {
    Id id;
    int parent;
    int group;
};

struct Rule {
    Id item;
    Position position;
    Id anchor;
    std::wstring name;
    bool separator{};
};

struct Node {
    std::vector<int> children;
    std::wstring name;
    int group{};
    bool moved{};
    bool separator{};
};

struct Tree {
    std::vector<int> roots;
    std::vector<Node> nodes;
};

struct Link {
    Position position;
    int anchor;
    size_t priority;
    bool customPlacement;
};

template<typename Reject>
Tree Arrange(std::span<const Item> items, std::span<const Rule> initial,
             std::span<const Rule> overrides, Reject reject) {
    const int count = static_cast<int>(items.size());
    Tree tree;
    tree.nodes.resize(count);
    std::vector<std::vector<Link>> links(count);
    for (int i = 0; i < count; ++i)
        links[i].push_back({Position::Default, items[i].parent, 0, false});
    const auto find = [&](Id id) -> int {
        if (id.value.empty()) return -1;
        const auto it = std::ranges::find(items, id, &Item::id);
        return it == items.end() ? -1 : static_cast<int>(it - items.begin());
    };
    size_t priority = 0;
    const auto apply = [&](std::span<const Rule> rules, bool explicitRule) {
        for (auto const& rule : rules) {
            ++priority;
            const auto index = find(rule.item);
            if (index < 0) continue;
            auto& node = tree.nodes[index];
            if (!rule.name.empty()) node.name = rule.name;
            node.separator |= rule.separator;
            if (rule.position == Position::Default) continue;
            const auto anchor = find(rule.anchor);
            if (anchor < 0 || anchor == index) {
                reject(index, anchor < 0 ? L"unknown anchor" : L"self reference");
                continue;
            }
            links[index].push_back({rule.position, anchor, priority, explicitRule});
        }
    };
    apply(initial, false);
    apply(overrides, true);

    // Anchor references are not necessarily ordering constraints in the
    // same direction. A ring of sibling links with both directions has a
    // valid linear order. Emit it as one block at a member's catalog slot.
    std::vector<std::vector<int>> blocks(count);
    std::vector<Link> selected(count);
    std::vector<bool> inBlock(count);
    std::vector<size_t> choice(count);
    for (int i = 0; i < count; ++i) choice[i] = links[i].size() - 1;
    enum class RingResult { Resolved, Conflict, Pending };
    const auto orderRing = [&](std::span<const int> ring, bool allowFallback) {
        // Include all direct siblings targeting a ring member. Otherwise
        // emitting that member first can invert two "after" rules.
        std::vector<int> degree(count, -1), members(ring.begin(), ring.end());
        for (int i : ring) {
            if (selected[i].position != Position::Before && selected[i].position != Position::After)
                return RingResult::Conflict;
            degree[i] = 0;
        }
        for (int i = 0; i < count; ++i) {
            const auto& link = selected[i];
            if (degree[i] < 0 && (link.position == Position::Before || link.position == Position::After) &&
                degree[link.anchor] == 0) members.push_back(i);
        }
        std::ranges::sort(members, [&](int a, int b) { return selected[a].priority < selected[b].priority; });
        for (int i : members) degree[i] = 0;
        std::vector<std::vector<int>> successors(count);
        std::vector<int> before(count, -1), after(count, -1);
        const auto precedes = [&](int a, int b) {
            successors[a].push_back(b);
            ++degree[b];
        };
        for (int i : members) {
            const auto& link = selected[i];
            const bool left = link.position == Position::Before;
            int& previous = (left ? before : after)[link.anchor];
            if (previous >= 0) precedes(previous, i);
            previous = i;
            if (left) precedes(i, link.anchor);
            else precedes(link.anchor, i);
        }
        std::vector<int> sorted;
        while (sorted.size() < members.size()) {
            const auto ready = std::ranges::find(degree, 0);
            if (ready == degree.end()) return RingResult::Conflict;
            const int i = static_cast<int>(ready - degree.begin());
            sorted.push_back(i);
            degree[i] = -1;
            for (int j : successors[i]) --degree[j];
        }
        // The reference cycle itself has no external anchor. Prefer the
        // earliest catalog slot whose parent does not depend on this ring.
        int slot = count;
        for (int i : ring) {
            int parent = items[i].parent;
            // A path back to our own ring permanently rules out this
            // slot. A path into a different unresolved ring merely has
            // to wait, even if a later root slot is already available.
            int n = 0;
            while (parent >= 0 && n < count && !std::ranges::binary_search(ring, parent)) {
                parent = selected[parent].anchor;
                ++n;
            }
            if (parent < 0) {
                slot = i;
                break;
            }
            if (n == count && !allowFallback) return RingResult::Pending;
        }
        if (slot == count) return RingResult::Pending;
        blocks[slot] = std::move(sorted);
        for (int i : members) {
            inBlock[i] = i != slot;
            selected[i].anchor = i == slot ? items[i].parent : slot;
            selected[i].position = Position::Default;
            selected[i].priority = 0;
        }
        return RingResult::Resolved;
    };

    // Resolve all moves together so a descendant can first leave its
    // original branch. Only retry a weaker alternative on an actual cycle.
    std::vector<int> path, seen(count);
    const auto conflict = [&]() -> int {
        for (int i = 0; i < count; ++i) {
            selected[i] = links[i][choice[i]];
            blocks[i].clear();
            inBlock[i] = false;
        }
        const auto weakest = [&](std::span<const int> ring) {
            int candidate = -1;
            for (int i : ring) {
                if (choice[i] && (candidate < 0 || selected[i].priority < selected[candidate].priority))
                    candidate = i;
            }
            return candidate;
        };
        std::vector<std::vector<int>> pending;
        std::ranges::fill(seen, -1);
        for (int start = 0; start < count; ++start) {
            path.clear();
            int current = start;
            while (current >= 0 && seen[current] == -1) {
                seen[current] = static_cast<int>(path.size());
                path.push_back(current);
                current = selected[current].anchor;
            }
            if (current >= 0 && seen[current] >= 0) {
                auto ring = std::span(path).subspan(seen[current]);
                pending.emplace_back(ring.begin(), ring.end());
                std::ranges::sort(pending.back());
            }
            for (int i : path) seen[i] = -2;
        }
        // Prefer the first catalog slot independently of traversal order.
        // Only take a later slot if no preferred slot can be resolved.
        std::ranges::sort(pending, {}, [](const auto& ring) { return ring.front(); });
        bool allowFallback = false;
        while (!pending.empty()) {
            bool resolved = false;
            for (auto it = pending.begin(); it != pending.end(); ++it) {
                const auto result = orderRing(*it, allowFallback);
                if (result == RingResult::Conflict) return weakest(*it);
                if (result == RingResult::Pending) continue;
                pending.erase(it);
                resolved = true;
                break;
            }
            if (!resolved && allowFallback) return weakest(pending.front());
            allowFallback = !resolved;
        }
        return -1;
    };
    // A cycle can force several commands back to their original parent.
    // Reconsider rules in descending priority. A stronger rule may need
    // a weaker one to use an earlier anchor, not just its original slot.
    if (conflict() >= 0) {
        std::vector<std::pair<int, size_t>> rules;
        for (int i = 0; i < count; ++i)
            for (size_t j = 1; j < links[i].size(); ++j) rules.emplace_back(i, j);
        std::ranges::sort(rules, [&](auto a, auto b) {
            return links[a.first][a.second].priority > links[b.first][b.second].priority;
        });

        // Start with a valid forest, keeping compatible sibling rings.
        for (int i = conflict(); i >= 0; i = conflict()) --choice[i];
        for (auto [i, candidate] : rules) {
            if (candidate <= choice[i]) continue;
            auto previous = choice;
            choice[i] = candidate;
            const auto limit = links[i][candidate].priority;
            int blocked = conflict();
            while (blocked >= 0 && links[blocked][choice[blocked]].priority < limit) {
                --choice[blocked];
                blocked = conflict();
            }
            if (blocked < 0) continue;

            // A catalog fallback itself can point into the cycle. Search
            // for an escape to a root through still undecided alternatives.
            // Never replace a previously accepted, higher-priority rule.
            choice = previous;
            choice[i] = candidate;
            std::vector<int> queue{i}, from(count, -1);
            std::vector<size_t> via(count);
            from[i] = i;
            bool escaped = false;
            for (size_t q = 0; q < queue.size() && !escaped; ++q) {
                const int v = queue[q];
                const bool fixed = links[v][choice[v]].priority >= limit;
                for (size_t n = fixed ? choice[v] + 1 : links[v].size(); n > 0; --n) {
                    const auto& edge = links[v][n - 1];
                    if (!fixed && edge.priority >= limit) continue;
                    if (edge.anchor < 0) {
                        choice[v] = n - 1;
                        for (int k = v; k != i; k = from[k]) choice[from[k]] = via[k];
                        escaped = true;
                        break;
                    }
                    if (from[edge.anchor] < 0) {
                        from[edge.anchor] = v;
                        via[edge.anchor] = n - 1;
                        queue.push_back(edge.anchor);
                    }
                    if (fixed) break;
                }
            }
            if (!escaped || conflict() >= 0) choice = std::move(previous);
        }
        for (auto [i, candidate] : rules)
            if (candidate > choice[i]) reject(i, L"circular placement");
        conflict();
    }

    struct Attachments {
        std::vector<int> before, after, first, children, last;
    };
    std::vector<Attachments> attached(count);
    std::vector<int> order;
    for (int i = 0; i < count; ++i) order.push_back(i);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        return selected[a].priority < selected[b].priority;
    });
    std::vector<int> roots;
    for (int i : order) {
        const auto& link = selected[i];
        tree.nodes[i].moved = link.customPlacement;
        if (inBlock[i]) continue; // Emitted by the ring's catalog slot.
        if (link.anchor < 0) roots.push_back(i);
        else {
            auto& anchor = attached[link.anchor];
            switch (link.position) {
            case Position::Before: anchor.before.push_back(i); break;
            case Position::After: anchor.after.push_back(i); break;
            case Position::FirstChild: anchor.first.push_back(i); break;
            case Position::Default: anchor.children.push_back(i); break;
            case Position::LastChild: anchor.last.push_back(i); break;
            }
        }
    }
    const auto emitItem = [&](auto&& self, int i, int group, std::vector<int>& list) {
        auto& node = tree.nodes[i];
        node.group = group;
        for (int child : attached[i].before) self(self, child, group, list);
        list.push_back(i);
        for (int child : attached[i].first) self(self, child, group, node.children);
        for (int child : attached[i].children) self(self, child, group, node.children);
        for (int child : attached[i].last) self(self, child, group, node.children);
        for (int child : attached[i].after) self(self, child, group, list);
    };
    const auto emit = [&](auto&& self, int i, int group, std::vector<int>& list) -> void {
        if (blocks[i].empty()) emitItem(self, i, group, list);
        else for (int member : blocks[i]) emitItem(self, member, group, list);
    };
    for (int root : roots) emit(emit, root, items[root].group, tree.roots);
    return tree;
}

bool ActionEnabled(const Node& node, bool inherited, bool enabled) {
    return enabled && (inherited || node.moved);
}

bool NeedsSeparator(int previousGroup, const Node& node) {
    return previousGroup >= 0 && (node.separator || previousGroup != node.group);
}
} // namespace Layout
