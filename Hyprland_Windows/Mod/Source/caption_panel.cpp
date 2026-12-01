// An owned, non-activating popup for the active frameless window.
#include "common.h"

static constexpr WCHAR kCaptionPanelClass[] = L"HyprlandWindowsCaptionPanel_" WH_MOD_ID;
static constexpr WCHAR kCaptionPanelProperty[] = L"HyprlandWindowsCaptionWindow_" WH_MOD_ID;
static constexpr UINT_PTR kCaptionPanelTimer = 1;
static constexpr UINT kCaptionPanelInterval = 16;
static constexpr WindowAction kCaptionPanelActions[] = {
    WindowAction::Minimize, WindowAction::ToggleMaximize, WindowAction::Close,
};

struct CaptionPanelLayout {
    RECT bounds{};
    RECT reveal{};
    UINT dpi = USER_DEFAULT_SCREEN_DPI;
    int buttonWidth = 0;
};

struct CaptionPanelSurface {
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    HGDIOBJ stockBitmap = nullptr;
    DWORD* pixels = nullptr;
    SIZE size{};

    ~CaptionPanelSurface() {
        if (bitmap) {
            SelectObject(dc, stockBitmap);
            DeleteObject(bitmap);
        }
        if (dc) {
            DeleteDC(dc);
        }
    }

    bool Resize(SIZE requested) {
        if (size.cx == requested.cx && size.cy == requested.cy && bitmap) {
            return true;
        }
        if (!dc) {
            dc = CreateCompatibleDC(nullptr);
        }
        if (!dc) {
            return false;
        }
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = requested.cx;
        info.bmiHeader.biHeight = -requested.cy;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        void* bits = nullptr;
        HBITMAP next = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!next) {
            return false;
        }
        HGDIOBJ previous = SelectObject(dc, next);
        if (!previous || previous == HGDI_ERROR) {
            DeleteObject(next);
            return false;
        }
        if (bitmap) {
            DeleteObject(bitmap);
        } else {
            stockBitmap = previous;
        }
        bitmap = next;
        pixels = static_cast<DWORD*>(bits);
        size = requested;
        return true;
    }
};

struct CaptionPanelFade {
    BYTE from = 0;
    BYTE target = 0;
    DWORD start = 0;
    int duration = 0;

    BYTE AlphaAt(DWORD now) const {
        const DWORD elapsed = now - start;
        if (elapsed >= static_cast<DWORD>(duration)) {
            return target;
        }
        return static_cast<BYTE>(std::lround(
            from + (target - from) * AnimationProgress(elapsed, duration)));
    }

    void SetTarget(BYTE alpha, DWORD now, int time) {
        if (alpha != target) {
            *this = {AlphaAt(now), alpha, now, time};
        }
    }
};

struct CaptionPanel {
    HWND owner = nullptr;
    HWND window = nullptr;
    CaptionPanelLayout layout;
    CaptionPanelFade fade;
    BYTE alpha = 0;
    int hot = -1;
    int pressed = -1;
    bool zoomed = false;
    bool dirty = true;
    CaptionPanelSurface surface;
};

static thread_local CaptionPanel* g_captionPanel;
static std::mutex g_captionPanelClassMutex;
static HINSTANCE g_captionPanelModule;

static int CaptionRevealDistance(int configured, int fallback, int available, UINT dpi) {
    if (configured == 0) {
        return fallback;
    }
    const int scaled = MulDiv(configured, dpi, USER_DEFAULT_SCREEN_DPI);
    return scaled < 0 ? available : std::clamp(scaled, 1, available);
}

static CaptionPanelLayout MakeCaptionPanelLayout(RECT frame, UINT dpi) {
    if (IsRectEmpty(&frame)) {
        return {};
    }
    const int width = std::min<int>(MulDiv(46, dpi, USER_DEFAULT_SCREEN_DPI),
                                    (frame.right - frame.left) / 3);
    const int height = std::min<int>(
        GetSystemMetricsForDpi(SM_CYSIZE, dpi), frame.bottom - frame.top);
    const int revealWidth = CaptionRevealDistance(g_settings.captionPanelRevealWidth,
        3 * width, frame.right - frame.left, dpi);
    const int revealHeight = CaptionRevealDistance(g_settings.captionPanelRevealHeight,
        height, frame.bottom - frame.top, dpi);
    return {{frame.right - 3 * width, frame.top, frame.right, frame.top + height},
            {frame.right - revealWidth, frame.top, frame.right, frame.top + revealHeight},
            dpi, width};
}

static CaptionPanelLayout GetCaptionPanelLayout(HWND owner) {
    RECT frame = VisibleFrameOf(owner);
    if (IsZoomed(owner)) {
        MONITORINFO monitor{sizeof(monitor)};
        if (GetMonitorInfoW(MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST),
                            &monitor)) {
            IntersectRect(&frame, &frame, &monitor.rcWork);
        }
    }
    return MakeCaptionPanelLayout(frame, WindowDpi(owner));
}

static bool CaptionPanelEligible(HWND owner) {
    return !g_uninitializing && g_settings.captionPanelEnabled &&
           g_settings.captionPanelTransparency < 100 && owner &&
           GetForegroundWindow() == owner && IsWindowVisible(owner) &&
           IsWindowEnabled(owner) && !IsIconic(owner) && IsFrameless(owner);
}

static bool CaptionPanelOwnsPoint(HWND owner, HWND panel, POINT point) {
    HWND hit = WindowFromPoint(point);
    return hit && (hit == panel || GetAncestor(hit, GA_ROOT) == owner);
}

static int CaptionPanelButtonAt(const CaptionPanelLayout& layout, POINT point) {
    return PtInRect(&layout.bounds, point) && layout.buttonWidth > 0
               ? (point.x - layout.bounds.left) / layout.buttonWidth
               : -1;
}

static bool CaptionPanelButtonEnabled(HWND owner, int button) {
    if (button < 0 || button >= (int)ARRAYSIZE(kCaptionPanelActions)) {
        return false;
    }
    if (button == 1 && !IsZoomed(owner) &&
        !(GetWindowLongPtrW(owner, GWL_STYLE) & WS_MAXIMIZEBOX)) {
        return false;
    }
    return CanTakeAction(owner, kCaptionPanelActions[button]);
}

static HFONT CaptionPanelFont(HDC dc, UINT dpi) {
    for (PCWSTR family : {L"Segoe Fluent Icons", L"Segoe MDL2 Assets"}) {
        HFONT font = CreateFontW(-MulDiv(10, dpi, USER_DEFAULT_SCREEN_DPI),
            0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
            DEFAULT_PITCH, family);
        if (!font) {
            continue;
        }
        const auto previous = SelectObject(dc, font);
        WCHAR actual[LF_FACESIZE]{};
        GetTextFaceW(dc, ARRAYSIZE(actual), actual);
        SelectObject(dc, previous);
        if (_wcsicmp(actual, family) == 0) {
            return font;
        }
        DeleteObject(font);
    }
    return nullptr;
}

static bool PaintCaptionPanel(CaptionPanel& panel) {
    HIGHCONTRASTW contrast{sizeof(contrast)};
    const bool highContrast =
        SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
        (contrast.dwFlags & HCF_HIGHCONTRASTON);
    BOOL immersiveDark = FALSE;
    const bool dark = !highContrast && SUCCEEDED(DwmGetWindowAttribute(
        panel.owner, DWMWA_USE_IMMERSIVE_DARK_MODE, &immersiveDark,
        sizeof(immersiveDark))) && immersiveDark;
    COLORREF foreground = dark ? RGB(255, 255, 255) : GetSysColor(COLOR_WINDOWTEXT);
    if (!highContrast) {
        COLORREF value;
        if (SUCCEEDED(DwmGetWindowAttribute(panel.owner, DWMWA_TEXT_COLOR,
                                            &value, sizeof(value))) && value <= 0xFFFFFF) {
            foreground = value;
        }
    }
    const COLORREF disabledColor =
        dark ? RGB(145, 145, 145) : GetSysColor(COLOR_GRAYTEXT);

    auto& surface = panel.surface;
    HDC dc = surface.dc;
    HFONT font = CaptionPanelFont(dc, panel.layout.dpi);
    if (!font) {
        return false;
    }
    const auto previous = SelectObject(dc, font);
    const RECT client{0, 0, surface.size.cx, surface.size.cy};
    FillRect(dc, &client, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    const bool zoomed = IsZoomed(panel.owner);
    const WCHAR glyphs[] = {L'\uE921', zoomed ? L'\uE923' : L'\uE922', L'\uE8BB'};
    COLORREF colors[ARRAYSIZE(glyphs)]{};
    for (int button = 0; button < (int)ARRAYSIZE(glyphs); ++button) {
        RECT tile{button * panel.layout.buttonWidth, 0,
                  (button + 1) * panel.layout.buttonWidth, client.bottom};
        const bool enabled = CaptionPanelButtonEnabled(panel.owner, button);
        const bool hot = enabled && panel.hot == button;
        const bool pressed = hot && panel.pressed == button;
        COLORREF ink = enabled ? foreground : disabledColor;
        if (hot && highContrast) {
            ink = GetSysColor(COLOR_HOTLIGHT);
        } else if (hot && button == 2) {
            ink = pressed ? RGB(196, 43, 28) : RGB(232, 17, 35);
        } else if (hot) {
            ink = dark ? (pressed ? RGB(184, 184, 184) : RGB(218, 218, 218))
                       : (pressed ? RGB(95, 95, 95) : RGB(65, 65, 65));
        }
        colors[button] = ink;
        DrawTextW(dc, glyphs + button, 1, &tile,
                  DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX);
    }
    SelectObject(dc, previous);
    DeleteObject(font);
    GdiFlush();

    // GDI draws the system font into a grayscale mask. Use it for coverage
    // and write premultiplied colors so the areas around the glyphs stay clear.
    for (LONG y = 0; y < surface.size.cy; ++y) {
        for (LONG x = 0; x < surface.size.cx; ++x) {
            DWORD& pixel = surface.pixels[y * surface.size.cx + x];
            const DWORD coverage = pixel & 0xFF;
            const COLORREF ink = colors[x / panel.layout.buttonWidth];
            pixel = (coverage << 24) |
                    ((GetRValue(ink) * coverage / 255) << 16) |
                    ((GetGValue(ink) * coverage / 255) << 8) |
                    (GetBValue(ink) * coverage / 255);
        }
    }
    return true;
}

static void UpdateCaptionPanel(CaptionPanel& panel, POINT point, DWORD now) {
    if (!CaptionPanelEligible(panel.owner)) {
        DestroyWindow(panel.window);
        return;
    }
    const auto layout = GetCaptionPanelLayout(panel.owner);
    if (IsRectEmpty(&layout.bounds)) {
        DestroyWindow(panel.window);
        return;
    }
    const bool over = (PtInRect(&layout.bounds, point) || PtInRect(&layout.reveal, point)) &&
                      CaptionPanelOwnsPoint(panel.owner, panel.window, point);
    const BYTE target = over
        ? MulDiv(255, 100 - g_settings.captionPanelTransparency, 100)
        : 0;
    panel.fade.SetTarget(target, now, target ? g_settings.captionPanelFadeIn.load()
                                            : g_settings.captionPanelFadeOut.load());
    const BYTE alpha = panel.fade.AlphaAt(now);
    if (alpha == 0 && target == 0) {
        DestroyWindow(panel.window);
        return;
    }
    const bool resized = !EqualRect(&layout.bounds, &panel.layout.bounds) ||
                         layout.dpi != panel.layout.dpi;
    panel.layout = layout;
    const int hot = over ? CaptionPanelButtonAt(layout, point) : -1;
    const bool zoomed = IsZoomed(panel.owner);
    if (resized || hot != panel.hot || zoomed != panel.zoomed) {
        panel.hot = hot;
        panel.zoomed = zoomed;
        if (!over) {
            panel.pressed = -1;
        }
        panel.dirty = true;
    }
    if (alpha == 0 || (!panel.dirty && alpha == panel.alpha)) {
        return;
    }
    const RECT& r = layout.bounds;
    SIZE size{r.right - r.left, r.bottom - r.top};
    if (panel.dirty && (!panel.surface.Resize(size) || !PaintCaptionPanel(panel))) {
        DestroyWindow(panel.window);
        return;
    }
    POINT position{r.left, r.top};
    POINT source{};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA};
    if (!UpdateLayeredWindow(panel.window, nullptr, &position, &size,
                             panel.surface.dc, &source, 0, &blend, ULW_ALPHA)) {
        DestroyWindow(panel.window);
        return;
    }
    panel.alpha = alpha;
    panel.dirty = false;
    if (!IsWindowVisible(panel.window)) {
        ShowWindow(panel.window, SW_SHOWNOACTIVATE);
    }
}

static LRESULT CALLBACK CaptionPanelProc(HWND window, UINT message, WPARAM wp, LPARAM lp) {
    ModRef ref;
    auto* panel = reinterpret_cast<CaptionPanel*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (!panel) {
        return DefWindowProcW(window, message, wp, lp);
    }
    switch (message) {
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_ERASEBKGND:
            return 1;
        case WM_MOUSEMOVE:
        case WM_TIMER: {
            POINT point{};
            if (GetCursorPos(&point)) {
                UpdateCaptionPanel(*panel, point, GetTickCount());
            } else {
                DestroyWindow(window);
            }
            return 0;
        }
        case WM_CANCELMODE:
            panel->pressed = -1;
            panel->dirty = true;
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP: {
            POINT point{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            ClientToScreen(window, &point);
            const int button = CaptionPanelButtonAt(panel->layout, point);
            if (message == WM_LBUTTONDOWN) {
                panel->pressed = button;
            } else {
                const int pressed = std::exchange(panel->pressed, -1);
                if (pressed == button && CaptionPanelEligible(panel->owner) &&
                    CaptionPanelButtonEnabled(panel->owner, button)) {
                    RequestWindowAction(panel->owner, kCaptionPanelActions[button]);
                }
            }
            panel->dirty = true;
            return 0;
        }
        case WM_PAINT:
            ValidateRect(window, nullptr);
            return 0;
        case WM_THEMECHANGED:
        case WM_SETTINGCHANGE:
        case WM_SYSCOLORCHANGE:
            panel->dirty = true;
            break;
        case WM_NCDESTROY:
            SetWindowLongPtrW(window, GWLP_USERDATA, 0);
            if (g_captionPanel == panel) {
                g_captionPanel = nullptr;
            }
            if (GetPropW(panel->owner, kCaptionPanelProperty) == window) {
                RemovePropW(panel->owner, kCaptionPanelProperty);
            }
            delete panel;
            break;
    }
    return DefWindowProcW(window, message, wp, lp);
}

static HINSTANCE RegisterCaptionPanelClass() {
    std::lock_guard lock(g_captionPanelClassMutex);
    if (g_uninitializing) {
        return nullptr;
    }
    if (!g_captionPanelModule) {
        HMODULE module;
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                    GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                reinterpret_cast<PCWSTR>(CaptionPanelProc), &module)) {
            return nullptr;
        }
        WNDCLASSW windowClass{};
        windowClass.lpfnWndProc = CaptionPanelProc;
        windowClass.hInstance = module;
        windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        windowClass.lpszClassName = kCaptionPanelClass;
        if (RegisterClassW(&windowClass)) {
            g_captionPanelModule = module;
        }
    }
    return g_captionPanelModule;
}

void UnregisterCaptionPanelClass() {
    std::lock_guard lock(g_captionPanelClassMutex);
    if (g_captionPanelModule &&
        UnregisterClassW(kCaptionPanelClass, g_captionPanelModule)) {
        g_captionPanelModule = nullptr;
    }
}

bool IsCaptionPanelWindow(HWND hwnd) {
    return g_captionPanel && g_captionPanel->window == hwnd;
}

HWND CaptionPanelAtPoint(HWND owner, POINT point) {
    HWND panel = static_cast<HWND>(GetPropW(owner, kCaptionPanelProperty));
    RECT bounds{};
    if (!panel || !CaptionPanelEligible(owner) || !IsWindowVisible(panel) ||
        !GetWindowRect(panel, &bounds) || !PtInRect(&bounds, point) ||
        !CaptionPanelOwnsPoint(owner, panel, point)) {
        return nullptr;
    }
    return panel;
}

bool HandleCaptionPanelMouseButton(const MSG& msg) {
    bool down;
    switch (msg.message) {
        case WM_LBUTTONDOWN:
        case WM_NCLBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
        case WM_NCLBUTTONDBLCLK:
            down = true;
            break;
        case WM_LBUTTONUP:
        case WM_NCLBUTTONUP:
            down = false;
            break;
        default:
            return false;
    }
    // Zero-alpha pixels intentionally remain transparent. The owner's
    // message hook forwards presses there so the full button is usable.
    HWND panel = CaptionPanelAtPoint(GetAncestor(msg.hwnd, GA_ROOT), msg.pt);
    POINT client = msg.pt;
    if (!panel || !ScreenToClient(panel, &client)) {
        return false;
    }
    const LPARAM point = MAKELPARAM(client.x, client.y);
    const UINT message = down ? WM_LBUTTONDOWN : WM_LBUTTONUP;
    const WPARAM keys = down ? MK_LBUTTON : 0;
    if (GetWindowThreadProcessId(panel, nullptr) == GetCurrentThreadId()) {
        SendMessageW(panel, message, keys, point);
        return true;
    }
    return PostMessageW(panel, message, keys, point);
}

void DismissCaptionPanel(HWND owner) {
    if (g_captionPanel && g_captionPanel->owner == owner) {
        DestroyWindow(g_captionPanel->window);
    }
}

void OnCaptionPanelMouseMove(HWND hwnd, POINT point) {
    const HWND owner = GetAncestor(hwnd, GA_ROOT);
    const DWORD now = GetTickCount();
    if (g_captionPanel) {
        if (g_captionPanel->owner == owner) {
            UpdateCaptionPanel(*g_captionPanel, point, now);
            return;
        }
        DismissCaptionPanel(g_captionPanel->owner);
    }
    if (!CaptionPanelEligible(owner)) {
        return;
    }
    const auto layout = GetCaptionPanelLayout(owner);
    if (IsRectEmpty(&layout.bounds) || !PtInRect(&layout.reveal, point) ||
        !CaptionPanelOwnsPoint(owner, nullptr, point)) {
        return;
    }
    // A child can receive the hover on a different UI thread. Keep the
    // popup on the owner's thread so the frame can destroy it synchronously.
    if (GetWindowThreadProcessId(owner, nullptr) != GetCurrentThreadId()) {
        PostMessageW(owner, g_msgFrameless, kActionCaptionHover, 0);
        return;
    }
    const HINSTANCE module = RegisterCaptionPanelClass();
    if (!module) {
        return;
    }
    const RECT& r = layout.bounds;
    const HWND window = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kCaptionPanelClass,
        L"", WS_POPUP, r.left, r.top, r.right - r.left, r.bottom - r.top,
        owner, nullptr, module, nullptr);
    if (!window) {
        return;
    }
    if (!SetTimer(window, kCaptionPanelTimer, kCaptionPanelInterval, nullptr) ||
        !SetPropW(owner, kCaptionPanelProperty, window)) {
        DestroyWindow(window);
        return;
    }
    g_captionPanel = new CaptionPanel{owner, window, layout};
    SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(g_captionPanel));
    UpdateCaptionPanel(*g_captionPanel, point, now);
}
