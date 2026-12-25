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

    // Resolve all links together. A later move can lift an entire subtree
    // out of the way of an earlier move. Retry only the weakest conflicting
    // link, retaining earlier alternatives for the same command.
    std::vector<int> path;
    std::vector<int> seen(count);
    const auto resolveConflict = [&]() {
        for (int start = 0; start < count; ++start) {
            path.clear();
            std::ranges::fill(seen, -1);
            int current = start;
            while (current >= 0 && seen[current] < 0) {
                seen[current] = static_cast<int>(path.size());
                path.push_back(current);
                current = links[current].back().anchor;
            }
            if (current < 0) continue;
            const int first = seen[current];
            int weakest = -1;
            for (int i = first; i < static_cast<int>(path.size()); ++i) {
                const auto id = path[i];
                const auto rank = links[id].back().priority;
                if (rank && (weakest < 0 || rank < links[weakest].back().priority))
                    weakest = id;
            }
            // The caller supplies an acyclic base catalog.
            if (weakest < 0) return false;
            reject(weakest, L"circular placement");
            links[weakest].pop_back();
            return true;
        }
        return false;
    };
    while (resolveConflict()) {}

    struct Attachments {
        std::vector<int> before, after, first, children, last;
    };
    std::vector<Attachments> attached(count);
    std::vector<int> order;
    for (int i = 0; i < count; ++i) order.push_back(i);
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
        return links[a].back().priority < links[b].back().priority;
    });
    std::vector<int> roots;
    for (int i : order) {
        const auto& link = links[i].back();
        tree.nodes[i].moved = link.customPlacement;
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
    const auto emit = [&](auto&& self, int i, int group, std::vector<int>& list) -> void {
        auto& node = tree.nodes[i];
        node.group = group;
        for (int child : attached[i].before) self(self, child, group, list);
        list.push_back(i);
        for (int child : attached[i].first) self(self, child, group, node.children);
        for (int child : attached[i].children) self(self, child, group, node.children);
        for (int child : attached[i].last) self(self, child, group, node.children);
        for (int child : attached[i].after) self(self, child, group, list);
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
