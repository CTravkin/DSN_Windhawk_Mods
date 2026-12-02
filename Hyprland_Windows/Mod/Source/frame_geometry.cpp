// Non-client layout of a window whose title bar is hidden: where the
// client area starts and which edges still resize.
#include "common.h"

static thread_local bool g_probingAppCaptionButtons;

bool IsProbingAppCaptionButtons() {
    return g_probingAppCaptionButtons;
}

static bool IsAppCaptionButtonHit(LRESULT hit) {
    return hit == HTMINBUTTON || hit == HTMAXBUTTON || hit == HTCLOSE || hit == HTHELP;
}

RECT CaptionFrameOf(HWND hwnd) {
    RECT frame = VisibleFrameOf(hwnd);
    if (IsZoomed(hwnd)) {
        MONITORINFO monitor{sizeof(monitor)};
        if (GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor)) {
            IntersectRect(&frame, &frame, &monitor.rcWork);
        }
    }
    return frame;
}

static bool IsCaptionButtonAt(HWND owner, POINT screen, ULONGLONG id) {
    const DWORD thread = GetCurrentThreadId();
    for (HWND window = owner; window &&
         GetWindowThreadProcessId(window, nullptr) == thread;) {
        POINT hitPoint = screen;
        if (!AreDpiAwarenessContextsEqual(GetWindowDpiAwarenessContext(owner),
                                          GetWindowDpiAwarenessContext(window)) &&
            (!LogicalToPhysicalPointForPerMonitorDPI(owner, &hitPoint) ||
             !PhysicalToLogicalPointForPerMonitorDPI(window, &hitPoint))) {
            break;
        }
        const LRESULT hit = SendMessageW(window, WM_NCHITTEST, 0,
                                         MAKELPARAM(hitPoint.x, hitPoint.y));
        if (FramelessWindowId(owner) != id) {
            return false;
        }
        if (IsAppCaptionButtonHit(hit)) {
            return true;
        }
        // The hit test may have destroyed or reparented the child.
        if (window != owner && GetAncestor(window, GA_ROOT) != owner) {
            break;
        }
        POINT client = screen;
        MapWindowPoints(nullptr, window, &client, 1);
        const HWND child = ChildWindowFromPointEx(window, client,
                                                 CWP_SKIPDISABLED | CWP_SKIPINVISIBLE);
        if (child == window) {
            break;
        }
        window = child;
    }
    return false;
}

bool ProbeAppCaptionButtons(HWND owner) {
    const ULONGLONG id = FramelessWindowId(owner);
    if (!id || g_probingAppCaptionButtons ||
        GetWindowThreadProcessId(owner, nullptr) != GetCurrentThreadId()) {
        return false;
    }
    const RECT frame = CaptionFrameOf(owner);
    if (IsRectEmpty(&frame)) {
        return false;
    }
    const UINT dpi = WindowDpi(owner);
    const LONG width = std::min<LONG>(GetSystemMetricsForDpi(SM_CXSIZE, dpi),
                                      (frame.right - frame.left) / 3);
    const LONG height = std::min<LONG>(GetSystemMetricsForDpi(SM_CYSIZE, dpi),
                                       frame.bottom - frame.top);
    if (width <= 0 || height <= 0) {
        return false;
    }
    // Probe native-sized caption slots independently of the actual overlay.
    // The revealed edge can be above the app's own button targets.
    g_probingAppCaptionButtons = true;
    const LONG middle = frame.top + height / 2;
    const LONG bottom = frame.top + height - 1;
    bool found = false;
    for (int i = 0; i < 3 && !found && FramelessWindowId(owner) == id; ++i) {
        const LONG x = frame.right - 1 - width / 2 - i * width;
        found = IsCaptionButtonAt(owner, {x, bottom}, id) ||
                (bottom != middle && FramelessWindowId(owner) == id &&
                 IsCaptionButtonAt(owner, {x, middle}, id));
    }
    g_probingAppCaptionButtons = false;
    return found;
}

// A maximized window is positioned so that its resize frame lies outside the
// monitor. Without a caption the client area would start in that invisible
// strip, so push it down to where the monitor's work area begins.
int MaximizedTopInset(HWND hwnd, const RECT& proposed) {
    if (!(GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_MAXIMIZE)) {
        return 0;
    }

    int handle = ResizeHandleHeight(hwnd);
    HMONITOR monitor = MonitorFromRect(&proposed, MONITOR_DEFAULTTONEAREST);
    MONITORINFO info{sizeof(info)};
    if (!monitor || !GetMonitorInfoW(monitor, &info)) {
        return handle;
    }
    return (int)std::clamp<LONG>(info.rcWork.top - proposed.top, 0, handle);
}

bool IsNativeCaptionHidden(HWND hwnd) {
    // Keep-menu mode removes WS_CAPTION. Otherwise the native title bar is
    // removed by extending the client area to the top of the visible frame.
    if ((GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_CAPTION) != WS_CAPTION) {
        return true;
    }
    RECT frame{};
    POINT clientTop{};
    return GetWindowRect(hwnd, &frame) && ClientToScreen(hwnd, &clientTop) &&
           clientTop.y <= frame.top + MaximizedTopInset(hwnd, frame);
}

LRESULT OnNcCalcSize(HWND hwnd, WPARAM wParam, LPARAM lParam) {
    RECT* rc = wParam ? &reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam)->rgrc[0]
                      : reinterpret_cast<RECT*>(lParam);
    const RECT proposed = *rc;
    const ULONGLONG id = FramelessWindowId(hwnd);

    // Let the app / DefWindowProc lay out the frame as usual, then take the
    // whole top part (frame + caption) away. Left, right and bottom frames
    // stay, so DWM keeps drawing the border, the shadow and rounded corners.
    LRESULT result = DefSubclassProc(hwnd, WM_NCCALCSIZE, wParam, lParam);
    if (!id || FramelessWindowId(hwnd) != id || g_uninitializing) {
        return result;
    }

    LONG top = proposed.top + MaximizedTopInset(hwnd, proposed);
    if (top < rc->top && top < rc->bottom) {
        rc->top = top;
    }

    return result;
}

// Keep the native side edges and use the remaining width for the caption.
// If both options are on, the caption starts just below the resized strip.
LRESULT AdjustHitTest(HWND hwnd, LRESULT hit, LPARAM lParam, bool keepMenu) {
    const bool drag = g_settings.topEdgeDrag;
    const bool resize = g_settings.topEdgeResize;
    if (!drag && (!resize || keepMenu)) {
        return hit;
    }
    const bool nativeTop =
        hit == HTTOP || hit == HTTOPLEFT || hit == HTTOPRIGHT;
    if (hit != HTCLIENT && hit != HTLEFT && hit != HTRIGHT &&
        !(drag && (nativeTop || hit == HTBORDER))) {
        return hit;
    }

    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    const bool maximized = (style & WS_MAXIMIZE) != 0;
    const bool canResize = !maximized && (style & WS_THICKFRAME);
    if (!drag && !canResize) {
        return hit;
    }

    const POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
    RECT rc{};
    if (!GetWindowRect(hwnd, &rc) || !PtInRect(&rc, pt)) {
        return hit;
    }

    const int offset = pt.y - rc.top - (maximized ? MaximizedTopInset(hwnd, rc) : 0);
    if (offset < 0) {
        return hit;
    }

    const int handle = ResizeHandleHeight(hwnd);
    const int resizeHeight = resize && canResize ? (drag ? (handle + 1) / 2 : handle) : 0;
    if (offset < resizeHeight) {
        if (hit == HTLEFT || hit == HTTOPLEFT || pt.x < rc.left + 2 * handle) {
            return HTTOPLEFT;
        }
        if (hit == HTRIGHT || hit == HTTOPRIGHT || pt.x >= rc.right - 2 * handle) {
            return HTTOPRIGHT;
        }
        return HTTOP;
    }
    if (!drag || hit == HTLEFT || hit == HTRIGHT) {
        return hit;
    }

    const int baseHandle = ResizeHandleHeightForDpi(USER_DEFAULT_SCREEN_DPI);
    const int dragHeight = std::max(
        1, MulDiv(g_settings.topEdgeDragHeight, handle, baseHandle));
    if (canResize && nativeTop) {
        if (pt.x < rc.left + handle) {
            return HTLEFT;
        }
        if (pt.x >= rc.right - handle) {
            return HTRIGHT;
        }
        if (offset >= resizeHeight + dragHeight) {
            return HTBORDER;
        }
    }
    return offset < resizeHeight + dragHeight ? HTCAPTION : hit;
}
