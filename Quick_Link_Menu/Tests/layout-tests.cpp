#include <algorithm>
#include <array>
#include <cassert>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "../Mod/Source/Layout.h"

using namespace Layout;
using enum Position;

int main() {
    constexpr Id a{L"a"}, b{L"b"}, c{L"c"}, x{L"x"}, u{L"a", Source::Custom};
    constexpr Item base[] = {{a,-1,0}, {b,-1,0}, {c,-1,1}, {x,-1,1}, {u,-1,2}};
    const auto build = [&](std::initializer_list<Rule> rules,
                           std::initializer_list<Rule> initial = {}) {
        auto tree = Arrange(base, initial, rules, [](int, auto) {});
        std::vector<int> seen(5);
        const auto check = [&](auto&& self, const std::vector<int>& list, int depth) -> void {
            for (int i : list) {
                assert(depth <= static_cast<int>(seen.size()) && ++seen[i] == 1);
                self(self, tree.nodes[i].children, depth + 1);
            }
        };
        check(check, tree.roots, 1);
        assert(std::ranges::count(seen, 1) == 5);
        return tree;
    };
    using List = std::vector<int>;
    assert(build({}).roots == List({0,1,2,3,4}));
    assert(build({{a,After,x},{b,After,x},{c,After,x}}).roots == List({3,0,1,2,4}));
    assert(build({{c,Before,x},{a,Before,x},{b,Before,x}}).roots == List({2,0,1,3,4}));
    assert(build({{a,After,b},{b,After,c}}).roots == List({2,1,0,3,4}));
    assert(build({{b,After,c},{a,After,b}}).roots == List({2,1,0,3,4}));
    assert(build({{a,After,b},{b,Before,a}}).roots == List({1,0,2,3,4}));
    assert(build({{a,Before,b},{a,After,b}}).roots == List({1,0,2,3,4}));
    assert(build({{a,After,b},{a,Before,b}}).roots == List({0,1,2,3,4}));
    assert(build({{a,After,b},{b,After,a}}).roots == List({0,1,2,3,4}));
    assert(build({{a,After,u}},{{u,After,a}}).roots == List({1,2,3,4,0}));
    assert(build({{a,LastChild,u}},{{u,LastChild,a}}).nodes[4].children == List({0}));
    auto tree = build({{a,Default,{},L"one",true},{a,LastChild,b},{a,LastChild,x},{a,LastChild,a,L"two"},
                       {a,After,{L"missing",Source::Custom}}});
    assert(tree.nodes[0].name == L"two" && tree.nodes[0].separator);
    assert(tree.nodes[3].children == List({0}) && tree.nodes[0].group == 1);
    assert(!NeedsSeparator(-1,tree.nodes[0]) && NeedsSeparator(1,tree.nodes[0]));
    assert(NeedsSeparator(1,tree.nodes[1]) && !NeedsSeparator(0,tree.nodes[1]));
    assert(build({{a,LastChild,b},{b,LastChild,c},{c,LastChild,x}}).nodes[0].moved);
    assert(build({{a,LastChild,b},{b,LastChild,c},{c,LastChild,x},{b,After,x}}).nodes[0].moved);
    constexpr Item branches[] = {{a,-1,0},{b,0,0},{c,0,0},{x,-1,1}};
    auto nested = [&](std::initializer_list<Rule> rules) {
        return Arrange(branches, {}, rules, [](int, auto) {});
    };
    assert(nested({{a,LastChild,b}}).roots == List({0,3}));
    auto lifted = nested({{a,LastChild,b},{b,LastChild,x}});
    assert(lifted.roots == List({3}) && lifted.nodes[3].children == List({1}));
    assert(lifted.nodes[1].children == List({0}) && lifted.nodes[0].children == List({2}));
    assert(nested({{a,LastChild,b},{b,After,x}}).nodes[1].children == List({0}));
    assert(nested({{x,LastChild,a}}).nodes[0].children == List({1,2,3}));
    assert(nested({{x,FirstChild,a}}).nodes[0].children == List({3,1,2}));
    assert(nested({{x,FirstChild,a},{x,LastChild,a}}).nodes[0].children == List({1,2,3}));
    assert(nested({{x,LastChild,a},{x,FirstChild,a},{x,FirstChild,x}}).nodes[0].children == List({3,1,2}));
    assert(nested({{b,LastChild,a},{c,FirstChild,a}}).nodes[0].children == List({2,1}));
    auto moved = nested({{x,FirstChild,b}});
    assert(!ActionEnabled(moved.nodes[0],false,true));
    assert(!ActionEnabled(moved.nodes[1],false,true));
    assert(!ActionEnabled(moved.nodes[2],false,true));
    assert(ActionEnabled(moved.nodes[3],false,true));
    assert(!ActionEnabled(moved.nodes[3],false,false));
    auto missing = nested({{x,After,u,L"Still here"}});
    assert(!missing.nodes[3].moved && missing.nodes[3].name == L"Still here");

    // Children at either end retain rule order, even on a new branch.
    constexpr Id d{L"d"}, parent{L"parent"}, y{L"y"};
    constexpr Item menu[] = {{parent,-1,0},{a,-1,1},{b,-1,1},{c,-1,1},{d,-1,1},{x,0,0},{y,0,0}};
    const Rule groups[] = {{d,LastChild,parent},{c,LastChild,parent},{b,FirstChild,parent},
                           {a,FirstChild,parent},{b,Default,{},L"&Beta"},{x,Default,{},L"",true}};
    const auto fail = [](int, auto) { assert(false); };
    const Rule redundant[] = {{a,Before,b},{b,After,c},{c,Before,a}};
    std::array permutation{0,1,2};
    do {
        const Rule rules[] = {redundant[permutation[0]], redundant[permutation[1]], redundant[permutation[2]]};
        const auto result = Arrange(base, {}, rules, fail);
        assert(result.roots == List({2,0,1,3,4}));
        for (int i : {0,1,2}) assert(result.nodes[i].moved);
    } while (std::next_permutation(permutation.begin(), permutation.end()));
    const Rule shared[] = {{b,Before,a},{a,After,b},{c,After,b}};
    assert(Arrange(base, {}, shared, fail).roots == List({1,0,2,3,4}));
    const Rule mirror[] = {{b,After,a},{c,Before,b},{a,Before,b}};
    assert(Arrange(base, {}, mirror, fail).roots == List({2,0,1,3,4}));
    constexpr Item deep[] = {{c,-1,0},{a,0,0},{b,1,0}};
    const Rule rings[] = {{a,Before,b},{b,After,c},{c,Before,a},{parent,After,d},{d,Before,parent},{x,After,a}};
    constexpr Item early[] = {{x,-1,0},{d,-1,1},{parent,-1,1},{a,2,1},{b,2,1},{c,2,1}};
    constexpr Item late[] = {{d,-1,1},{parent,-1,1},{a,1,1},{b,1,1},{c,1,1},{x,-1,0}};
    const auto firstEntry = Arrange(early, {}, rings, fail);
    const auto lastEntry = Arrange(late, {}, rings, fail);
    assert(firstEntry.roots == List({1,2}) && lastEntry.roots == List({0,1}));
    const auto checkChildren = [&](const auto& catalog, const auto& children) {
        assert(children.size() == 4 && catalog[children[0]].id == c && catalog[children[1]].id == a);
        assert(catalog[children[2]].id == b || catalog[children[3]].id == b);
        assert(catalog[children[2]].id == x || catalog[children[3]].id == x);
    };
    checkChildren(early, firstEntry.nodes[2].children);
    checkChildren(late, lastEntry.nodes[1].children);
    const Rule crossLevel[] = {{parent,Before,d},{d,After,parent},{a,Before,b},{b,After,a},{x,After,a}};
    constexpr Item entryFirst[] = {{x,-1,0},{parent,-1,1},{a,1,1},{d,-1,1},{b,-1,2}};
    constexpr Item entryLast[] = {{parent,-1,1},{a,0,1},{d,-1,1},{b,-1,2},{x,-1,0}};
    const auto firstCross = Arrange(entryFirst, {}, crossLevel, fail);
    const auto lastCross = Arrange(entryLast, {}, crossLevel, fail);
    assert(firstCross.roots == List({1,3}) && firstCross.nodes[1].children == List({2,4,0}));
    assert(lastCross.roots == List({0,2}) && lastCross.nodes[0].children == List({1,3,4}));
    constexpr Item forced[] = {{parent,-1,0},{a,0,0},{x,-1,1},{c,2,1},{d,-1,1},{b,-1,2}};
    const Rule dependent[] = {{a,Before,b},{b,After,a},{c,Before,d},{d,After,c},
                              {parent,FirstChild,c},{x,LastChild,c}};
    const auto fallback = Arrange(forced, {}, dependent, fail);
    assert(fallback.roots == List({3,4}) && fallback.nodes[3].children == List({0,2}));
    assert(fallback.nodes[0].children == List({1,5}));
    constexpr Item sameParent[] = {{parent,-1,0},{a,0,0},{b,0,0},{c,0,0}};
    assert(Arrange(sameParent, {}, shared, fail).nodes[0].children == List({2,1,3}));
    const Rule rotation[] = {{b,FirstChild,c},{a,FirstChild,b},{c,FirstChild,a}};
    List discarded;
    const auto rotated = Arrange(deep, {}, rotation, [&](int i, auto) { discarded.push_back(i); });
    assert(discarded == List({0}) && rotated.roots == List({0}));
    assert(rotated.nodes[0].children == List({2}) && rotated.nodes[2].children == List({1}));
    const Rule reorder[] = {{c,FirstChild,a},{a,After,c}};
    List invalid;
    const auto restored = Arrange(branches, {}, reorder, [&](int i, auto) { invalid.push_back(i); });
    assert(invalid == List({0}) && restored.nodes[0].children == List({2,1}));
    assert(restored.nodes[2].moved && !restored.nodes[0].moved);
    // A later move can require an earlier placement of a different item.
    // System (d) owns Display (a); Explorer (parent) owns Desktop (b).
    constexpr Item desktop[] = {{d,-1,0},{a,0,0},{parent,-1,1},{b,2,1},{c,-1,1}};
    const Rule retries[] = {{b,FirstChild,d},{b,FirstChild,c},{a,FirstChild,b},
                            {c,FirstChild,a},{parent,FirstChild,a},{d,FirstChild,a}};
    List dropped;
    auto result = Arrange(desktop, {}, retries, [&](int i, auto) { dropped.push_back(i); });
    // Keeping the last move is possible: decline c -> a, use c as
    // the root, and retain b -> c, a -> b, parent -> a and d -> a.
    assert(dropped == List({4}));
    assert(result.roots == List({4}) && result.nodes[4].children == List({3}));
    assert(result.nodes[3].children == List({1}) && result.nodes[1].children == List({2,0}));
    // Without the last rule, b must instead use its earlier anchor d.
    result = Arrange(desktop, {}, std::span(retries).first(5), [](int i, auto) { assert(i == 3); });
    assert(result.roots == List({0}) && result.nodes[0].children == List({3}));
    assert(result.nodes[3].children == List({1}) && result.nodes[1].children == List({4,2}));
    const Rule withChildren[] = {{b,After,c},{c,Before,b},{x,LastChild,b}};
    const auto siblings = Arrange(branches, {}, withChildren, fail);
    assert(siblings.roots == List({0}) && siblings.nodes[0].children == List({2,1}));
    assert(siblings.nodes[1].children == List({3}));
    const auto full = Arrange(menu, {}, groups, fail);
    assert(full.roots == List({0}) && full.nodes[0].children == List({2,1,5,6,4,3}));
    assert(full.nodes[2].name == L"&Beta" && full.nodes[2].moved);
    assert(!full.nodes[5].moved && NeedsSeparator(0, full.nodes[5]));
    assert(!NeedsSeparator(-1, full.nodes[5]));
    const auto empty = Arrange(std::span(menu).first(5), {}, groups, fail);
    assert(empty.nodes[0].children == List({2,1,4,3}));
    const auto names = Arrange(menu, {}, std::span(groups).subspan(4, 1), fail);
    assert(names.nodes[2].name == L"&Beta" && names.nodes[0].children == List({5,6}));
    const auto positions = Arrange(menu, {}, std::span(groups).first(4), fail);
    assert(positions.nodes[2].name.empty() && positions.nodes[0].children == full.nodes[0].children);

    constexpr Id tool{L"tool",Source::Custom}, folder{L"menu",Source::Custom};
    constexpr Item mixed[] = {{a,-1,0},{b,-1,0},{u,-1,1},{tool,-1,1},{folder,-1,1}};
    const Rule attached[] = {{tool,After,u},{u,After,b},{a,FirstChild,folder},{folder,LastChild,tool}};
    const auto placed = Arrange(mixed, {}, attached, fail);
    assert(placed.roots == List({1,2,3}) && placed.nodes[3].children == List({4}));
    assert(placed.nodes[4].children == List({0}) && placed.nodes[0].group == 0);
    assert(!NeedsSeparator(0, placed.nodes[2]) && !NeedsSeparator(0, placed.nodes[3]));
    const auto bottom = Arrange(mixed, {}, std::span(attached).first(1), fail);
    assert(bottom.roots == List({0,1,2,3,4}) && NeedsSeparator(0, bottom.nodes[2]));
    assert(!NeedsSeparator(1, bottom.nodes[3]) && !NeedsSeparator(-1, bottom.nodes[2]));

    // A chain may use the entire configurable catalog. Reversing the rule
    // order must not change a compatible tree or the innermost command.
    for (int count : {5, 8, 12, 20, 113}) {
        std::vector<std::wstring> names(count);
        std::vector<Item> items;
        std::vector<Rule> rules;
        for (int i = 0; i < count; ++i) {
            names[i] = L"item_" + std::to_wstring(i);
            items.push_back({{names[i]}, -1, i});
            if (i) rules.push_back({items[i].id, i % 2 ? FirstChild : LastChild, items[i-1].id});
        }
        for (int pass = 0; pass < 2; ++pass) {
            const auto chain = Arrange(items, {}, rules, [](int, auto) { assert(false); });
            assert(chain.roots == List({0}));
            for (int i = 0; i < count; ++i) {
                assert(chain.nodes[i].group == 0);
                assert(chain.nodes[i].children == (i + 1 < count ? List{i + 1} : List{}));
            }
            std::ranges::reverse(rules);
        }
        // Closing the chain into a cycle discards just its earliest link.
        rules.push_back({items[0].id, LastChild, items.back().id});
        int rejected = 0;
        const auto cycle = Arrange(items, {}, rules, [&](int i, auto reason) {
            assert(i == 1 && std::wstring_view(reason) == L"circular placement");
            ++rejected;
        });
        assert(rejected == 1 && cycle.roots == List({1}));
        assert(cycle.nodes.back().children == List({0}) && cycle.nodes.front().children.empty());
    }
}
