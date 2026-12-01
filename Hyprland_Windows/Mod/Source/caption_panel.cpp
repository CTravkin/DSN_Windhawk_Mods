// An owned, non-activating popup for the active frameless window.
#include "common.h"

#include <uxtheme.h>
#include <vsstyle.h>

static constexpr WCHAR kCaptionPanelClass[] = L"HyprlandWindowsCaptionPanel_" WH_MOD_ID;
static constexpr UINT_PTR kCaptionPanelTimer = 1;
static constexpr UINT kCaptionPanelInterval = 16;
static constexpr WindowAction kCaptionPanelActions[] = {
    WindowAction::Minimize, WindowAction::ToggleMaximize, WindowAction::Close,
};

struct CaptionPanelLayout {
    RECT bounds{};
    UINT dpi = USER_DEFAULT_SCREEN_DPI;
    int buttonWidth = 0;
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
};

static thread_local CaptionPanel* g_captionPanel;
static std::mutex g_captionPanelClassMutex;
static HINSTANCE g_captionPanelModule;

static CaptionPanelLayout MakeCaptionPanelLayout(RECT frame, UINT dpi) {
    const int width = std::min<int>(MulDiv(46, dpi, USER_DEFAULT_SCREEN_DPI),
                                    (frame.right - frame.left) / 3);
    const int height = std::min<int>(
        GetSystemMetricsForDpi(SM_CYSIZE, dpi), frame.bottom - frame.top);
    return {{frame.right - 3 * width, frame.top, frame.right,
             frame.top + height}, dpi, width};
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

static void PaintCaptionPanel(CaptionPanel& panel, HDC dc) {
    HIGHCONTRASTW contrast{sizeof(contrast)};
    const bool highContrast =
        SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
        (contrast.dwFlags & HCF_HIGHCONTRASTON);
    BOOL immersiveDark = FALSE;
    const bool dark = !highContrast && SUCCEEDED(DwmGetWindowAttribute(
        panel.owner, DWMWA_USE_IMMERSIVE_DARK_MODE, &immersiveDark,
        sizeof(immersiveDark))) && immersiveDark;
    COLORREF background = dark ? RGB(32, 32, 32) : GetSysColor(COLOR_WINDOW);
    COLORREF foreground = dark ? RGB(255, 255, 255) : GetSysColor(COLOR_WINDOWTEXT);
    if (!highContrast) {
        COLORREF value;
        if (SUCCEEDED(DwmGetWindowAttribute(panel.owner, DWMWA_CAPTION_COLOR,
                                            &value, sizeof(value))) && value <= 0xFFFFFF) {
            background = value;
        }
        if (SUCCEEDED(DwmGetWindowAttribute(panel.owner, DWMWA_TEXT_COLOR,
                                            &value, sizeof(value))) && value <= 0xFFFFFF) {
            foreground = value;
        }
    }
    const COLORREF disabledColor =
        dark ? RGB(145, 145, 145) : GetSysColor(COLOR_GRAYTEXT);

    RECT client{};
    GetClientRect(panel.window, &client);
    HFONT font = CaptionPanelFont(dc, panel.layout.dpi);
    const auto previous = font ? SelectObject(dc, font) : nullptr;
    HTHEME theme = !font ? OpenThemeData(panel.window, L"WINDOW") : nullptr;
    SetBkMode(dc, TRANSPARENT);
    const bool zoomed = IsZoomed(panel.owner);
    const WCHAR glyphs[] = {L'\uE921', zoomed ? L'\uE923' : L'\uE922', L'\uE8BB'};
    const int parts[] = {WP_MINBUTTON, zoomed ? WP_RESTOREBUTTON : WP_MAXBUTTON,
                         WP_CLOSEBUTTON};
    const int classic[] = {DFCS_CAPTIONMIN,
                           zoomed ? DFCS_CAPTIONRESTORE : DFCS_CAPTIONMAX,
                           DFCS_CAPTIONCLOSE};
    for (int button = 0; button < (int)ARRAYSIZE(glyphs); ++button) {
        RECT tile{button * panel.layout.buttonWidth, 0,
                  (button + 1) * panel.layout.buttonWidth, client.bottom};
        const bool enabled = CaptionPanelButtonEnabled(panel.owner, button);
        const bool hot = enabled && panel.hot == button;
        const bool pressed = hot && panel.pressed == button;
        COLORREF fill = background;
        COLORREF ink = enabled ? foreground : disabledColor;
        if (hot && highContrast) {
            fill = GetSysColor(COLOR_HIGHLIGHT);
            ink = GetSysColor(COLOR_HIGHLIGHTTEXT);
        } else if (hot && button == 2) {
            fill = pressed ? RGB(196, 43, 28) : RGB(232, 17, 35);
            ink = RGB(255, 255, 255);
        } else if (hot) {
            fill = dark ? (pressed ? RGB(68, 68, 68) : RGB(52, 52, 52))
                        : (pressed ? RGB(216, 216, 216) : RGB(232, 232, 232));
        }
        HBRUSH brush = CreateSolidBrush(fill);
        FillRect(dc, &tile, brush);
        DeleteObject(brush);
        if (font) {
            SetTextColor(dc, ink);
            DrawTextW(dc, glyphs + button, 1, &tile,
                      DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX);
        } else if (!theme || FAILED(DrawThemeBackground(
                       theme, dc, parts[button], !enabled ? 4 : pressed ? 3 : hot ? 2 : 1,
                       &tile, nullptr))) {
            DrawFrameControl(dc, &tile, DFC_CAPTION, classic[button] |
                (!enabled ? DFCS_INACTIVE : pressed ? DFCS_PUSHED : 0));
        }
    }
    if (font) {
        SelectObject(dc, previous);
        DeleteObject(font);
    }
    if (theme) {
        CloseThemeData(theme);
    }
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
    const bool over = PtInRect(&layout.bounds, point) &&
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
    if (alpha != panel.alpha) {
        SetLayeredWindowAttributes(panel.window, 0, alpha, LWA_ALPHA);
        panel.alpha = alpha;
    }

    const bool resized = !EqualRect(&layout.bounds, &panel.layout.bounds) ||
                         layout.dpi != panel.layout.dpi;
    panel.layout = layout;
    if (resized || (alpha != 0 && !IsWindowVisible(panel.window))) {
        const RECT& r = layout.bounds;
        SetWindowPos(panel.window, nullptr, r.left, r.top, r.right - r.left,
                     r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE |
                     (alpha != 0 ? SWP_SHOWWINDOW : 0));
    }
    const int hot = over ? CaptionPanelButtonAt(layout, point) : -1;
    const bool zoomed = IsZoomed(panel.owner);
    if (resized || hot != panel.hot || zoomed != panel.zoomed) {
        panel.hot = hot;
        panel.zoomed = zoomed;
        if (!over) {
            panel.pressed = -1;
        }
        InvalidateRect(panel.window, nullptr, FALSE);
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
            InvalidateRect(window, nullptr, FALSE);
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
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }
        case WM_PAINT: {
            PAINTSTRUCT paint{};
            HDC dc = BeginPaint(window, &paint);
            PaintCaptionPanel(*panel, dc);
            EndPaint(window, &paint);
            return 0;
        }
        case WM_THEMECHANGED:
        case WM_SETTINGCHANGE:
        case WM_SYSCOLORCHANGE:
            InvalidateRect(window, nullptr, FALSE);
            break;
        case WM_NCDESTROY:
            SetWindowLongPtrW(window, GWLP_USERDATA, 0);
            if (g_captionPanel == panel) {
                g_captionPanel = nullptr;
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
    // The close button's area activates the panel. When it is displayed,
    // hovering over any of the three buttons keeps it open.
    if (!CaptionPanelEligible(owner)) {
        return;
    }
    const auto layout = GetCaptionPanelLayout(owner);
    if (CaptionPanelButtonAt(layout, point) != 2 ||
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
    if (!SetLayeredWindowAttributes(window, 0, 0, LWA_ALPHA) ||
        !SetTimer(window, kCaptionPanelTimer, kCaptionPanelInterval, nullptr)) {
        DestroyWindow(window);
        return;
    }
    g_captionPanel = new CaptionPanel{owner, window, layout};
    SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(g_captionPanel));
    UpdateCaptionPanel(*g_captionPanel, point, now);
}
