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
        auto tree = Arrange(base, initial, rules, 3, [](int, auto) {});
        std::vector<int> seen(5);
        const auto check = [&](auto&& self, const std::vector<int>& list, int depth) -> void {
            for (int i : list) {
                assert(depth <= 3 && ++seen[i] == 1);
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
    assert(build({{a,Inside,u}},{{u,Inside,a}}).nodes[4].children == List({0}));
    auto tree = build({{a,Default,{},L"one",true},{a,Inside,b},{a,Inside,x},{a,Inside,a,L"two"},
                       {a,After,{L"missing",Source::Custom}}});
    assert(tree.nodes[0].name == L"two" && tree.nodes[0].separator);
    assert(tree.nodes[3].children == List({0}) && tree.nodes[0].group == 1);
    assert(!NeedsSeparator(-1,tree.nodes[0]) && NeedsSeparator(1,tree.nodes[0]));
    assert(NeedsSeparator(1,tree.nodes[1]) && !NeedsSeparator(0,tree.nodes[1]));
    assert(build({{a,Inside,b},{b,Inside,c},{c,Inside,x}}).nodes[0].moved == false);
    assert(build({{a,Inside,b},{b,Inside,c},{c,Inside,x},{b,After,x}}).nodes[0].moved);
    constexpr Item branches[] = {{a,-1,0},{b,0,0},{c,0,0},{x,-1,1}};
    auto nested = [&](std::initializer_list<Rule> rules) {
        return Arrange(branches, {}, rules, 3, [](int, auto) {});
    };
    assert(nested({{a,Inside,b}}).roots == List({0,3}));
    assert(nested({{a,Inside,b},{b,Inside,x}}).nodes[1].children.empty());
    assert(nested({{a,Inside,b},{b,After,x}}).nodes[1].children == List({0}));
    assert(nested({{x,Inside,a}}).nodes[0].children == List({1,2,3}));
    auto moved = nested({{x,Inside,b}});
    assert(!ActionEnabled(moved.nodes[0],false,true));
    assert(!ActionEnabled(moved.nodes[1],false,true));
    assert(!ActionEnabled(moved.nodes[2],false,true));
    assert(ActionEnabled(moved.nodes[3],false,true));
    assert(!ActionEnabled(moved.nodes[3],false,false));
    auto missing = nested({{x,After,u,L"Still here"}});
    assert(!missing.nodes[3].moved && missing.nodes[3].name == L"Still here");
}
