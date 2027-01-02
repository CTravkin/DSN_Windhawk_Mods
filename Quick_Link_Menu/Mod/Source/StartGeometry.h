namespace StartButton {

enum class Icon { Default, Cutouts, Rotation };

constexpr Icon ParseIcon(std::wstring_view name) {
    return name == L"cutouts" ? Icon::Cutouts :
           name == L"rotation" ? Icon::Rotation : Icon::Default;
}

struct Options {
    bool leftClick{};
    Icon icon{};
    bool Active() const { return leftClick || icon != Icon::Default; }
    bool NeedsResolution(Options before, bool resolved) const {
        return Active() && !before.Active() && !resolved;
    }
    bool operator==(Options const&) const = default;
};

// XAML coordinates are in DIPs relative to the island. Pointer messages
// carry physical screen coordinates, also on monitors above or left of it.
struct Bounds {
    float x, y, width, height;

    Bounds OnScreen(long originX, long originY, float scale) const {
        return {originX + x * scale, originY + y * scale, width * scale, height * scale};
    }

    bool Contains(long px, long py) const {
        return px >= x && px < x + width && py >= y && py < y + height;
    }
};

enum class Action { Pass, Consume, QuickLink, Start };

// The taskbar has one mouse cursor. Pair only presses begun on Start with
// a matching release on the same button.
struct Gesture {
    unsigned button{};

    Action Down(unsigned which, bool overStart) {
        button = 0;
        if (!overStart || (which != 1 && which != 2)) return Action::Pass;
        button = which;
        return Action::Consume;
    }

    Action Up(unsigned which, bool overStart) {
        const unsigned pressed = std::exchange(button, 0u);
        if (!pressed || which != pressed) return Action::Pass;
        if (!overStart) return Action::Consume;
        return pressed == 1 ? Action::QuickLink : Action::Start;
    }
};

struct Point { float x, y; };
struct Curve { Point from, a, b, to; };

// Centered 23 px mark, 1.5 px gutter, 3 px cuts. Only the top left
// tile is needed. Windows orients the other three in their own layers.
constexpr Curve cutouts[] = {
    {{-11.5000f, -9.2500f}, {-11.5000f, -10.4926f}, {-10.4926f, -11.5000f}, {-9.2500f, -11.5000f}},
    {{-4.1642f, -11.5000f}, {-3.8990f, -11.5000f}, {-3.6446f, -11.3946f}, {-3.4571f, -11.2071f}},
    {{-1.0429f, -8.7929f}, {-0.8554f, -8.6054f}, {-0.7500f, -8.3510f}, {-0.7500f, -8.0858f}},
    {{-0.7500f, -1.2500f}, {-0.7500f, -0.9739f}, {-0.9739f, -0.7500f}, {-1.2500f, -0.7500f}},
    {{-8.0858f, -0.7500f}, {-8.3510f, -0.7500f}, {-8.6054f, -0.8554f}, {-8.7929f, -1.0429f}},
    {{-11.2071f, -3.4571f}, {-11.3946f, -3.6446f}, {-11.5000f, -3.8990f}, {-11.5000f, -4.1642f}},
};

// The upper tile of the rotated design, before fitting 25 units to 24 px.
constexpr Curve rotation[] = {
    {{-1.5910f, -11.8410f}, {-1.1690f, -12.2629f}, {-0.5967f, -12.5000f}, {0.0000f, -12.5000f}},
    {{0.0000f, -12.5000f}, {0.5967f, -12.5000f}, {1.1690f, -12.2629f}, {1.5910f, -11.8410f}},
    {{5.4786f, -7.9534f}, {5.8691f, -7.5629f}, {5.8691f, -6.9297f}, {5.4786f, -6.5392f}},
    {{0.3536f, -1.4142f}, {0.1583f, -1.2190f}, {-0.1583f, -1.2190f}, {-0.3536f, -1.4142f}},
    {{-5.4786f, -6.5392f}, {-5.8691f, -6.9297f}, {-5.8691f, -7.5629f}, {-5.4786f, -7.9534f}},
};

struct Tile {
    float m11, m12, m21, m22, x, y;

    int Quadrant() const {
        // Taskbar's path is drawn in negative local coordinates. Reject
        // unknown transforms rather than changing an unrelated visual.
        constexpr Tile expected[] = {
            {1, 0, 0, 1, 12, 13}, {0, 1, -1, 0, 11, 13},
            {0, -1, 1, 0, 12, 12.063f}, {-1, 0, 0, -1, 11, 12},
        };
        for (int i = 0; i < 4; ++i) {
            const auto t = expected[i];
            if (std::abs(m11 - t.m11) < .001f && std::abs(m12 - t.m12) < .001f &&
                std::abs(m21 - t.m21) < .001f && std::abs(m22 - t.m22) < .001f &&
                std::abs(x - t.x) < .1f && std::abs(y - t.y) < .1f) return i;
        }
        return -1;
    }

    Point Local(Point point, Icon style) const {
        // Invert the layer's orthonormal transform for the center only.
        // The shape itself is already in tile coordinates.
        const bool rotated = style == Icon::Rotation;
        const float dx = (rotated ? 12.f : 11.5f) - x;
        const float dy = (rotated ? 12.f : 12.5f) - y;
        const float scale = rotated ? 24.f / 25.f : 1.f;
        return {m11 * dx + m12 * dy + point.x * scale,
                m21 * dx + m22 * dy + point.y * scale};
    }

    Point GradientShift() const {
        const auto target = Local({0.f, -6.75f}, Icon::Rotation);
        return {target.x + 6.5f, target.y + 6.5f};
    }
};

// Windows may add animation states or decoration. Only the four pane
// positions are required, not the number or order of their layers.
struct LogoLayout {
    std::array<bool, 4> present{};

    bool Include(const Tile& tile, bool filledPath) {
        if (!filledPath) return false;
        const int pane = tile.Quadrant();
        if (pane < 0) return false;
        present[pane] = true;
        return true;
    }

    bool Complete() const {
        return present[0] && present[1] && present[2] && present[3];
    }
};

}  // namespace StartButton
