// Owned, non-activating caption buttons for a frameless window.
#include "common.h"

static constexpr WCHAR kCaptionPanelClass[] = L"HyprlandWindowsCaptionPanel_" WH_MOD_ID;
// Missing from the MinGW headers bundled with Windhawk.
static constexpr DWORD kNoRedirectionBitmap = 0x00200000L;
static constexpr UINT_PTR kCaptionPanelTimer = 1;
static constexpr UINT kCaptionPanelInterval = 16;
static constexpr WindowAction kCaptionPanelActions[] = {
    WindowAction::Minimize, WindowAction::ToggleMaximize, WindowAction::Close,
};
static constexpr unsigned kAllCaptionPanelButtons = (1u << ARRAYSIZE(kCaptionPanelActions)) - 1;

struct CaptionPanelLayout {
    RECT bounds{};
    RECT reveal{};
    UINT dpi = USER_DEFAULT_SCREEN_DPI;
    int buttonWidth = 0;
    unsigned buttons = 0;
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

struct CaptionPanel : std::enable_shared_from_this<CaptionPanel> {
    CaptionPanel(HWND owner, HWND window, HWND visual, ULONGLONG ownerId,
                 CaptionPanelLayout layout)
        : owner(owner), window(window), visual(visual), ownerId(ownerId), layout(layout) {}

    HWND owner = nullptr;
    HWND window = nullptr;
    HWND visual = nullptr;
    ULONGLONG ownerId = 0;
    CaptionPanelLayout layout;
    CaptionPanelFade fade;
    BYTE alpha = 0;
    int hot = -1;
    WindowAction pressed = WindowAction::None;
    bool captured = false;
    bool zoomed = false;
    bool dirty = true;
    bool updating = false;
    CaptionPanelSurface surface;
};

static thread_local CaptionPanel* g_captionPanel;
static thread_local bool g_creatingCaptionPanel;
static thread_local bool g_destroyingCaptionPanel;
static std::mutex g_captionPanelClassMutex;
static HINSTANCE g_captionPanelModule;

static int CaptionRevealDistance(int configured, int fallback, int available, UINT dpi) {
    if (configured == 0) {
        return fallback;
    }
    const int scaled = MulDiv(configured, dpi, USER_DEFAULT_SCREEN_DPI);
    return scaled < 0 ? available : std::clamp(scaled, 1, available);
}

static CaptionPanelLayout MakeCaptionPanelLayout(RECT frame, UINT dpi,
                                                 unsigned buttons = kAllCaptionPanelButtons) {
    const int count = std::bitset<ARRAYSIZE(kCaptionPanelActions)>(buttons).count();
    if (!count || IsRectEmpty(&frame)) {
        return {};
    }
    const int width = std::min<int>(GetSystemMetricsForDpi(SM_CXSIZE, dpi),
                                    (frame.right - frame.left) / count);
    const int height = std::min<int>(
        GetSystemMetricsForDpi(SM_CYSIZE, dpi), frame.bottom - frame.top);
    if (width <= 0 || height <= 0) {
        return {};
    }
    const int revealWidth = CaptionRevealDistance(g_settings.captionPanelRevealWidth,
        count * width, frame.right - frame.left, dpi);
    const int revealHeight = CaptionRevealDistance(g_settings.captionPanelRevealHeight,
        height, frame.bottom - frame.top, dpi);
    return {{frame.right - count * width, frame.top, frame.right, frame.top + height},
            {frame.right - revealWidth, frame.top, frame.right, frame.top + revealHeight},
            dpi, width, buttons};
}

static CaptionPanelLayout GetCaptionPanelLayout(HWND owner) {
    const RECT frame = CaptionFrameOf(owner);
    unsigned buttons = 0;
    for (size_t i = 0; i < ARRAYSIZE(kCaptionPanelActions); ++i) {
        if (CanTakeAction(owner, kCaptionPanelActions[i])) {
            buttons |= 1u << i;
        }
    }
    return MakeCaptionPanelLayout(frame, WindowDpi(owner), buttons);
}

static bool CaptionPanelEligible(HWND owner) {
    return !g_uninitializing && g_settings.captionPanelEnabled && owner &&
           IsWindowVisible(owner) && IsWindowEnabled(owner) &&
           !IsIconic(owner) && IsFrameless(owner) && IsNativeCaptionHidden(owner);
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

static WindowAction CaptionPanelActionAt(const CaptionPanelLayout& layout, int slot) {
    if (slot < 0) {
        return WindowAction::None;
    }
    for (size_t i = 0; i < ARRAYSIZE(kCaptionPanelActions); ++i) {
        if ((layout.buttons & (1u << i)) && slot-- == 0) {
            return kCaptionPanelActions[i];
        }
    }
    return WindowAction::None;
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
};

// WinUI Common_themeresources_any.xaml: TextFillColorTertiary and Primary.
static constexpr CaptionPanelPalette kCaptionPanelLight = {
    {RGB(0, 0, 0), 0x72}, {RGB(0, 0, 0), 0xE4},
};
static constexpr CaptionPanelPalette kCaptionPanelDark = {
    {RGB(255, 255, 255), 0x87}, {RGB(255, 255, 255), 0xFF},
};

static CaptionPanelPalette GetCaptionPanelPalette(HWND owner) {
    HIGHCONTRASTW contrast{sizeof(contrast)};
    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(contrast), &contrast, 0) &&
        (contrast.dwFlags & HCF_HIGHCONTRASTON)) {
        return {{GetSysColor(COLOR_WINDOWTEXT), 255}, {GetSysColor(COLOR_HOTLIGHT), 255}};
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
    int slot = 0;
    for (size_t i = 0; i < ARRAYSIZE(glyphs); ++i) {
        if (!(panel.layout.buttons & (1u << i))) {
            continue;
        }
        RECT tile{slot * panel.layout.buttonWidth, 0,
                  (slot + 1) * panel.layout.buttonWidth, client.bottom};
        colors[slot] = panel.hot == slot ? palette.hover : palette.normal;
        DrawTextW(dc, glyphs + i, 1, &tile,
                  DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_NOPREFIX);
        ++slot;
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

static bool IsLiveCaptionPanel(const CaptionPanel& panel) {
    return g_captionPanel == &panel && !g_uninitializing &&
           FramelessWindowId(panel.owner) == panel.ownerId;
}

struct CaptionPanelOperation {
    explicit CaptionPanelOperation(bool& active) : active(active), previous(active) {
        active = true;
    }
    ~CaptionPanelOperation() { active = previous; }
    bool& active;
    bool previous;
};

static void CancelCaptionPanelPress(CaptionPanel& panel) {
    panel.pressed = WindowAction::None;
    if (std::exchange(panel.captured, false) && GetCapture() == panel.window) {
        ReleaseCapture();
    }
}

void CancelCaptionPanelPressFromOtherWindow() {
    if (g_captionPanel && g_captionPanel->pressed != WindowAction::None) {
        const auto panel = g_captionPanel->shared_from_this();
        CancelCaptionPanelPress(*panel);
    }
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
           IsLiveCaptionPanel(panel) &&
           SetWindowPos(panel.visual, above, 0, 0, 0, 0, flags) &&
           IsLiveCaptionPanel(panel);
}

static void UpdateCaptionPanel(CaptionPanel& panel, POINT point, DWORD now) {
    const auto lifetime = panel.shared_from_this();
    if (panel.updating || !IsLiveCaptionPanel(panel)) {
        return;
    }
    const CaptionPanelOperation updating(panel.updating);
    if (!CaptionPanelEligible(panel.owner)) {
        DestroyWindow(panel.window);
        return;
    }
    const auto layout = GetCaptionPanelLayout(panel.owner);
    if (IsRectEmpty(&layout.bounds)) {
        DestroyWindow(panel.window);
        return;
    }
    const bool hasAppControls = HasAppCaptionControls(panel.owner, now);
    if (!IsLiveCaptionPanel(panel)) {
        return;
    }
    if (hasAppControls) {
        DestroyWindow(panel.window);
        return;
    }
    // The z-order can change after the panel opens. Put it beside its owner
    // before treating a hit on the panel as a hit on that owner.
    if (IsWindowVisible(panel.window) && !PlaceCaptionPanel(panel)) {
        if (IsLiveCaptionPanel(panel)) {
            DestroyWindow(panel.window);
        }
        return;
    }
    const bool over = (PtInRect(&layout.bounds, point) || PtInRect(&layout.reveal, point)) &&
                      CaptionPanelOwnsPoint(panel.owner, panel.window, point);
    if (!IsLiveCaptionPanel(panel)) {
        return;
    }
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
    const bool changed = resized || layout.buttons != panel.layout.buttons;
    const int hot = over ? CaptionPanelButtonAt(layout, point) : -1;
    const bool zoomed = IsZoomed(panel.owner);
    if (panel.pressed != WindowAction::None &&
        (changed || zoomed != panel.zoomed ||
         (!panel.captured && CaptionPanelActionAt(layout, hot) != panel.pressed))) {
        CancelCaptionPanelPress(panel);
        if (!IsLiveCaptionPanel(panel)) {
            return;
        }
    }
    panel.layout = layout;
    if (changed || hot != panel.hot || zoomed != panel.zoomed) {
        panel.hot = hot;
        panel.zoomed = zoomed;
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
        !IsLiveCaptionPanel(panel) ||
        (resized && !SetWindowPos(panel.window, nullptr, position.x, position.y,
                                 size.cx, size.cy, SWP_NOACTIVATE | SWP_NOZORDER))) {
        if (IsLiveCaptionPanel(panel)) {
            DestroyWindow(panel.window);
        }
        return;
    }
    if (!IsLiveCaptionPanel(panel)) {
        return;
    }
    panel.alpha = alpha;
    panel.dirty = false;
    if (!IsWindowVisible(panel.window) && !PlaceCaptionPanel(panel) &&
        IsLiveCaptionPanel(panel)) {
        DestroyWindow(panel.window);
    }
}

static LRESULT CALLBACK CaptionPanelProc(HWND window, UINT message, WPARAM wp, LPARAM lp) {
    ModRef ref;
    auto* data = reinterpret_cast<std::shared_ptr<CaptionPanel>*>(
        GetWindowLongPtrW(window, GWLP_USERDATA));
    if (!data || (g_uninitializing && message != WM_NCDESTROY)) {
        return DefWindowProcW(window, message, wp, lp);
    }
    const auto panel = *data;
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
            // Button-up can still be queued when the timer runs. Use the
            // button state attached to mouse input to cancel a stale press.
            if (message == WM_MOUSEMOVE && panel->pressed != WindowAction::None &&
                !(wp & MK_LBUTTON)) {
                CancelCaptionPanelPress(*panel);
                if (!IsLiveCaptionPanel(*panel)) {
                    return 0;
                }
            }
            POINT point{};
            if (GetCursorPos(&point)) {
                UpdateCaptionPanel(*panel, point, GetTickCount());
            } else {
                DestroyWindow(window);
            }
            return 0;
        }
        case WM_CANCELMODE:
        case WM_CAPTURECHANGED:
            CancelCaptionPanelPress(*panel);
            return 0;
        case WM_MOUSELEAVE:
            if (!panel->captured) {
                CancelCaptionPanelPress(*panel);
            }
            return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP: {
            POINT point{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            if (!ClientToScreen(window, &point)) {
                CancelCaptionPanelPress(*panel);
                return 0;
            }
            const auto action = CaptionPanelActionAt(panel->layout,
                CaptionPanelButtonAt(panel->layout, point));
            if (message == WM_LBUTTONDOWN) {
                CancelCaptionPanelPress(*panel);
                if (action == WindowAction::None || !IsLiveCaptionPanel(*panel) ||
                    !CanTakeAction(panel->owner, action)) {
                    return 0;
                }
                // An inactive popup can't capture the outside of its bounds.
                // Keep it non-activating and cancel on leave instead.
                if (GetForegroundWindow() == panel->owner) {
                    SetCapture(window);
                    if (!IsLiveCaptionPanel(*panel)) {
                        if (GetCapture() == window) {
                            ReleaseCapture();
                        }
                        return 0;
                    }
                    panel->captured = GetCapture() == window;
                }
                TRACKMOUSEEVENT tracking{sizeof(tracking), TME_LEAVE, window, 0};
                if (panel->captured || TrackMouseEvent(&tracking)) {
                    panel->pressed = action;
                }
            } else {
                const auto pressed = panel->pressed;
                const bool captureIntact = !panel->captured || GetCapture() == window;
                CancelCaptionPanelPress(*panel);
                if (!captureIntact || action == WindowAction::None || pressed != action ||
                    !IsLiveCaptionPanel(*panel) || !CaptionPanelEligible(panel->owner)) {
                    return 0;
                }
                const auto currentLayout = GetCaptionPanelLayout(panel->owner);
                if (!EqualRect(&currentLayout.bounds, &panel->layout.bounds) ||
                    currentLayout.buttons != panel->layout.buttons ||
                    currentLayout.dpi != panel->layout.dpi ||
                    IsZoomed(panel->owner) != panel->zoomed) {
                    UpdateCaptionPanel(*panel, point, GetTickCount());
                    return 0;
                }
                if (!HasAppCaptionControls(panel->owner, GetTickCount(), true) &&
                    IsLiveCaptionPanel(*panel) && PlaceCaptionPanel(*panel) &&
                    CaptionPanelOwnsPoint(panel->owner, window, point) &&
                    IsLiveCaptionPanel(*panel) &&
                    CaptionPanelActionAt(panel->layout, CaptionPanelButtonAt(panel->layout, point)) == action &&
                    CanTakeAction(panel->owner, action)) {
                    RequestWindowAction(panel->owner, action);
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
        case WM_NCDESTROY: {
            const CaptionPanelOperation destroying(g_destroyingCaptionPanel);
            SetWindowLongPtrW(window, GWLP_USERDATA, 0);
            if (g_captionPanel == panel.get()) {
                g_captionPanel = nullptr;
            }
            CancelCaptionPanelPress(*panel);
            delete data;
            return DefWindowProcW(window, message, wp, lp);
        }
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

bool UnregisterCaptionPanelClass() {
    std::lock_guard lock(g_captionPanelClassMutex);
    if (g_captionPanelModule && !UnregisterClassW(kCaptionPanelClass, g_captionPanelModule)) {
        return false;
    }
    g_captionPanelModule = nullptr;
    return true;
}

bool IsCaptionPanelWindow(HWND hwnd) {
    return g_captionPanel && (g_captionPanel->window == hwnd || g_captionPanel->visual == hwnd);
}

void DismissCaptionPanel(HWND owner) {
    if (g_captionPanel && g_captionPanel->owner == owner) {
        DestroyWindow(g_captionPanel->window);
    }
}

struct CaptionPanelDpiContext {
    DPI_AWARENESS_CONTEXT previous = nullptr;

    explicit CaptionPanelDpiContext(HWND owner) {
        const auto context = GetWindowDpiAwarenessContext(owner);
        if (context && !AreDpiAwarenessContextsEqual(context, GetThreadDpiAwarenessContext())) {
            previous = SetThreadDpiAwarenessContext(context);
        }
    }

    ~CaptionPanelDpiContext() {
        if (previous) {
            SetThreadDpiAwarenessContext(previous);
        }
    }
};

void OnCaptionPanelMouseMove(HWND hwnd, POINT point) {
    if (g_uninitializing || g_creatingCaptionPanel || g_destroyingCaptionPanel ||
        IsProbingAppCaption()) {
        return;
    }
    const HWND owner = GetAncestor(hwnd, GA_ROOT);
    const DWORD now = GetTickCount();
    if (g_captionPanel && g_captionPanel->owner != owner) {
        DismissCaptionPanel(g_captionPanel->owner);
    }
    if (owner && GetWindowThreadProcessId(owner, nullptr) != GetCurrentThreadId()) {
        // The shared property is visible even from an embedded view in a
        // different process. The owner rechecks eligibility and the cursor.
        if (GetPropW(owner, kManagedFrameProperty)) {
            const auto layout = MakeCaptionPanelLayout(CaptionFrameOf(owner), WindowDpi(owner));
            if (PtInRect(&layout.reveal, point)) {
                PostMessageW(owner, g_msgFrameless, kActionCaptionHover, 0);
            }
        }
        return;
    }
    const CaptionPanelDpiContext dpi(owner);
    if (dpi.previous && !GetCursorPos(&point)) {
        return;
    }
    if (g_captionPanel && g_captionPanel->owner == owner) {
        UpdateCaptionPanel(*g_captionPanel, point, now);
        return;
    }
    if (!CaptionPanelEligible(owner)) {
        return;
    }
    const CaptionPanelOperation creating(g_creatingCaptionPanel);
    const ULONGLONG id = FramelessWindowId(owner);
    const auto layout = GetCaptionPanelLayout(owner);
    if (!id || IsRectEmpty(&layout.bounds) || !PtInRect(&layout.reveal, point) ||
        !CaptionPanelOwnsPoint(owner, nullptr, point)) {
        return;
    }
    if (HasAppCaptionControls(owner, now) || g_captionPanel ||
        !CaptionPanelEligible(owner) || FramelessWindowId(owner) != id) {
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
    if (g_uninitializing || FramelessWindowId(owner) != id) {
        if (IsWindow(window)) {
            DestroyWindow(window);
        }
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
    const auto panel = std::make_shared<CaptionPanel>(owner, window, visual, id, layout);
    auto handle = std::make_unique<std::shared_ptr<CaptionPanel>>(panel);
    {
        std::lock_guard admission(g_registrationMutex);
        if (!g_uninitializing && FramelessWindowId(owner) == id &&
            IsWindow(window) && IsWindow(visual)) {
            SetLastError(ERROR_SUCCESS);
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(handle.get()));
            if (GetLastError() == ERROR_SUCCESS) {
                g_captionPanel = panel.get();
                handle.release();
            }
        }
    }
    if (!g_captionPanel) {
        if (IsWindow(window)) {
            DestroyWindow(window);
        }
        return;
    }
    UpdateCaptionPanel(*panel, point, now);
}
