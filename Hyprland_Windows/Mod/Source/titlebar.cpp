// Hiding and restoring a window's title bar, and the per-window
// bookkeeping that goes with it. Runs on the window's own thread.
#include "common.h"

UINT g_msgFrameless;  // RegisterWindowMessage, set in Wh_ModInit

struct FramelessState {
    bool dwmTouched = false;
    // The current automatic policy can restore this window if it stops matching.
    bool autoHidden = false;
    // Style bits removed from the window (KeepMenu mode), restored later.
    DWORD removedStyle = 0;
    // Hide mode: the menu bar is drawn for now, while the keyboard is in it.
    bool menuBarShown = false;
};
std::mutex g_windowsMutex;
std::unordered_map<HWND, FramelessState> g_windows;
static std::unordered_map<HWND, HWND> g_edgeChildren;
static std::unordered_set<HWND> g_manuallyShownWindows;

struct CaptionQuery {
    HWND hwnd;
    LPARAM point;
    CaptionSource source = CaptionSource::None;
};

static thread_local CaptionQuery* g_captionQuery;

CaptionSource GetFramelessCaptionSource(HWND hwnd, LPARAM point) {
    if (g_uninitializing || g_captionQuery ||
        GetWindowThreadProcessId(hwnd, nullptr) != GetCurrentThreadId()) {
        return CaptionSource::None;
    }
    // An app-owned caption returns the same HTCAPTION as a strip added by
    // the mod. Observe the origin of the result for this exact hit test.
    CaptionQuery query{hwnd, point};
    g_captionQuery = &query;
    const LRESULT hit = SendMessageW(hwnd, WM_NCHITTEST, 0, point);
    g_captionQuery = nullptr;
    return hit == HTCAPTION ? query.source : CaptionSource::None;
}

static bool IsModTopEdgeDragPoint(HWND hwnd, LPARAM point) {
    return g_settings.topEdgeDrag && AdjustHitTest(hwnd, HTCLIENT, point, false) == HTCAPTION &&
           GetFramelessCaptionSource(hwnd, point) == CaptionSource::Mod;
}

static bool CanModifyHiddenTitleBarEdge(HWND hwnd) {
    return IsNativeCaptionHidden(hwnd) && !HasAppCaptionButtons(hwnd);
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

static LRESULT CALLBACK EdgeChildSubclass(HWND child, UINT message, WPARAM wp,
                                          LPARAM lp, UINT_PTR id, DWORD_PTR refData) {
    ModRef ref;
    HWND root = reinterpret_cast<HWND>(refData);
    if (message == WM_NCHITTEST && !g_uninitializing &&
        (g_settings.topEdgeDrag || g_settings.topEdgeResize) &&
        GetAncestor(child, GA_ROOT) == root) {
        const auto hit = AdjustHitTest(root, HTCLIENT, lp, false);
        if ((hit == HTTOP || hit == HTTOPLEFT || hit == HTTOPRIGHT || hit == HTCAPTION) &&
            CanModifyHiddenTitleBarEdge(root)) {
            // Let Windows continue the hit test in the parent on this thread.
            return HTTRANSPARENT;
        }
    } else if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(child, EdgeChildSubclass, id);
        std::lock_guard lock(g_windowsMutex);
        g_edgeChildren.erase(child);
    }
    return DefSubclassProc(child, message, wp, lp);
}

void TrackFramelessEdgeChild(HWND child) {
    if (g_uninitializing) {
        return;
    }
    HWND root = GetAncestor(child, GA_ROOT);
    if (!root || root == child) {
        return;
    }
    {
        std::lock_guard lock(g_windowsMutex);
        const auto it = g_edgeChildren.find(child);
        if (!g_windows.contains(root) || (it != g_edgeChildren.end() && it->second == root)) {
            return;
        }
    }
    const DWORD thread = GetCurrentThreadId();
    if (GetWindowThreadProcessId(root, nullptr) != thread ||
        GetWindowThreadProcessId(child, nullptr) != thread) {
        return;
    }
    if (!SetWindowSubclass(child, EdgeChildSubclass, kSubclassId,
                           reinterpret_cast<DWORD_PTR>(root))) {
        return;
    }
    {
        std::lock_guard lock(g_windowsMutex);
        if (g_windows.contains(root)) {
            g_edgeChildren[child] = root;
            return;
        }
    }
    RemoveWindowSubclass(child, EdgeChildSubclass, kSubclassId);
    std::lock_guard lock(g_windowsMutex);
    g_edgeChildren.erase(child);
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

void MarkDwmTouched(HWND hwnd) {
    std::lock_guard<std::mutex> lock(g_windowsMutex);
    auto it = g_windows.find(hwnd);
    if (it != g_windows.end()) {
        it->second.dwmTouched = true;
    }
}

bool IsDwmTouched(HWND hwnd) {
    std::lock_guard<std::mutex> lock(g_windowsMutex);
    auto it = g_windows.find(hwnd);
    return it != g_windows.end() && it->second.dwmTouched;
}


std::vector<HWND> SnapshotFramelessWindows() {
    std::lock_guard<std::mutex> lock(g_windowsMutex);
    std::vector<HWND> result;
    result.reserve(g_windows.size());
    for (const auto& [hwnd, state] : g_windows) {
        result.push_back(hwnd);
    }
    return result;
}

std::vector<HWND> SnapshotAutoHiddenWindows() {
    std::lock_guard<std::mutex> lock(g_windowsMutex);
    std::vector<HWND> result;
    for (const auto& [hwnd, state] : g_windows) {
        if (state.autoHidden) {
            result.push_back(hwnd);
        }
    }
    return result;
}
void RefreshFrame(HWND hwnd) {
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER |
                     SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

void HandleFramelessRequest(HWND hwnd, WPARAM action);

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

bool IsMenuBarShown(HWND hwnd) {
    std::lock_guard<std::mutex> lock(g_windowsMutex);
    auto it = g_windows.find(hwnd);
    return it != g_windows.end() && it->second.menuBarShown;
}

// Where the bar is drawn, in screen pixels; with a little room around it for
// the lines drawn along its edges, for keeping drawing off it.
bool MenuBarRect(HWND hwnd, RECT* rect, bool withEdges) {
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

static void ShowTopEdgeSystemMenu(HWND hwnd, LPARAM click, LONG_PTR style) {
    HMENU menu = GetSystemMenu(hwnd, FALSE);
    if (!menu) {
        return;
    }

    // Popup tracking doesn't update the system commands for the window state.
    // Set the standard availability before the app receives WM_INITMENU.
    auto setEnabled = [menu](UINT command, bool enabled) {
        EnableMenuItem(menu, command, MF_BYCOMMAND |
                                          (enabled ? MF_ENABLED : MF_GRAYED));
    };
    const bool maximized = (style & WS_MAXIMIZE) != 0;
    setEnabled(SC_RESTORE, maximized);
    setEnabled(SC_MOVE, !maximized);
    setEnabled(SC_SIZE, !maximized && (style & WS_THICKFRAME));
    setEnabled(SC_MINIMIZE, (style & WS_MINIMIZEBOX) != 0);
    setEnabled(SC_MAXIMIZE, !maximized && (style & WS_MAXIMIZEBOX));

    const UINT alignment = GetSystemMetrics(SM_MENUDROPALIGNMENT)
                               ? TPM_RIGHTALIGN : TPM_LEFTALIGN;
    const UINT command = TrackPopupMenuEx(
        menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | alignment,
        GET_X_LPARAM(click), GET_Y_LPARAM(click), hwnd, nullptr);
    if (command) {
        PostMessageW(hwnd, WM_SYSCOMMAND, command, click);
    }
}

LRESULT CALLBACK FramelessSubclassProc(HWND hwnd,
                                       UINT uMsg,
                                       WPARAM wParam,
                                       LPARAM lParam,
                                       UINT_PTR uIdSubclass,
                                       DWORD_PTR dwRefData) {
    ModRef ref;  // the image must not go away under this procedure

    bool keepMenu = (dwRefData & kRefKeepMenu) != 0;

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
            if (!keepMenu && !IsMenuBarShown(hwnd)) {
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
            LRESULT adjusted = AdjustHitTest(hwnd, hit, lParam, keepMenu);
            if (adjusted != hit && !CanModifyHiddenTitleBarEdge(hwnd)) {
                adjusted = hit;
            }
            if (adjusted == HTCAPTION && adjusted != hit &&
                !keepMenu && GetMenu(hwnd) && IsMenuBarShown(hwnd)) {
                RECT bar{};
                POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
                if (MenuBarRect(hwnd, &bar, false) && PtInRect(&bar, pt)) {
                    adjusted = hit;
                }
            }
            if (g_captionQuery && g_captionQuery->hwnd == hwnd && g_captionQuery->point == lParam) {
                g_captionQuery->source = adjusted != HTCAPTION ? CaptionSource::None :
                    (hit == HTCAPTION ? CaptionSource::Window : CaptionSource::Mod);
            }
            return adjusted;
        }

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
                    ShowTopEdgeSystemMenu(hwnd, lParam, style);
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
                if (move && GetCursor() != move) {
                    SetCursor(move);
                }
                return result;
            }
            break;

        case WM_NCDESTROY: {
            DismissCaptionPanel(hwnd);
            RemoveWindowSubclass(hwnd, FramelessSubclassProc, uIdSubclass);
            {
                std::lock_guard lock(g_windowsMutex);
                g_windows.erase(hwnd);
            }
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

bool MakeFrameless(HWND hwnd, bool autoHidden) {
    if (!IsFrameWindow(hwnd)) {
        Wh_Log(L"Window %p is not eligible", hwnd);
        return false;
    }

    // A classic menu bar lives in the non-client area right below the
    // caption, laid out by the system from the title bar metrics. It can't
    // be kept there once the caption is gone, so either hide it along with
    // the title bar or fall back to plain WS_CAPTION removal.
    DWORD removedStyle = 0;
    if (GetMenu(hwnd)) {
        switch (g_settings.menuBarMode) {
            case MenuBarMode::Skip:
                Wh_Log(L"Window %p has a menu bar, skipping", hwnd);
                return false;
            case MenuBarMode::KeepMenu:
                // WS_CAPTION is WS_BORDER | WS_DLGFRAME; dropping only
                // WS_DLGFRAME removes the title bar but keeps the frame
                // metrics (and thus the client edges) unchanged.
                removedStyle =
                    (DWORD)GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_DLGFRAME;
                break;
            case MenuBarMode::Hide:
                break;
        }
    }

    if (!SetWindowSubclass(hwnd, FramelessSubclassProc, kSubclassId,
                           removedStyle ? kRefKeepMenu : 0)) {
        Wh_Log(L"SetWindowSubclass failed for %p", hwnd);
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(g_windowsMutex);
        FramelessState state;
        state.autoHidden = autoHidden;
        state.removedStyle = removedStyle;
        g_windows[hwnd] = state;
    }

    EnumChildWindows(hwnd, TrackFramelessEdgeChildProc, 0);

    if (removedStyle) {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style & ~(LONG_PTR)removedStyle);
    }

    ApplyDwmAttributes(hwnd);
    RefreshFrame(hwnd);
    Wh_Log(L"Title bar hidden for %p", hwnd);
    return true;
}

void RestoreFrame(HWND hwnd) {
    DismissCaptionPanel(hwnd);
    // Before the bookkeeping goes away: a fade still running would write a
    // color over the default this is about to put back.
    CancelBorderFade(hwnd);

    FramelessState state;
    {
        std::lock_guard<std::mutex> lock(g_windowsMutex);
        auto it = g_windows.find(hwnd);
        if (it == g_windows.end()) {
            return;
        }
        state = it->second;
        g_windows.erase(it);
    }

    RemoveEdgeChildren(hwnd);
    RemoveWindowSubclass(hwnd, FramelessSubclassProc, kSubclassId);
    if (state.removedStyle) {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style | state.removedStyle);
    }
    if (state.dwmTouched) {
        RestoreDwmAttributes(hwnd);
    }
    RefreshBorderColor(hwnd);
    RefreshFrame(hwnd);
    Wh_Log(L"Title bar restored for %p", hwnd);
}

void HandleFramelessRequest(HWND hwnd, WPARAM action) {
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
        Wh_Log(L"PostMessage to %p failed (%u)", hwnd, GetLastError());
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
    for (HWND hwnd : SnapshotAutoHiddenWindows()) {
        RequestFrameless(hwnd, kActionRestoreAutoHidden);
    }
}
