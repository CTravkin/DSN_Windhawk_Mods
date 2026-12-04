// Hiding and restoring a window's title bar, and the per-window
// bookkeeping that goes with it. Runs on the window's own thread.
#include "common.h"

UINT g_msgFrameless;  // RegisterWindowMessage, set in Wh_ModInit
UINT g_msgEdgeInput;

struct CornerOverride {
    DWM_WINDOW_CORNER_PREFERENCE original = DWMWCP_DEFAULT;
    DWM_WINDOW_CORNER_PREFERENCE applied = DWMWCP_DEFAULT;
};

struct CaptionProbe {
    bool known = false;
    bool found = false;
    DWORD checked = 0;
};

struct FramelessState {
    ULONGLONG id = 0;
    CornerOverride corners;
    // The current automatic policy can restore this window if it stops matching.
    bool autoHidden = false;
    // Style bits removed from the window (KeepMenu mode), restored later.
    DWORD removedStyle = 0;
    bool keepMenu = false;
    bool changingMenuStyle = false;
    bool restoreAfterStyleChange = false;
    bool reconcileAfterStyleChange = false;
    // Hide mode: the menu bar is drawn for now, while the keyboard is in it.
    bool menuBarShown = false;
    LONG heightCompensation = 0;
    UINT compensationDpi = USER_DEFAULT_SCREEN_DPI;
    struct {
        CaptionProbe buttons;
        CaptionProbe dragArea;
    } captionProbes;
};
std::mutex g_windowsMutex;
std::unordered_map<HWND, FramelessState> g_windows;
static std::unordered_map<HWND, HWND> g_edgeChildren;
static std::unordered_set<HWND> g_manuallyShownWindows;
static ULONGLONG g_nextFramelessWindowId;

static HANDLE ManagedFrameMarker() {
    // Wh_ModUninit can leave an older image mapped while its window's thread
    // is unresponsive. Only that image may restore and release the frame.
    return reinterpret_cast<HANDLE>(&g_windows);
}

struct CaptionQuery {
    HWND hwnd;
    LPARAM point;
    CaptionSource source = CaptionSource::None;
};

static thread_local CaptionQuery* g_captionQuery;
static thread_local CaptionQuery g_lastCaptionHit{};
static thread_local ULONGLONG g_lastCaptionHitId;
static thread_local DWORD g_lastCaptionHitTime;
static constexpr DWORD kCaptionCheckInterval = 100;

ULONGLONG FramelessWindowId(HWND hwnd) {
    std::lock_guard lock(g_windowsMutex);
    const auto it = g_windows.find(hwnd);
    return it != g_windows.end() ? it->second.id : 0;
}

static void InvalidateCaptionHit(HWND hwnd) {
    if (g_lastCaptionHit.hwnd == hwnd) {
        g_lastCaptionHitId = 0;
    }
    std::lock_guard lock(g_windowsMutex);
    const auto it = g_windows.find(hwnd);
    if (it != g_windows.end()) {
        it->second.captionProbes = {};
    }
}

static bool HasAppCaptionPart(HWND owner, AppCaptionPart part, DWORD now, bool refresh) {
    if (g_uninitializing || IsProbingAppCaption() ||
        GetWindowThreadProcessId(owner, nullptr) != GetCurrentThreadId()) {
        return false;
    }
    const bool buttons = part == AppCaptionPart::Buttons;
    const auto probeFor = [buttons](FramelessState& state) -> CaptionProbe& {
        return buttons ? state.captionProbes.buttons : state.captionProbes.dragArea;
    };
    ULONGLONG id;
    {
        std::lock_guard lock(g_windowsMutex);
        const auto it = g_windows.find(owner);
        if (it == g_windows.end()) {
            return false;
        }
        const auto& probe = probeFor(it->second);
        if (!refresh && probe.known && now - probe.checked < kCaptionCheckInterval) {
            return probe.found;
        }
        id = it->second.id;
    }

    const bool found = ProbeAppCaption(owner, part);
    std::lock_guard lock(g_windowsMutex);
    const auto it = g_windows.find(owner);
    if (it == g_windows.end() || it->second.id != id) {
        return false;
    }
    auto& probe = probeFor(it->second);
    if (probe.known && probe.found != found && g_lastCaptionHit.hwnd == owner) {
        g_lastCaptionHitId = 0;
    }
    probe = {true, found, now};
    return found;
}

bool HasAppCaptionButtons(HWND owner, DWORD now, bool refresh) {
    return HasAppCaptionPart(owner, AppCaptionPart::Buttons, now, refresh);
}

bool HasAppCaptionControls(HWND owner, DWORD now, bool refresh) {
    return HasAppCaptionButtons(owner, now, refresh) ||
           HasAppCaptionPart(owner, AppCaptionPart::DragArea, now, refresh);
}

static LRESULT QueryFramelessHit(CaptionQuery& query) {
    g_captionQuery = &query;
    const LRESULT hit = SendMessageW(query.hwnd, WM_NCHITTEST, 0, query.point);
    g_captionQuery = nullptr;
    return hit;
}

CaptionSource GetFramelessCaptionSource(HWND hwnd, LPARAM point) {
    if (g_uninitializing || g_captionQuery || IsProbingAppCaption() ||
        GetWindowThreadProcessId(hwnd, nullptr) != GetCurrentThreadId()) {
        return CaptionSource::None;
    }
    const ULONGLONG id = FramelessWindowId(hwnd);
    if (!id) {
        return CaptionSource::None;
    }
    // An app-owned caption returns the same HTCAPTION as a strip added by
    // the mod. Observe the origin of the result for this exact hit test.
    CaptionQuery query{hwnd, point};
    const LRESULT hit = QueryFramelessHit(query);
    if (hit != HTCAPTION || FramelessWindowId(hwnd) != id || g_uninitializing) {
        return CaptionSource::None;
    }
    return query.source == CaptionSource::None ? CaptionSource::Window : query.source;
}

static bool IsModTopEdgeDragPoint(HWND hwnd, LPARAM point) {
    if (!g_settings.topEdgeDrag || g_uninitializing || IsProbingAppCaption() ||
        AdjustHitTest(hwnd, HTCLIENT, point, false) != HTCAPTION) {
        return false;
    }
    // Cursor and mouse-move notifications immediately follow the hit test.
    // Use its exact result instead of sending it again for each notification.
    if (g_lastCaptionHit.hwnd == hwnd && g_lastCaptionHit.point == point &&
        g_lastCaptionHitId && g_lastCaptionHitId == FramelessWindowId(hwnd) &&
        GetTickCount() - g_lastCaptionHitTime < kCaptionCheckInterval) {
        return g_lastCaptionHit.source == CaptionSource::Mod;
    }
    return GetFramelessCaptionSource(hwnd, point) == CaptionSource::Mod;
}

static bool IsMenuBarShown(HWND hwnd);
static bool MenuBarRect(HWND hwnd, RECT* rect, bool withEdges);

static LRESULT ClassifyFramelessHit(HWND hwnd, ULONGLONG id, LRESULT original,
                                    LPARAM point, bool keepMenu) {
    if (!id || g_uninitializing || IsProbingAppCaption() ||
        FramelessWindowId(hwnd) != id) {
        return original;
    }
    const LRESULT adjusted = AdjustHitTest(hwnd, original, point, keepMenu);
    // Some custom title bars report HTCAPTION for their drag area but keep
    // their buttons in the client. A synthetic drag strip would cover them.
    if (adjusted == original || !IsNativeCaptionHidden(hwnd) ||
        (adjusted == HTCAPTION ? HasAppCaptionControls(hwnd, GetTickCount())
                               : HasAppCaptionButtons(hwnd)) ||
        FramelessWindowId(hwnd) != id ||
        g_uninitializing) {
        return original;
    }
    if (!keepMenu && GetMenu(hwnd) && IsMenuBarShown(hwnd)) {
        RECT bar{};
        const POINT pt{GET_X_LPARAM(point), GET_Y_LPARAM(point)};
        if (MenuBarRect(hwnd, &bar, false) && PtInRect(&bar, pt)) {
            return original;
        }
    }
    return adjusted;
}

bool IsFrameless(HWND hwnd) {
    std::lock_guard<std::mutex> lock(g_windowsMutex);
    return g_windows.count(hwnd) != 0;
}

bool CanAutomaticallyHide(HWND hwnd) {
    if (!g_settings.hideByDefault || !IsAutoHideCandidate(hwnd)) {
        return false;
    }
    std::lock_guard lock(g_windowsMutex);
    return !g_manuallyShownWindows.contains(hwnd) && !g_windows.contains(hwnd);
}

bool HasManuallyShownWindows() {
    std::lock_guard lock(g_windowsMutex);
    return !g_manuallyShownWindows.empty();
}

void ForgetManuallyShownWindow(HWND hwnd) {
    std::lock_guard lock(g_windowsMutex);
    g_manuallyShownWindows.erase(hwnd);
}

bool IsTopResizeHit(LRESULT hit) {
    return hit == HTTOP || hit == HTTOPLEFT || hit == HTTOPRIGHT;
}

static LRESULT FramelessEdgeHit(HWND hwnd, LPARAM point) {
    if (g_uninitializing || g_captionQuery || IsProbingAppCaption() ||
        !IsWindowEnabled(hwnd) || !IsWindowVisible(hwnd) || IsIconic(hwnd)) {
        return HTNOWHERE;
    }
    const auto wanted = AdjustHitTest(hwnd, HTCLIENT, point, false);
    const auto id = FramelessWindowId(hwnd);
    if (!id || wanted == HTCLIENT || !IsNativeCaptionHidden(hwnd)) {
        return HTNOWHERE;
    }
    CaptionQuery query{hwnd, point};
    const auto hit = QueryFramelessHit(query);
    if (g_uninitializing || FramelessWindowId(hwnd) != id) {
        return HTNOWHERE;
    }
    if (wanted == HTCAPTION && hit == HTCAPTION && query.source == CaptionSource::Mod) {
        return HTCAPTION;
    }
    return IsTopResizeHit(wanted) && IsTopResizeHit(hit) ? hit : HTNOWHERE;
}

bool FillsClientArea(HWND child, HWND root) {
    RECT client{}, childBounds{};
    POINT origin{};
    if (!GetClientRect(root, &client) || !ClientToScreen(root, &origin) ||
        !GetWindowRect(child, &childBounds)) {
        return false;
    }
    OffsetRect(&client, origin.x, origin.y);
    return EqualRect(&client, &childBounds);
}

static LRESULT CALLBACK EdgeChildSubclass(HWND child, UINT message, WPARAM wp,
                                          LPARAM lp, UINT_PTR id, DWORD_PTR refData) {
    ModRef ref;
    const bool toolbar = refData != 0;
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(child, EdgeChildSubclass, id);
        std::lock_guard lock(g_windowsMutex);
        const auto edge = g_edgeChildren.find(child);
        if (edge != g_edgeChildren.end()) {
            const auto frame = g_windows.find(edge->second);
            if (frame != g_windows.end()) {
                frame->second.captionProbes = {};
            }
            g_edgeChildren.erase(edge);
        }
    } else if (message == WM_NCHITTEST && !g_uninitializing &&
               !IsProbingAppCaption() && !g_captionQuery &&
               (g_settings.topEdgeResize || g_settings.topEdgeDrag)) {
        const HWND root = GetAncestor(child, GA_ROOT);
        const ULONGLONG rootId = FramelessWindowId(root);
        const auto hit = DefSubclassProc(child, message, wp, lp);
        if (!rootId || hit != HTCLIENT || GetAncestor(child, GA_ROOT) != root) {
            return hit;
        }
        bool keepMenu;
        {
            std::lock_guard lock(g_windowsMutex);
            const auto frame = g_windows.find(root);
            const auto edge = g_edgeChildren.find(child);
            if (frame == g_windows.end() || frame->second.id != rootId ||
                edge == g_edgeChildren.end() || edge->second != root) {
                return hit;
            }
            keepMenu = frame->second.keepMenu;
        }
        const LRESULT adjusted = AdjustHitTest(root, hit, lp, keepMenu);
        if (adjusted == hit ||
            !AreDpiAwarenessContextsEqual(GetWindowDpiAwarenessContext(child),
                                          GetWindowDpiAwarenessContext(root))) {
            return hit;
        }
        if (!toolbar) {
            // Embedded views can cover the entire client. Let a same-thread
            // frame receive hits in its active drag and resize bands.
            if (FillsClientArea(child, root) && FramelessEdgeHit(root, lp) != HTNOWHERE &&
                FramelessWindowId(root) == rootId && GetAncestor(child, GA_ROOT) == root) {
                return HTTRANSPARENT;
            }
            return hit;
        }
        POINT client{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        // A standard toolbar can share its empty area with the edge.
        // Actual toolbar buttons (including disabled ones) keep input.
        if (ScreenToClient(child, &client) &&
            SendMessageW(child, TB_HITTEST, 0, reinterpret_cast<LPARAM>(&client)) < 0 &&
            GetAncestor(child, GA_ROOT) == root &&
            ClassifyFramelessHit(root, rootId, hit, lp, keepMenu) != hit &&
            GetAncestor(child, GA_ROOT) == root) {
            return HTTRANSPARENT;
        }
        return hit;
    }
    return DefSubclassProc(child, message, wp, lp);
}

void TrackFramelessEdgeChild(HWND child) {
    const HWND root = GetAncestor(child, GA_ROOT);
    if (!root || root == child) {
        return;
    }
    const DWORD thread = GetCurrentThreadId();
    if (GetWindowThreadProcessId(root, nullptr) != thread ||
        GetWindowThreadProcessId(child, nullptr) != thread) {
        return;
    }
    std::lock_guard admission(g_registrationMutex);
    if (g_uninitializing) {
        return;
    }
    std::lock_guard lock(g_windowsMutex);
    const auto frame = g_windows.find(root);
    const auto edge = g_edgeChildren.find(child);
    if (frame == g_windows.end() || (edge != g_edgeChildren.end() && edge->second == root)) {
        return;
    }
    // Keep the toolbar distinction for the empty-area drag behavior.
    WCHAR windowClass[32];
    const bool toolbar = RealGetWindowClassW(child, windowClass, ARRAYSIZE(windowClass)) &&
                         _wcsicmp(windowClass, TOOLBARCLASSNAMEW) == 0;
    if (!TryInstallWindowSubclass(child, EdgeChildSubclass, kSubclassId, toolbar ? 1 : 0)) {
        return;
    }
    g_edgeChildren[child] = root;
    frame->second.captionProbes = {};
}

static BOOL CALLBACK TrackFramelessEdgeChildProc(HWND child, LPARAM) {
    TrackFramelessEdgeChild(child);
    return TRUE;
}

static void RemoveEdgeChildren(HWND root) {
    std::vector<HWND> children;
    {
        std::lock_guard lock(g_windowsMutex);
        std::erase_if(g_edgeChildren, [&](const auto& entry) {
            if (entry.second != root) {
                return false;
            }
            children.push_back(entry.first);
            return true;
        });
    }
    for (HWND child : children) {
        RemoveWindowSubclass(child, EdgeChildSubclass, kSubclassId);
    }
}

static bool ReadWindowCorners(HWND hwnd, DWM_WINDOW_CORNER_PREFERENCE* corners) {
    return SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE,
                                           corners, sizeof(*corners)));
}

static bool WriteWindowCorners(HWND hwnd, DWM_WINDOW_CORNER_PREFERENCE corners) {
    return SUCCEEDED(DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE,
                                           &corners, sizeof(corners)));
}

void ApplyCorners(HWND hwnd) {
    const auto wanted = static_cast<DWM_WINDOW_CORNER_PREFERENCE>(g_settings.corners.load());
    std::lock_guard lock(g_windowsMutex);
    const auto it = g_windows.find(hwnd);
    if (g_uninitializing || it == g_windows.end()) {
        return;
    }

    auto& corners = it->second.corners;
    if (wanted == DWMWCP_DEFAULT && corners.applied == DWMWCP_DEFAULT) {
        return;
    }
    DWM_WINDOW_CORNER_PREFERENCE current{};
    if (!ReadWindowCorners(hwnd, &current)) {
        return;
    }
    if (current != corners.applied) {
        corners = {};  // the application changed its preference
    }
    if (wanted == DWMWCP_DEFAULT) {
        if (corners.applied != DWMWCP_DEFAULT && WriteWindowCorners(hwnd, corners.original)) {
            corners = {};
        }
    } else if (current != wanted && WriteWindowCorners(hwnd, wanted)) {
        if (corners.applied == DWMWCP_DEFAULT) {
            corners.original = current;
        }
        corners.applied = wanted;
    }
}


std::vector<HWND> SnapshotFramelessWindows(bool autoHiddenOnly) {
    std::lock_guard<std::mutex> lock(g_windowsMutex);
    std::vector<HWND> result;
    if (!autoHiddenOnly) {
        result.reserve(g_windows.size());
    }
    for (const auto& [hwnd, state] : g_windows) {
        if (!autoHiddenOnly || state.autoHidden) {
            result.push_back(hwnd);
        }
    }
    return result;
}
static constexpr UINT kFrameChangeFlags = SWP_NOMOVE | SWP_NOZORDER |
    SWP_NOOWNERZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED;

void RefreshFrame(HWND hwnd) {
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, kFrameChangeFlags | SWP_NOSIZE);
}

struct FrameSize {
    RECT window{};
    LONG clientHeight = 0;
    UINT dpi = 0;
};

static FrameSize FloatingFrameSize(HWND hwnd) {
    using IsWindowArrangedFn = BOOL (WINAPI*)(HWND);
    static const auto isWindowArranged = reinterpret_cast<IsWindowArrangedFn>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"), "IsWindowArranged"));
    FrameSize size;
    RECT client{};
    if (!IsIconic(hwnd) && !IsZoomed(hwnd) &&
        !(isWindowArranged && isWindowArranged(hwnd)) &&
        !IsThreadInMoveSizeLoop(GetCurrentThreadId()) &&
        GetWindowRect(hwnd, &size.window) && GetClientRect(hwnd, &client) &&
        !IsRectEmpty(&size.window) && !IsRectEmpty(&client)) {
        size.clientHeight = client.bottom;
        size.dpi = WindowDpi(hwnd);
    }
    return size;
}

static void SetFrameHeight(HWND hwnd, const RECT& window, LONG heightChange) {
    const LONG height = window.bottom - window.top + heightChange;
    if (heightChange && height > 0) {
        SetWindowPos(hwnd, nullptr, 0, 0, window.right - window.left, height, kFrameChangeFlags);
    } else {
        RefreshFrame(hwnd);
    }
}

static void RefreshManagedFrame(HWND hwnd, ULONGLONG id, const FrameSize& before) {
    RefreshFrame(hwnd);
    if (!before.dpi || FramelessWindowId(hwnd) != id || g_uninitializing) {
        return;
    }
    const FrameSize after = FloatingFrameSize(hwnd);
    if (after.dpi != before.dpi || !EqualRect(&before.window, &after.window) ||
        before.clientHeight == after.clientHeight) {
        return;
    }

    // Measure the app's actual client layout. A classic menu can wrap and
    // custom frames need not use the system caption metrics.
    SetFrameHeight(hwnd, after.window, before.clientHeight - after.clientHeight);
    const FrameSize resized = FloatingFrameSize(hwnd);
    if (resized.dpi != after.dpi || resized.window.top != after.window.top ||
        resized.window.left != after.window.left || resized.window.right != after.window.right) {
        return;
    }
    std::lock_guard lock(g_windowsMutex);
    const auto it = g_windows.find(hwnd);
    if (it != g_windows.end() && it->second.id == id) {
        auto& state = it->second;
        state.heightCompensation = MulDiv(state.heightCompensation, resized.dpi,
                                          state.compensationDpi) +
                                   resized.window.bottom - after.window.bottom;
        state.compensationDpi = resized.dpi;
    }
}

// A classic menu bar stays where the system lays it out, below where the
// caption was, which is now the client area. The system draws it whenever it
// sees fit - the frame painted on a resize or a focus change, Alt showing its
// underlines - over whatever the window has there. So it is drawn only while
// the keyboard is in it (Alt let go of, F10, Alt and a letter), and the window
// paints over it again once it is done. Of the frame, nothing else is lost:
// DWM draws what is left of it.

// Undocumented: what a themed window is sent to draw its menu bar - before
// the frame is painted, with the device context it is painted into; the bar
// itself; each item on it. Answering TRUE to the latter two says it was drawn.
constexpr UINT WM_UAHDRAWMENU = 0x0091;
constexpr UINT WM_UAHDRAWMENUITEM = 0x0092;
constexpr UINT WM_UAHINITMENU = 0x0093;
struct UAHMENU {
    HMENU menu;
    HDC dc;
    DWORD flags;
};

static bool IsMenuBarShown(HWND hwnd) {
    std::lock_guard<std::mutex> lock(g_windowsMutex);
    auto it = g_windows.find(hwnd);
    return it != g_windows.end() && it->second.menuBarShown;
}

// Where the bar is drawn, in screen pixels; with a little room around it for
// the lines drawn along its edges, for keeping drawing off it.
static bool MenuBarRect(HWND hwnd, RECT* rect, bool withEdges) {
    MENUBARINFO info{sizeof(info)};
    if (!GetMenuBarInfo(hwnd, OBJID_MENU, 0, &info) ||
        IsRectEmpty(&info.rcBar)) {
        return false;
    }
    *rect = info.rcBar;
    if (withEdges) {
        InflateRect(rect, 0,
                    MulDiv(3, GetDpiForWindow(hwnd), USER_DEFAULT_SCREEN_DPI));
    }
    return true;
}

// The bar is cut out of the device context the frame is about to be painted
// into. That is how the background of a bar the app draws itself is kept out
// as well: the system fills that in, unasked.
void KeepFramePaintingOffMenuBar(HWND hwnd, HDC dc) {
    RECT strip, window;
    if (!dc || WindowFromDC(dc) != hwnd || !MenuBarRect(hwnd, &strip, true) ||
        !GetWindowRect(hwnd, &window)) {
        return;  // one that is only measured with, say
    }
    OffsetRect(&strip, -window.left, -window.top);
    ExcludeClipRect(dc, strip.left, strip.top, strip.right, strip.bottom);
}

void ShowHiddenMenuBar(HWND hwnd, bool show) {
    {
        std::lock_guard<std::mutex> lock(g_windowsMutex);
        auto it = g_windows.find(hwnd);
        if (it == g_windows.end() || it->second.menuBarShown == show) {
            return;
        }
        it->second.menuBarShown = show;
    }
    RECT bar;
    if (!MenuBarRect(hwnd, &bar, !show)) {
        return;
    }
    if (show) {
        // Painting the frame would not reach it: what is painted of the frame
        // is what is outside the client area. So the frame is printed into
        // the window instead, onto just the bar.
        RECT window;
        GetWindowRect(hwnd, &window);
        OffsetRect(&bar, -window.left, -window.top);
        if (HDC dc = GetWindowDC(hwnd)) {
            IntersectClipRect(dc, bar.left, bar.top, bar.right, bar.bottom);
            DefWindowProcW(hwnd, WM_PRINT, reinterpret_cast<WPARAM>(dc),
                           PRF_NONCLIENT);
            ReleaseDC(hwnd, dc);
        }
        return;
    }
    MapWindowPoints(nullptr, hwnd, reinterpret_cast<POINT*>(&bar), 2);
    RedrawWindow(hwnd, &bar, nullptr,
                 RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

static bool SystemCommandFitsWindow(HWND hwnd, UINT command) {
    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    const bool maximized = (style & WS_MAXIMIZE) != 0;
    const bool minimized = (style & WS_MINIMIZE) != 0;
    switch (command) {
        case SC_RESTORE: return maximized || minimized;
        case SC_MOVE: return !maximized;
        case SC_SIZE: return !maximized && !minimized && (style & WS_THICKFRAME);
        case SC_MINIMIZE: return !minimized && (style & WS_MINIMIZEBOX);
        case SC_MAXIMIZE: return !maximized && (style & WS_MAXIMIZEBOX);
    }
    return true;
}

struct TopEdgeSystemMenu {
    HWND hwnd;
    HMENU original;
    HMENU display;
    bool skipNativeMenuInit = false;
    bool skipNativePopupInit = false;
};

static thread_local TopEdgeSystemMenu* g_topEdgeMenu;

// The frameless subclass pins the mod for the lifetime of this callback.
static LRESULT CALLBACK TopEdgeMenuSubclassProc(HWND hwnd, UINT message,
                                               WPARAM wp, LPARAM lp,
                                               UINT_PTR id, DWORD_PTR) {
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, TopEdgeMenuSubclassProc, id);
    } else if (auto* popup = g_topEdgeMenu; popup && popup->hwnd == hwnd &&
               wp == reinterpret_cast<WPARAM>(popup->original)) {
        // The app already initialized this menu. Leave all other native
        // notifications in place, including initialization of its submenus.
        if ((message == WM_INITMENU && std::exchange(popup->skipNativeMenuInit, false)) ||
            (message == WM_INITMENUPOPUP && std::exchange(popup->skipNativePopupInit, false))) {
            return 0;
        }
    }
    return DefSubclassProc(hwnd, message, wp, lp);
}

static bool IsStandardSystemMenuItem(const MENUITEMINFOW& item) {
    if (item.fType == MFT_SEPARATOR) {
        return true;
    }
    if (item.fType != MFT_STRING || item.hSubMenu || item.dwItemData ||
        item.hbmpChecked || item.hbmpUnchecked) {
        return false;
    }
    // The standard system glyphs are reserved HBITMAP values. An app that
    // supplies its own bitmaps or drawing keeps its original menu.
    const auto bitmap = reinterpret_cast<INT_PTR>(item.hbmpItem);
    if (bitmap < 0 || bitmap > reinterpret_cast<INT_PTR>(HBMMENU_POPUP_MINIMIZE)) {
        return false;
    }
    switch (item.wID) {
        case SC_RESTORE: case SC_MOVE: case SC_SIZE:
        case SC_MINIMIZE: case SC_MAXIMIZE: case SC_CLOSE:
            return true;
    }
    return false;
}

static bool CanCopySystemMenu(HMENU menu) {
    MENUINFO menuInfo{sizeof(menuInfo), MIM_BACKGROUND | MIM_MENUDATA | MIM_STYLE};
    const int count = GetMenuItemCount(menu);
    if (count < 1 || !GetMenuInfo(menu, &menuInfo) || menuInfo.hbrBack ||
        menuInfo.dwMenuData || (menuInfo.dwStyle & (MNS_NOTIFYBYPOS | MNS_MODELESS | MNS_DRAGDROP))) {
        return false;
    }
    for (int position = 0; position < count; ++position) {
        MENUITEMINFOW item{sizeof(item), MIIM_FTYPE | MIIM_ID | MIIM_SUBMENU |
            MIIM_BITMAP | MIIM_DATA | MIIM_CHECKMARKS};
        if (!GetMenuItemInfoW(menu, position, TRUE, &item) || !IsStandardSystemMenuItem(item)) {
            return false;
        }
    }
    return true;
}

static HMENU CopySystemMenuForTopEdge(HWND hwnd, HMENU original) {
    HMENU copy = CreatePopupMenu();
    if (!copy) {
        return nullptr;
    }
    MENUINFO menuInfo{sizeof(menuInfo), MIM_HELPID | MIM_MAXHEIGHT | MIM_STYLE};
    if (!GetMenuInfo(original, &menuInfo) || !SetMenuInfo(copy, &menuInfo)) {
        DestroyMenu(copy);
        return nullptr;
    }
    const int count = GetMenuItemCount(original);
    for (int position = 0; position < count; ++position) {
        MENUITEMINFOW item{sizeof(item), MIIM_FTYPE | MIIM_STATE | MIIM_ID |
            MIIM_STRING | MIIM_BITMAP};
        if (!GetMenuItemInfoW(original, position, TRUE, &item)) {
            DestroyMenu(copy);
            return nullptr;
        }
        std::wstring text(item.cch + 1, L'\0');
        item.dwTypeData = text.data();
        item.cch = static_cast<UINT>(text.size());
        if (!GetMenuItemInfoW(original, position, TRUE, &item)) {
            DestroyMenu(copy);
            return nullptr;
        }
        if (!SystemCommandFitsWindow(hwnd, item.wID)) {
            item.fState |= MFS_GRAYED;
        }
        if (!InsertMenuItemW(copy, position, TRUE, &item)) {
            DestroyMenu(copy);
            return nullptr;
        }
    }
    return copy;
}

static void ShowTopEdgeSystemMenu(HWND hwnd, LPARAM click, ULONGLONG id) {
    const HMENU original = GetSystemMenu(hwnd, FALSE);
    if (!original || g_topEdgeMenu || FramelessWindowId(hwnd) != id || g_uninitializing) {
        return;
    }

    TopEdgeSystemMenu popup{hwnd, original, original};
    g_topEdgeMenu = &popup;
    HMENU copy = nullptr;
    const auto stillOwnsMenu = [&] {
        return !g_uninitializing && FramelessWindowId(hwnd) == id &&
               GetSystemMenu(hwnd, FALSE) == original;
    };
    const bool manualInit = CanCopySystemMenu(original) &&
        TryInstallWindowSubclass(hwnd, TopEdgeMenuSubclassProc, kSubclassId, 0);
    if (manualInit) {
        // Let the application update its original menu before the snapshot.
        // Styling the detached popup leaves every native command untouched.
        SendMessageW(hwnd, WM_INITMENU, reinterpret_cast<WPARAM>(original), 0);
        if (stillOwnsMenu()) {
            SendMessageW(hwnd, WM_INITMENUPOPUP, reinterpret_cast<WPARAM>(original),
                         MAKELPARAM(0, TRUE));
        }
        if (stillOwnsMenu() && CanCopySystemMenu(original)) {
            copy = CopySystemMenuForTopEdge(hwnd, original);
        }
    }

    bool notifyByPosition = false;
    UINT command = 0;
    if (stillOwnsMenu()) {
        if (copy) {
            popup.display = copy;
        } else if (manualInit) {
            popup.skipNativeMenuInit = true;
            popup.skipNativePopupInit = true;
        }

        // Complex menus depend on their original handles, notifications and
        // owner-drawn data. Show those in place and validate the returned command.
        MENUINFO menuInfo{sizeof(menuInfo), MIM_STYLE};
        notifyByPosition = !copy && GetMenuInfo(original, &menuInfo) &&
                           (menuInfo.dwStyle & MNS_NOTIFYBYPOS);
        const UINT alignment = GetSystemMetrics(SM_MENUDROPALIGNMENT)
                                   ? TPM_RIGHTALIGN : TPM_LEFTALIGN;
        command = TrackPopupMenuEx(
            popup.display, (notifyByPosition ? 0 : TPM_RETURNCMD) |
                (copy ? TPM_NONOTIFY : 0) | TPM_RIGHTBUTTON | alignment,
            GET_X_LPARAM(click), GET_Y_LPARAM(click), hwnd, nullptr);
    }
    if (manualInit) {
        RemoveWindowSubclass(hwnd, TopEdgeMenuSubclassProc, kSubclassId);
    }
    if (copy) {
        DestroyMenu(copy);
        if (stillOwnsMenu()) {
            SendMessageW(hwnd, WM_UNINITMENUPOPUP, reinterpret_cast<WPARAM>(original),
                         MAKELPARAM(0, MF_SYSMENU));
        }
    }
    g_topEdgeMenu = nullptr;
    // The application can remove its temporary items as the popup closes.
    // Win32 reserves IDs from 0xF000 for system commands.
    const bool applicationCommand = command < 0xF000;
    if (command && !notifyByPosition && stillOwnsMenu() &&
        (applicationCommand || (SystemCommandFitsWindow(hwnd, command) &&
                                IsSystemCommandEnabled(hwnd, command)))) {
        PostMessageW(hwnd, WM_SYSCOMMAND, command, click);
    }
}

static LRESULT CALLBACK FramelessSubclassProc(HWND hwnd,
                                       UINT uMsg,
                                       WPARAM wParam,
                                       LPARAM lParam,
                                       UINT_PTR uIdSubclass,
                                       DWORD_PTR) {
    ModRef ref;  // the image must not go away under this procedure

    if (uMsg == g_msgEdgeInput) {
        // An embedded surface on another GUI thread cannot yield with
        // HTTRANSPARENT. Handle its input here, after the child returns to
        // its message loop, and let Windows enter the usual move/size loop.
        const auto hit = FramelessEdgeHit(hwnd, lParam);
        if (wParam == 0) {
            return hit;
        }
        switch (wParam) {
            case WM_NCLBUTTONDOWN:
                if (hit != HTNOWHERE && (GetAsyncKeyState(PhysicalButtonVk(false)) & 0x8000)) {
                    // The child took the real press from its queue. The
                    // owner's queue needs the button down for a mouse loop.
                    ForceLeftButtonDown();
                    if (GetKeyState(VK_LBUTTON) < 0) {
                        SendMessageW(hwnd, WM_NCLBUTTONDOWN, hit, lParam);
                    }
                    ReleaseForcedLeftButton();
                }
                break;
            case WM_NCLBUTTONDBLCLK:
                if (hit != HTNOWHERE) {
                    SendMessageW(hwnd, WM_NCLBUTTONDBLCLK, hit, lParam);
                }
                break;
            case WM_NCRBUTTONDOWN:
            case WM_NCRBUTTONUP:
                if (hit == HTCAPTION) {
                    SendMessageW(hwnd, static_cast<UINT>(wParam), hit, lParam);
                }
                break;
        }
        return 0;
    }

    if (uMsg == g_msgFrameless && lParam != 0) {
        if (wParam == kActionShow && g_topEdgeMenu && g_topEdgeMenu->hwnd == hwnd &&
            MatchesModTeardownToken(lParam)) {
            EndMenu();
        }
        if (wParam == kActionShow && IsModTeardownRequest(lParam)) {
            RestoreFrame(hwnd);
            return 0;
        }
        return DefSubclassProc(hwnd, uMsg, wParam, lParam);
    }
    if (g_uninitializing && uMsg != WM_NCDESTROY) {
        return DefSubclassProc(hwnd, uMsg, wParam, lParam);
    }

    auto currentFrame = [hwnd] {
        std::lock_guard lock(g_windowsMutex);
        const auto it = g_windows.find(hwnd);
        return it != g_windows.end() ? it->second : FramelessState{};
    };
    const auto frame = currentFrame();
    const bool keepMenu = frame.keepMenu;

    switch (uMsg) {
        case WM_NCCALCSIZE:
            if (keepMenu) {
                break;  // WS_CAPTION was removed instead; default layout
            }
            return OnNcCalcSize(hwnd, wParam, lParam);

        case WM_UAHINITMENU:
            if (!keepMenu && !IsMenuBarShown(hwnd) && lParam) {
                KeepFramePaintingOffMenuBar(
                    hwnd, reinterpret_cast<UAHMENU*>(lParam)->dc);
            }
            break;

        case WM_NCPAINT:
        case WM_NCACTIVATE:
            // Past the app: what an app paints of its frame itself is what it
            // adds to its bar (a dark one's edges, for one), and nothing else
            // of the frame is left to paint. DefWindowProc still has to: DWM
            // only draws the frame of a window it sees painted the usual way.
            if (!keepMenu && GetMenu(hwnd) && !IsMenuBarShown(hwnd)) {
                return DefWindowProcW(hwnd, uMsg, wParam, lParam);
            }
            break;

        case WM_SIZE:
            if (wParam == SIZE_MINIMIZED) {
                DismissCaptionPanel(hwnd);
            }
            break;

        case WM_UAHDRAWMENU:
        case WM_UAHDRAWMENUITEM:
            if (!keepMenu && !IsMenuBarShown(hwnd)) {
                return TRUE;
            }
            break;

        case WM_DRAWITEM:
            // Items of an owner-drawn bar, which the app draws itself.
            if (!keepMenu && !IsMenuBarShown(hwnd) && lParam) {
                auto* item = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
                if (item->CtlType == ODT_MENU &&
                    reinterpret_cast<HMENU>(item->hwndItem) == GetMenu(hwnd)) {
                    return TRUE;
                }
            }
            break;

        case WM_MENUSELECT:
            // One of the bar's own items, not the window menu Alt+Space opens
            // (which leaves the keyboard on the bar's window menu icon on its
            // way out) or a context menu.
            if (!keepMenu && lParam &&
                reinterpret_cast<HMENU>(lParam) == GetMenu(hwnd) &&
                HIWORD(wParam) != 0xFFFF && !(HIWORD(wParam) & MF_SYSMENU)) {
                ShowHiddenMenuBar(hwnd, true);
            }
            break;

        case WM_EXITMENULOOP:
            if (!keepMenu) {
                ShowHiddenMenuBar(hwnd, false);
            }
            break;

        case WM_NCHITTEST: {
            const LRESULT hit = DefSubclassProc(hwnd, uMsg, wParam, lParam);
            if (IsProbingAppCaption()) {
                return hit;
            }
            const LRESULT adjusted = ClassifyFramelessHit(hwnd, frame.id, hit, lParam, keepMenu);
            const auto source = adjusted != HTCAPTION ? CaptionSource::None :
                (hit == HTCAPTION ? CaptionSource::Window : CaptionSource::Mod);
            g_lastCaptionHit = {hwnd, lParam, source};
            g_lastCaptionHitId = frame.id;
            g_lastCaptionHitTime = GetTickCount();
            if (g_captionQuery && g_captionQuery->hwnd == hwnd && g_captionQuery->point == lParam) {
                g_captionQuery->source = source;
            }
            return adjusted;
        }

        case WM_WINDOWPOSCHANGED:
        case WM_STYLECHANGED:
        case WM_DPICHANGED:
        case WM_PARENTNOTIFY:
            InvalidateCaptionHit(hwnd);
            break;

        case WM_NCLBUTTONDBLCLK:
            if (wParam == HTCAPTION && !g_settings.topEdgeDragDoubleClick &&
                IsModTopEdgeDragPoint(hwnd, lParam)) {
                return 0;
            }
            break;

        case WM_NCRBUTTONDOWN:
        case WM_NCRBUTTONUP: {
            if (wParam != HTCAPTION || !g_settings.topEdgeDrag) {
                break;
            }
            const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
            if ((style & WS_SYSMENU) && IsModTopEdgeDragPoint(hwnd, lParam)) {
                // DefWindowProc checks the original caption bounds.
                if (uMsg == WM_NCRBUTTONUP && g_settings.topEdgeDragSystemMenu) {
                    ShowTopEdgeSystemMenu(hwnd, lParam, frame.id);
                }
                return 0;
            }
            break;
        }

        case WM_SETCURSOR: {
            if (g_settings.topEdgeDrag && g_settings.topEdgeDragCursor &&
                reinterpret_cast<HWND>(wParam) == hwnd &&
                LOWORD(lParam) == HTCAPTION && HIWORD(lParam) != 0) {
                POINT pt{};
                if (GetCursorPos(&pt) &&
                    IsModTopEdgeDragPoint(hwnd, MAKELPARAM(pt.x, pt.y))) {
                    SetCursor(LoadCursorW(nullptr, IDC_SIZEALL));
                    return TRUE;
                }
            }
            break;
        }

        case WM_NCMOUSEMOVE:
            if (wParam == HTCAPTION && g_settings.topEdgeDrag &&
                g_settings.topEdgeDragCursor && IsModTopEdgeDragPoint(hwnd, lParam)) {
                // Some custom title bars choose a cursor again on mouse move.
                const auto result = DefSubclassProc(hwnd, uMsg, wParam, lParam);
                const auto move = LoadCursorW(nullptr, IDC_SIZEALL);
                if (move && FramelessWindowId(hwnd) == frame.id && !g_uninitializing &&
                    GetCursor() != move) {
                    SetCursor(move);
                }
                return result;
            }
            break;

        case WM_NCDESTROY: {
            RemoveWindowSubclass(hwnd, FramelessSubclassProc, uIdSubclass);
            {
                std::lock_guard lock(g_windowsMutex);
                g_windows.erase(hwnd);
            }
            if (GetPropW(hwnd, kManagedFrameProperty) == ManagedFrameMarker()) {
                RemovePropW(hwnd, kManagedFrameProperty);
            }
            DismissCaptionPanel(hwnd);
            RemoveEdgeChildren(hwnd);
            break;
        }

        default:
            if (uMsg == g_msgFrameless) {
                // Sent (not posted) requests, e.g. the restore on unload.
                HandleFramelessRequest(hwnd, wParam);
                return 0;
            }
            break;
    }

    return DefSubclassProc(hwnd, uMsg, wParam, lParam);
}

static void SetManagedFrameStyle(HWND hwnd, ULONGLONG id, LONG_PTR style) {
    {
        std::lock_guard lock(g_windowsMutex);
        const auto it = g_windows.find(hwnd);
        if (it == g_windows.end() || it->second.id != id) {
            return;
        }
        it->second.changingMenuStyle = true;
    }
    // WM_STYLECHANGING can run application code before the style is stored.
    // Complete a reentrant restore afterwards so this write cannot undo it.
    SetWindowLongPtrW(hwnd, GWL_STYLE, style);
    bool restore;
    bool reconcile;
    {
        std::lock_guard lock(g_windowsMutex);
        const auto it = g_windows.find(hwnd);
        if (it == g_windows.end() || it->second.id != id) {
            return;
        }
        it->second.changingMenuStyle = false;
        restore = std::exchange(it->second.restoreAfterStyleChange, false);
        reconcile = std::exchange(it->second.reconcileAfterStyleChange, false);
    }
    if (restore) {
        RestoreFrame(hwnd);
    } else if (reconcile) {
        ReconcileFramelessLayout(hwnd);
    }
}

bool MakeFrameless(HWND hwnd, bool autoHidden) {
    if (!IsFrameWindow(hwnd) || !CanInstallWindowSubclass(hwnd) ||
        GetWindowThreadProcessId(hwnd, nullptr) != GetCurrentThreadId()) {
        ModLog(L"Window %p is not eligible", hwnd);
        return false;
    }

    // A classic menu bar lives in the non-client area right below the
    // caption, laid out by the system from the title bar metrics. It can't
    // be kept there once the caption is gone, so either hide it along with
    // the title bar or fall back to plain WS_CAPTION removal.
    DWORD removedStyle = 0;
    bool keepMenu = false;
    const FrameSize before = FloatingFrameSize(hwnd);
    if (GetMenu(hwnd)) {
        switch (g_settings.menuBarMode) {
            case MenuBarMode::Skip:
                ModLog(L"Window %p has a menu bar, skipping", hwnd);
                return false;
            case MenuBarMode::KeepMenu:
                // WS_CAPTION is WS_BORDER | WS_DLGFRAME; dropping only
                // WS_DLGFRAME removes the title bar but keeps the frame
                // metrics (and thus the client edges) unchanged.
                removedStyle =
                    (DWORD)GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_DLGFRAME;
                keepMenu = true;
                break;
            case MenuBarMode::Hide:
                break;
        }
    }

    ULONGLONG id;
    {
        std::lock_guard admission(g_registrationMutex);
        if (g_uninitializing) {
            return false;
        }
        std::lock_guard lock(g_windowsMutex);
        if (g_windows.contains(hwnd) || GetPropW(hwnd, kManagedFrameProperty) ||
            !SetPropW(hwnd, kManagedFrameProperty, ManagedFrameMarker())) {
            return false;
        }
        if (!TryInstallWindowSubclass(hwnd, FramelessSubclassProc, kSubclassId, 0)) {
            RemovePropW(hwnd, kManagedFrameProperty);
            return false;
        }
        FramelessState state;
        state.id = id = ++g_nextFramelessWindowId;
        state.autoHidden = autoHidden;
        state.keepMenu = keepMenu;
        state.removedStyle = removedStyle;
        g_windows[hwnd] = state;
    }

    EnumChildWindows(hwnd, TrackFramelessEdgeChildProc, 0);

    if (removedStyle) {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        SetManagedFrameStyle(hwnd, id, style & ~(LONG_PTR)removedStyle);
    }

    if (FramelessWindowId(hwnd) != id || g_uninitializing) {
        return false;
    }
    RefreshBorderColor(hwnd);
    ApplyCorners(hwnd);
    if (FramelessWindowId(hwnd) != id || g_uninitializing) {
        return false;
    }
    RefreshManagedFrame(hwnd, id, before);
    if (FramelessWindowId(hwnd) != id || g_uninitializing) {
        return false;
    }
    ModLog(L"Title bar hidden for %p", hwnd);
    return true;
}

void RestoreFrame(HWND hwnd) {
    FramelessState state;
    {
        std::lock_guard<std::mutex> lock(g_windowsMutex);
        auto it = g_windows.find(hwnd);
        if (it == g_windows.end()) {
            return;
        }
        if (it->second.changingMenuStyle) {
            it->second.restoreAfterStyleChange = true;
            return;
        }
        state = it->second;
        g_windows.erase(it);
    }

    // A fade still running would write a color over the default restored below.
    CancelBorderFade(hwnd);
    RemoveEdgeChildren(hwnd);
    RemoveWindowSubclass(hwnd, FramelessSubclassProc, kSubclassId);
    DismissCaptionPanel(hwnd);
    if (GetPropW(hwnd, kManagedFrameProperty) != ManagedFrameMarker()) {
        return;
    }
    if (state.removedStyle) {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style | state.removedStyle);
        if (GetPropW(hwnd, kManagedFrameProperty) != ManagedFrameMarker()) {
            return;
        }
    }
    DWM_WINDOW_CORNER_PREFERENCE currentCorners{};
    if (state.corners.applied != DWMWCP_DEFAULT &&
        ReadWindowCorners(hwnd, &currentCorners) && currentCorners == state.corners.applied) {
        WriteWindowCorners(hwnd, state.corners.original);
    }
    RefreshBorderColor(hwnd);
    if (GetPropW(hwnd, kManagedFrameProperty) != ManagedFrameMarker()) {
        return;
    }
    const FrameSize size = FloatingFrameSize(hwnd);
    if (size.dpi) {
        SetFrameHeight(hwnd, size.window,
                       -MulDiv(state.heightCompensation, size.dpi, state.compensationDpi));
    } else {
        RefreshFrame(hwnd);
    }
    if (GetPropW(hwnd, kManagedFrameProperty) == ManagedFrameMarker()) {
        RemovePropW(hwnd, kManagedFrameProperty);
    }
    if (!g_uninitializing) {
        ModLog(L"Title bar restored for %p", hwnd);
    }
}

void ReconcileFramelessLayout(HWND hwnd) {
    if (g_uninitializing || GetWindowThreadProcessId(hwnd, nullptr) != GetCurrentThreadId()) {
        return;
    }
    const bool hasMenu = GetMenu(hwnd) != nullptr;
    const MenuBarMode mode = g_settings.menuBarMode;
    if (hasMenu && mode == MenuBarMode::Skip) {
        RestoreFrame(hwnd);
        return;
    }
    const bool keepMenu = hasMenu && mode == MenuBarMode::KeepMenu;
    const auto style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    const FrameSize before = FloatingFrameSize(hwnd);
    DWORD restoreStyle;
    DWORD removeStyle;
    ULONGLONG id;
    {
        std::lock_guard lock(g_windowsMutex);
        const auto it = g_windows.find(hwnd);
        if (it == g_windows.end()) {
            return;
        }
        auto& state = it->second;
        if (state.changingMenuStyle) {
            state.reconcileAfterStyleChange = true;
            return;
        }
        id = state.id;
        restoreStyle = state.removedStyle;
        if (state.keepMenu != keepMenu) {
            state.keepMenu = keepMenu;
            state.removedStyle = keepMenu ? (DWORD)style & WS_DLGFRAME : 0;
            state.menuBarShown = false;
        }
        removeStyle = state.removedStyle;
    }
    InvalidateCaptionHit(hwnd);
    const LONG_PTR nextStyle = (style | static_cast<LONG_PTR>(restoreStyle)) &
                               ~static_cast<LONG_PTR>(removeStyle);
    if (nextStyle != style) {
        SetManagedFrameStyle(hwnd, id, nextStyle);
    }
    if (FramelessWindowId(hwnd) != id || g_uninitializing) {
        return;
    }
    RefreshManagedFrame(hwnd, id, before);
    if (FramelessWindowId(hwnd) == id && !g_uninitializing) {
        RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    }
}

void HandleFramelessRequest(HWND hwnd, WPARAM action) {
    if (action == kActionRefreshLayout) {
        ReconcileFramelessLayout(hwnd);
        return;
    }
    if (action == kActionRestoreAutoHidden) {
        bool autoHidden;
        {
            std::lock_guard lock(g_windowsMutex);
            const auto it = g_windows.find(hwnd);
            autoHidden = it != g_windows.end() && it->second.autoHidden;
        }
        if (autoHidden && !g_settings.hideByDefault && !g_uninitializing) {
            RestoreFrame(hwnd);
        }
        return;
    }

    bool autoHide = action == kActionAutoHide;
    if (autoHide) {
        // Re-check now that the window is done being created. A window that
        // never becomes visible is left alone: toolkits create throwaway
        // top-level windows during start-up (to probe for a pixel format, for
        // instance) and touching those can break the app's initialization.
        if (!IsWindowVisible(hwnd) || !CanAutomaticallyHide(hwnd)) {
            return;
        }
        action = kActionHide;
    }

    bool frameless = IsFrameless(hwnd);
    if (action == kActionToggle) {
        action = frameless ? kActionShow : kActionHide;
    }
    if (action == kActionHide && !frameless) {
        if (g_uninitializing) {
            return;  // the title bars are being put back, not taken away
        }
        MakeFrameless(hwnd, autoHide);
    } else if (action == kActionShow && frameless) {
        if (g_settings.hideByDefault && !g_uninitializing) {
            std::lock_guard lock(g_windowsMutex);
            g_manuallyShownWindows.insert(hwnd);
        }
        RestoreFrame(hwnd);
    }
}

// Asks the window (on its own thread, possibly in another process that also
// runs this mod) to hide/restore its title bar.
void RequestFrameless(HWND hwnd, WPARAM action) {
    if (!hwnd) {
        return;
    }
    if (!PostMessageW(hwnd, g_msgFrameless, action, 0)) {
        ModLog(L"PostMessage to %p failed (%u)", hwnd, GetLastError());
    }
}

BOOL CALLBACK AutoHideEnumProc(HWND hwnd, LPARAM lParam) {
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == (DWORD)lParam && IsWindowVisible(hwnd) && CanAutomaticallyHide(hwnd)) {
        RequestFrameless(hwnd, kActionAutoHide);
    }
    return TRUE;
}

void AutoHideExistingWindows() {
    EnumWindows(AutoHideEnumProc, (LPARAM)GetCurrentProcessId());
}

// Reconcile windows that may have stopped matching the automatic policy.
void RestoreAutoHiddenWindows() {
    for (HWND hwnd : SnapshotFramelessWindows(/*autoHiddenOnly=*/true)) {
        RequestFrameless(hwnd, kActionRestoreAutoHidden);
    }
}
