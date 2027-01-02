#include <array>
#include <cassert>
#include <cmath>
#include <string_view>
#include <utility>

#include "../Mod/Source/StartGeometry.h"

using namespace StartButton;

int main() {
    assert(!Options{}.Active());
    assert((Options{true, Icon::Default}.Active()));
    assert((Options{false, Icon::Rotation}.Active()));
    const Options mouse{true, Icon::Default}, icon{false, Icon::Cutouts};
    assert(!Options{}.NeedsResolution({}, false));
    assert(mouse.NeedsResolution({}, false) && icon.NeedsResolution({}, false));
    assert(!icon.NeedsResolution({}, true));
    assert(!mouse.NeedsResolution(mouse, false));
    assert(!mouse.NeedsResolution(icon, false));
    assert(!Options{}.NeedsResolution(mouse, false));
    assert(ParseIcon(L"rotation") == Icon::Rotation);
    assert(ParseIcon(L"cutouts") == Icon::Cutouts);
    assert(ParseIcon(L"default") == Icon::Default && ParseIcon(L"other") == Icon::Default);
    const auto primary = Bounds{0, 0, 55, 48}.OnScreen(0, 1392, 1);
    assert(primary.Contains(27, 1416) && primary.Contains(0, 1392));
    assert(!primary.Contains(27, 24) && !primary.Contains(55, 1416));
    assert(!primary.Contains(27, 1440));
    const auto second = Bounds{400, 4, 40, 40}.OnScreen(-1920, -72, 1.5f);
    assert(second.Contains(-1320, -66) && second.Contains(-1261, -7));
    assert(!second.Contains(-1321, -66) && !second.Contains(-1260, -7));
    Gesture g;
    assert(g.Down(1, false) == Action::Pass);
    assert(g.Up(1, true) == Action::Pass);
    assert(g.Down(3, true) == Action::Pass);
    assert(g.Down(1, true) == Action::Consume);
    assert(g.Up(1, true) == Action::QuickLink);
    assert(g.Up(1, true) == Action::Pass);
    assert(g.Down(2, true) == Action::Consume);
    assert(g.Up(2, true) == Action::Start);
    assert(g.Down(1, true) == Action::Consume);
    assert(g.Up(1, false) == Action::Consume);
    assert(g.Down(2, true) == Action::Consume);
    assert(g.Up(1, true) == Action::Pass);
    assert(g.Up(2, true) == Action::Pass);
    assert(g.Down(1, true) == Action::Consume);
    g = {};
    assert(g.Up(1, true) == Action::Pass);
    constexpr Tile tiles[] = {{1,0,0,1,12,13}, {0,1,-1,0,11,13},
                              {0,-1,1,0,12,12.063f}, {-1,0,0,-1,11,12}};
    // Real Windows dark and light layouts, plus an extra animation layer.
    for (auto counts : {std::array{13,12,12,11}, std::array{12,12,12,12},
                        std::array{13,12,13,11}, std::array{1,1,1,1}}) {
        LogoLayout layout;
        assert(!layout.Include({1,0,0,1,0,0}, true));
        for (int q : {2,0,3,1}) {
            for (int i = 0; i < counts[q]; ++i) {
                auto tile = tiles[q];
                if (counts[0] == 12 && i < 6) {
                    if (q == 1) tile.x = 10.937f;
                    if (q == 2) tile.y = 12.f;
                }
                assert(layout.Include(tile, true));
            }
        }
        assert(!layout.Include(tiles[0], false));
        assert(layout.Complete());
    }
    for (int missing = 0; missing < 4; ++missing) {
        LogoLayout layout;
        for (int q = 0; q < 4; ++q) {
            assert(layout.Include(tiles[q], q != missing) == (q != missing));
        }
        assert(!layout.Include({0,0,0,0,11,12}, true));
        assert(!layout.Complete());
    }
    auto near = [](float x, float y) { return std::abs(x - y) < .001f; };
    assert((Tile{1, 0, 0, 1, 10, 10}.Quadrant() == -1));
    for (int n = 0; n < 4; ++n) {
        const auto tile = tiles[n];
        assert(tile.Quadrant() == n);
        const auto toWorld = [&](Point point) {
            return Point{point.x * tile.m11 + point.y * tile.m21 + tile.x,
                         point.x * tile.m12 + point.y * tile.m22 + tile.y};
        };
        auto origin = toWorld(tile.Local({}, Icon::Cutouts));
        assert(near(origin.x, 11.5f) && near(origin.y, 12.5f));
        origin = toWorld(tile.Local({}, Icon::Rotation));
        assert(near(origin.x, 12) && near(origin.y, 12));
        const auto delta = tile.GradientShift();
        const auto center = toWorld({delta.x - 6.5f, delta.y - 6.5f});
        assert(near(center.x, 12 + 6.48f * tile.m12));
        assert(near(center.y, 12 - 6.48f * tile.m11));
        for (auto curve : rotation)
            for (Point p : {curve.from, curve.a, curve.b, curve.to}) {
                auto w = toWorld(tile.Local(p, Icon::Rotation));
                assert(w.x >= -.001f && w.y >= -.001f && w.x <= 24.001f && w.y <= 24.001f);
            }
    }
}
