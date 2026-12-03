// Non-client layout of a window whose title bar is hidden: where the
// client area starts and which edges still resize.
#include "common.h"

static thread_local bool g_probingAppCaption;

bool IsProbingAppCaption() {
    return g_probingAppCaption;
}

static bool IsAppCaptionButtonHit(LRESULT hit) {
    return hit == HTMINBUTTON || hit == HTMAXBUTTON || hit == HTCLOSE || hit == HTHELP;
}

bool IsDefaultCaptionHit(HWND hwnd, LRESULT hit, LPARAM point) {
    if (hit != HTCAPTION && hit != HTSYSMENU && !IsAppCaptionButtonHit(hit)) {
        return false;
    }
    // DefWindowProc can still report pieces of the old caption above the
    // client. They do not signify controls drawn by the application.
    POINT clientTop{};
    return ClientToScreen(hwnd, &clientTop) && GET_Y_LPARAM(point) < clientTop.y &&
           IsNativeCaptionHidden(hwnd) && DefWindowProcW(hwnd, WM_NCHITTEST, 0, point) == hit;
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

static bool IsAppCaptionPartAt(HWND owner, POINT screen, ULONGLONG id, AppCaptionPart part) {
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
        const LPARAM point = MAKELPARAM(hitPoint.x, hitPoint.y);
        const LRESULT hit = SendMessageW(window, WM_NCHITTEST, 0, point);
        if (FramelessWindowId(owner) != id) {
            return false;
        }
        if ((part == AppCaptionPart::Buttons ? IsAppCaptionButtonHit(hit) : hit == HTCAPTION) &&
            (window != owner || !IsDefaultCaptionHit(owner, hit, point))) {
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

bool ProbeAppCaption(HWND owner, AppCaptionPart part) {
    const ULONGLONG id = FramelessWindowId(owner);
    if (!id || g_probingAppCaption ||
        GetWindowThreadProcessId(owner, nullptr) != GetCurrentThreadId()) {
        return false;
    }
    const RECT frame = CaptionFrameOf(owner);
    if (IsRectEmpty(&frame)) {
        return false;
    }
    const UINT dpi = WindowDpi(owner);
    const bool buttons = part == AppCaptionPart::Buttons;
    const LONG width = frame.right - frame.left;
    const LONG step = buttons ? std::min<LONG>(GetSystemMetricsForDpi(SM_CXSIZE, dpi), width / 3)
                              : width / 4;
    const LONG height = std::min<LONG>(GetSystemMetricsForDpi(SM_CYSIZE, dpi),
                                       frame.bottom - frame.top);
    if (step <= 0 || height <= 0) {
        return false;
    }
    // Sample the system title-bar height independently of the reveal strip.
    // Take the app's original hit tests before the mod can add its drag area.
    g_probingAppCaption = true;
    const LONG rows[] = {frame.top + height - 1, frame.top + height / 2,
                         frame.top + height / 4};
    bool found = false;
    for (int i = 0; i < 3 && !found && FramelessWindowId(owner) == id; ++i) {
        const LONG x = buttons ? frame.right - 1 - step / 2 - i * step
                               : frame.left + (i + 1) * step;
        const int rowCount = buttons ? 2 : 3;
        for (int row = 0; row < rowCount && FramelessWindowId(owner) == id; ++row) {
            if ((row == 0 || rows[row] != rows[row - 1]) &&
                IsAppCaptionPartAt(owner, {x, rows[row]}, id, part)) {
                found = true;
                break;
            }
        }
    }
    g_probingAppCaption = false;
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

struct TopEdgeBands {
    int resize;
    int drag;
};

static TopEdgeBands GetTopEdgeBands(HWND hwnd, bool canResize) {
    const int handle = ResizeHandleHeight(hwnd);
    const bool drag = g_settings.topEdgeDrag;
    return {
        g_settings.topEdgeResize && canResize ? (drag ? (handle + 1) / 2 : handle) : 0,
        drag ? std::max(1, MulDiv(g_settings.topEdgeDragHeight, handle,
                                 ResizeHandleHeightForDpi(USER_DEFAULT_SCREEN_DPI))) : 0,
    };
}

static LONG ManagedClientTop(HWND hwnd, const RECT& window) {
    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    const bool canResize = (style & (WS_MAXIMIZE | WS_THICKFRAME)) == WS_THICKFRAME;
    const auto bands = GetTopEdgeBands(hwnd, canResize);
    // Keep an actual non-client input strip. A child in another process
    // cannot forward its hit test to the frame with HTTRANSPARENT.
    // Cap the reserved area at the frame thickness. Larger drag zones can
    // still extend into the client wherever the application permits it.
    const int minimum = g_settings.captionPanelEnabled ? 1 : 0;
    const int strip = std::min(ResizeHandleHeight(hwnd), std::max(minimum, bands.resize + bands.drag));
    return window.top + MaximizedTopInset(hwnd, window) + strip;
}

bool IsNativeCaptionHidden(HWND hwnd) {
    // Keep-menu mode removes WS_CAPTION. Otherwise the native title bar is
    // removed by extending the client area up to the remaining input strip.
    if ((GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_CAPTION) != WS_CAPTION) {
        return true;
    }
    RECT frame{};
    POINT clientTop{};
    return GetWindowRect(hwnd, &frame) && ClientToScreen(hwnd, &clientTop) &&
           clientTop.y <= ManagedClientTop(hwnd, frame);
}

LRESULT OnNcCalcSize(HWND hwnd, WPARAM wParam, LPARAM lParam) {
    RECT* rc = wParam ? &reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam)->rgrc[0]
                      : reinterpret_cast<RECT*>(lParam);
    const RECT proposed = *rc;
    const ULONGLONG id = FramelessWindowId(hwnd);

    // Let the app / DefWindowProc lay out the frame as usual, then take the
    // caption away, leaving only the requested input strip. Other edges
    // stay, so DWM keeps drawing the border, the shadow and rounded corners.
    LRESULT result = DefSubclassProc(hwnd, WM_NCCALCSIZE, wParam, lParam);
    if (!id || FramelessWindowId(hwnd) != id || g_uninitializing) {
        return result;
    }

    const LONG top = ManagedClientTop(hwnd, proposed);
    if (top < rc->top && top < rc->bottom) {
        rc->top = top;
        if (wParam && (result & WVR_VALIDRECTS)) {
            return WVR_REDRAW;
        }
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
    const auto bands = GetTopEdgeBands(hwnd, canResize);
    const int resizeHeight = bands.resize;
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

    const int dragHeight = bands.drag;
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
