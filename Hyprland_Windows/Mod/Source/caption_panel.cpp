// Owned, non-activating caption buttons for a frameless window.
#include "common.h"

static constexpr WCHAR kCaptionPanelClass[] = L"HyprlandWindowsCaptionPanel_" WH_MOD_ID;
// Missing from the MinGW headers bundled with Windhawk.
static constexpr DWORD kNoRedirectionBitmap = 0x00200000L;
static constexpr UINT_PTR kCaptionPanelTimer = 1;
static constexpr UINT kCaptionPanelInterval = 16;
static constexpr DWORD kCaptionButtonCheckInterval = 100;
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
    HWND visual = nullptr;
    CaptionPanelLayout layout;
    CaptionPanelFade fade;
    DWORD lastButtonCheck = 0;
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
    const int width = std::min<int>(GetSystemMetricsForDpi(SM_CXSIZE, dpi),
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
    if (g_uninitializing || !g_settings.captionPanelEnabled || !owner ||
        !IsWindowVisible(owner) || !IsWindowEnabled(owner) ||
        IsIconic(owner) || !IsFrameless(owner)) {
        return false;
    }
    // The classic-menu mode removes WS_CAPTION. The other mode keeps the
    // style and removes the title bar by extending the client area upwards.
    if ((GetWindowLongPtrW(owner, GWL_STYLE) & WS_CAPTION) != WS_CAPTION) {
        return true;
    }
    RECT frame{};
    POINT clientTop{};
    return GetWindowRect(owner, &frame) && ClientToScreen(owner, &clientTop) &&
           clientTop.y <= frame.top + MaximizedTopInset(owner, frame);
}

static bool IsCaptionButtonAt(HWND hwnd, POINT screen) {
    const DWORD thread = GetCurrentThreadId();
    const LPARAM position = MAKELPARAM(screen.x, screen.y);
    // Child chrome can return a button hit even when the frame reports a
    // regular caption or client area. Stay on the owner's UI thread.
    while (hwnd && GetWindowThreadProcessId(hwnd, nullptr) == thread) {
        const LRESULT hit = SendMessageW(hwnd, WM_NCHITTEST, 0, position);
        if (hit == HTMINBUTTON || hit == HTMAXBUTTON || hit == HTCLOSE || hit == HTHELP) {
            return true;
        }
        POINT client = screen;
        MapWindowPoints(nullptr, hwnd, &client, 1);
        const HWND child = ChildWindowFromPointEx(hwnd, client,
                                                 CWP_SKIPDISABLED | CWP_SKIPINVISIBLE);
        if (child == hwnd) {
            break;
        }
        hwnd = child;
    }
    return false;
}

static bool HasAppCaptionButtons(HWND owner, CaptionPanelLayout layout) {
    // An app that draws its own caption can keep returning its button hits
    // after the native frame has gone. Ask it directly, even behind our popup.
    static thread_local bool probing;
    if (std::exchange(probing, true)) {
        return true;
    }
    const LONG middle = layout.bounds.top + (layout.bounds.bottom - layout.bounds.top) / 2;
    // The reveal strip can be above the app's buttons even when their hit
    // targets still overlap the lower part of the panel.
    const LONG bottom = layout.bounds.bottom - 1;
    bool found = false;
    for (int i = 0; i < (int)ARRAYSIZE(kCaptionPanelActions); ++i) {
        const LONG x = layout.bounds.right - 1 - layout.buttonWidth / 2 -
                       i * layout.buttonWidth;
        if (IsCaptionButtonAt(owner, {x, bottom}) ||
            (middle != bottom && IsCaptionButtonAt(owner, {x, middle}))) {
            found = true;
            break;
        }
    }
    probing = false;
    return found;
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

static HFONT CaptionPanelFont(HDC dc, int height) {
    for (PCWSTR family : {L"Segoe Fluent Icons", L"Segoe MDL2 Assets"}) {
        HFONT font = CreateFontW(-height,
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

struct CaptionPanelInk {
    COLORREF color;
    BYTE opacity;
};

struct CaptionPanelPalette {
    CaptionPanelInk normal;
    CaptionPanelInk hover;
    CaptionPanelInk disabled;
};

// WinUI Common_themeresources_any.xaml: TextFillColorTertiary, Primary, Disabled.
static constexpr CaptionPanelPalette kCaptionPanelLight = {
    {RGB(0, 0, 0), 0x72}, {RGB(0, 0, 0), 0xE4}, {RGB(0, 0, 0), 0x5C},
};
static constexpr CaptionPanelPalette kCaptionPanelDark = {
    {RGB(255, 255, 255), 0x87}, {RGB(255, 255, 255), 0xFF}, {RGB(255, 255, 255), 0x5D},
};

static CaptionPanelPalette GetCaptionPanelPalette(HWND owner) {
    HIGHCONTRASTW contrast{sizeof(contrast)};
    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
        (contrast.dwFlags & HCF_HIGHCONTRASTON)) {
        return {{GetSysColor(COLOR_WINDOWTEXT), 255}, {GetSysColor(COLOR_HOTLIGHT), 255},
                {GetSysColor(COLOR_GRAYTEXT), 255}};
    }
    BOOL supportsDark = FALSE;
    DwmGetWindowAttribute(owner, DWMWA_USE_IMMERSIVE_DARK_MODE,
                          &supportsDark, sizeof(supportsDark));
    DWORD light = 1;
    DWORD size = sizeof(light);
    const bool dark = supportsDark && RegGetValueW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size) == ERROR_SUCCESS &&
        !light;
    return dark ? kCaptionPanelDark : kCaptionPanelLight;
}

static bool PaintCaptionPanel(CaptionPanel& panel, const CaptionPanelPalette& palette) {
    auto& surface = panel.surface;
    HDC dc = surface.dc;
    HFONT font = CaptionPanelFont(dc, MulDiv(10, panel.layout.dpi, USER_DEFAULT_SCREEN_DPI));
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
    CaptionPanelInk colors[ARRAYSIZE(glyphs)]{};
    for (int button = 0; button < (int)ARRAYSIZE(glyphs); ++button) {
        RECT tile{button * panel.layout.buttonWidth, 0,
                  (button + 1) * panel.layout.buttonWidth, client.bottom};
        const bool enabled = CaptionPanelButtonEnabled(panel.owner, button);
        colors[button] = enabled ? (panel.hot == button ? palette.hover : palette.normal)
                                 : palette.disabled;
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
            const auto [ink, opacity] = colors[x / panel.layout.buttonWidth];
            const DWORD coverage = ((pixel & 0xFF) * opacity + 127) / 255;
            pixel = (coverage << 24) |
                    ((GetRValue(ink) * coverage / 255) << 16) |
                    ((GetGValue(ink) * coverage / 255) << 8) |
                    (GetBValue(ink) * coverage / 255);
        }
    }
    return true;
}

static bool PlaceCaptionPanel(const CaptionPanel& panel) {
    // Keep the glyphs and click area beside their owner in the z-order so
    // an overlapping window also covers the corresponding part of the panel.
    HWND above = GetWindow(panel.owner, GW_HWNDPREV);
    if (above == panel.window && GetWindow(panel.window, GW_HWNDPREV) == panel.visual &&
        IsWindowVisible(panel.window) && IsWindowVisible(panel.visual)) {
        return true;
    }
    while (above == panel.window || above == panel.visual) {
        above = GetWindow(above, GW_HWNDPREV);
    }
    const bool topmost = GetWindowLongPtrW(panel.owner, GWL_EXSTYLE) & WS_EX_TOPMOST;
    if (!above || (!topmost && (GetWindowLongPtrW(above, GWL_EXSTYLE) & WS_EX_TOPMOST))) {
        above = topmost ? HWND_TOPMOST : HWND_TOP;
    }

    constexpr UINT flags = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE |
                           SWP_NOOWNERZORDER | SWP_SHOWWINDOW;
    return SetWindowPos(panel.window, above, 0, 0, 0, 0, flags) &&
           SetWindowPos(panel.visual, above, 0, 0, 0, 0, flags);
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
    if (now - panel.lastButtonCheck >= kCaptionButtonCheckInterval) {
        const HWND window = panel.window;
        panel.lastButtonCheck = now;
        const bool hasAppButtons = HasAppCaptionButtons(panel.owner, layout);
        if (g_captionPanel != &panel || panel.window != window) {
            return;
        }
        if (hasAppButtons) {
            DestroyWindow(window);
            return;
        }
    }
    // The z-order can change after the panel opens. Put it beside its owner
    // before treating a hit on the panel as a hit on that owner.
    if (IsWindowVisible(panel.window) && !PlaceCaptionPanel(panel)) {
        DestroyWindow(panel.window);
        return;
    }
    const bool over = (PtInRect(&layout.bounds, point) || PtInRect(&layout.reveal, point)) &&
                      CaptionPanelOwnsPoint(panel.owner, panel.window, point);
    const BYTE target = over ? 255 : 0;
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
    if (panel.dirty && (!panel.surface.Resize(size) ||
                        !PaintCaptionPanel(panel, GetCaptionPanelPalette(panel.owner)))) {
        DestroyWindow(panel.window);
        return;
    }
    POINT position{r.left, r.top};
    POINT source{};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA};
    if (!UpdateLayeredWindow(panel.visual, nullptr, &position, &size,
                             panel.surface.dc, &source, 0, &blend, ULW_ALPHA) ||
        (resized && !SetWindowPos(panel.window, nullptr, position.x, position.y,
                                 size.cx, size.cy, SWP_NOACTIVATE | SWP_NOZORDER))) {
        DestroyWindow(panel.window);
        return;
    }
    panel.alpha = alpha;
    panel.dirty = false;
    if (!IsWindowVisible(panel.window) && !PlaceCaptionPanel(panel)) {
        DestroyWindow(panel.window);
    }
}

static LRESULT CALLBACK CaptionPanelProc(HWND window, UINT message, WPARAM wp, LPARAM lp) {
    ModRef ref;
    auto* panel = reinterpret_cast<CaptionPanel*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (!panel) {
        return DefWindowProcW(window, message, wp, lp);
    }
    switch (message) {
        case WM_NCHITTEST:
            return HTCLIENT;
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;
        case WM_SETCURSOR:
            SetCursor(LoadCursorW(nullptr, IDC_ARROW));
            return TRUE;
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
                    CaptionPanelButtonEnabled(panel->owner, button) &&
                    !HasAppCaptionButtons(panel->owner, panel->layout) &&
                    g_captionPanel == panel && panel->window == window &&
                    PlaceCaptionPanel(*panel) &&
                    CaptionPanelOwnsPoint(panel->owner, window, point)) {
                    RequestWindowAction(panel->owner, kCaptionPanelActions[button]);
                }
            }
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
    return g_captionPanel && (g_captionPanel->window == hwnd || g_captionPanel->visual == hwnd);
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
    // popups on the owner's thread so the frame can destroy them synchronously.
    if (GetWindowThreadProcessId(owner, nullptr) != GetCurrentThreadId()) {
        PostMessageW(owner, g_msgFrameless, kActionCaptionHover, 0);
        return;
    }
    if (HasAppCaptionButtons(owner, layout) || g_captionPanel || !IsWindow(owner)) {
        return;
    }
    const HINSTANCE module = RegisterCaptionPanelClass();
    if (!module) {
        return;
    }
    const RECT& r = layout.bounds;
    constexpr DWORD popupStyle = WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    // Layered windows pass clicks through alpha-zero pixels. Use a separate
    // window with no redirection bitmap to receive input over the whole panel.
    const HWND window = CreateWindowExW(kNoRedirectionBitmap | popupStyle, kCaptionPanelClass,
        L"", WS_POPUP, r.left, r.top, r.right - r.left, r.bottom - r.top,
        owner, nullptr, module, nullptr);
    if (!window) {
        return;
    }
    const HWND visual = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | popupStyle, kCaptionPanelClass,
        L"", WS_POPUP, r.left, r.top, r.right - r.left, r.bottom - r.top,
        window, nullptr, module, nullptr);
    if (!visual || !SetTimer(window, kCaptionPanelTimer, kCaptionPanelInterval, nullptr)) {
        DestroyWindow(window);
        return;
    }
    g_captionPanel = new CaptionPanel{owner, window, visual, layout};
    g_captionPanel->lastButtonCheck = now;
    SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(g_captionPanel));
    UpdateCaptionPanel(*g_captionPanel, point, now);
}
