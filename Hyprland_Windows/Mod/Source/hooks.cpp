// Every message an app retrieves passes through here, as does every window it
// creates.
//
// Messages are intercepted with a WH_GETMESSAGE hook rather than by hooking
// GetMessage. Hooking GetMessage looks simpler, but GetMessage *blocks*: an
// idle thread parks inside the hook function, leaving a frame that belongs to
// this mod on its stack for as long as the app has nothing to do. Windhawk
// then cannot unload the mod without those threads eventually returning into
// freed memory, which crashed every process with a message loop (shell
// included) on every disable. A hook procedure only runs for the moment the
// message is handed over, so nothing of ours stays on the stack.
#include "common.h"

struct NativeCaptionMove {
    HWND hwnd = nullptr;
    POINT grab{};
};

static thread_local NativeCaptionMove g_captionMove;

static void TrackCaptionMove(HWND hwnd, WPARAM command, LPARAM position) {
    const WPARAM kind = command & 0xFFF0;
    if (kind != SC_MOVE && kind != SC_SIZE) {
        return;
    }

    // Native captions and apps with custom chrome both use this mouse
    // variant of SC_MOVE. It can be sent directly or passed through the queue.
    g_captionMove = {};
    if (command != (SC_MOVE | HTCAPTION) ||
        (!g_settings.titleBarDragEffects && !g_settings.topEdgeDragEffects) ||
        !hwnd || GetAncestor(hwnd, GA_ROOT) != hwnd || !IsWindowVisible(hwnd) ||
        IsExcludedClass(hwnd)) {
        return;
    }
    POINT grab{GET_X_LPARAM(position), GET_Y_LPARAM(position)};
    if (!position && !GetCursorPos(&grab)) {
        return;
    }
    const auto source = IsFrameless(hwnd)
        ? GetFramelessCaptionSource(hwnd, MAKELPARAM(grab.x, grab.y)) : CaptionSource::Window;
    const bool enabled = (source == CaptionSource::Mod && g_settings.topEdgeDragEffects) ||
                         (source == CaptionSource::Window && g_settings.titleBarDragEffects);
    if (enabled) {
        g_captionMove = {hwnd, grab};
    }
}

// Called for every message an application removes from its queue. Returns
// with the message replaced by WM_NULL if it was consumed by the mod.
void ProcessRetrievedMessage(MSG* msg) {
    TrackModifierDoubleClickInput(msg);
    if (IsCaptionPanelWindow(msg->hwnd)) {
        if (msg->message == WM_LBUTTONDOWN || msg->message == WM_LBUTTONDBLCLK) {
            ResetModifierDoubleClick();
        }
        return;
    }
    switch (msg->message) {
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_LBUTTONDBLCLK:
        case WM_NCLBUTTONDOWN:
        case WM_NCLBUTTONUP:
        case WM_NCLBUTTONDBLCLK:
            CancelCaptionPanelPressFromOtherWindow();
            break;
    }
    ReleaseForcedLeftButton();
    RestoreHiddenAlt();
    RestoreUncoveredAfterReplay();

    bool consumed = false;

    switch (msg->message) {
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            TrackAltInMove(msg);
            consumed = HandleHotkey(msg);
            break;

        case WM_KEYUP:
        case WM_SYSKEYUP:
            TrackAltInMove(msg);
            consumed = HandleHotkey(msg);
            break;

        case WM_HOTKEY:
            consumed = HandleDesktopHotkey(msg);
            break;

        case WM_SYSCOMMAND:
            TrackCaptionMove(msg->hwnd, msg->wParam, msg->lParam);
            break;

        case WM_TIMER:
            consumed = HandleScaleTimer(msg);
            break;

        case WM_MOUSEMOVE:
        case WM_NCMOUSEMOVE:
            if (g_settings.captionPanelEnabled && msg->hwnd) {
                OnCaptionPanelMouseMove(msg->hwnd, msg->pt);
            }
            break;

        // The shortcut gets first refusal on every button: it can be bound
        // to any of them, and one bound to left or right takes that button
        // away from the drag, which is the user's business to decide.
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
        case WM_NCLBUTTONDOWN:
        case WM_NCLBUTTONDBLCLK:
            consumed = HandleShortcutButton(msg);
            if (consumed) {
                ResetModifierDoubleClick();
            } else {
                consumed = HandleModifierButtonDown(msg, false);
            }
            break;

        case WM_RBUTTONDOWN:
        case WM_RBUTTONDBLCLK:
        case WM_NCRBUTTONDOWN:
        case WM_NCRBUTTONDBLCLK:
            consumed =
                HandleShortcutButton(msg) || HandleModifierButtonDown(msg, true);
            break;

        case WM_MBUTTONDOWN:
        case WM_MBUTTONDBLCLK:
        case WM_NCMBUTTONDOWN:
        case WM_NCMBUTTONDBLCLK:
        case WM_XBUTTONDOWN:
        case WM_XBUTTONDBLCLK:
        case WM_NCXBUTTONDOWN:
        case WM_NCXBUTTONDBLCLK:
            consumed = HandleShortcutButton(msg);
            break;

        case WM_LBUTTONUP:
        case WM_NCLBUTTONUP:
            g_captionMove = {};
            if (ReplayHeldPress(msg, false)) {
                break;
            }
            consumed = HandleShortcutButtonUp(msg) || HandleLeftButtonUp();
            break;

        case WM_RBUTTONUP:
        case WM_NCRBUTTONUP:
            if (ReplayHeldPress(msg, true)) {
                break;
            }
            consumed = HandleShortcutButtonUp(msg) || HandleButtonUp(true);
            break;

        case WM_MBUTTONUP:
        case WM_NCMBUTTONUP:
        case WM_XBUTTONUP:
        case WM_NCXBUTTONUP:
            consumed = HandleShortcutButtonUp(msg);
            break;

        default:
            if (!msg->hwnd) {
                break;
            }
            if (msg->message == g_msgDrag) {
                consumed = !HandleDragRequest(msg);
            } else if (msg->message == g_msgFrameless) {
                if (msg->wParam == kActionCaptionHover) {
                    POINT point{};
                    if (g_settings.captionPanelEnabled && GetCursorPos(&point)) {
                        OnCaptionPanelMouseMove(msg->hwnd, point);
                    }
                } else {
                    HandleFramelessRequest(msg->hwnd, msg->wParam);
                }
                consumed = true;
            }
            break;
    }

    if (consumed) {
        msg->message = WM_NULL;
        msg->wParam = 0;
        msg->lParam = 0;
    }
}

////////////////////////////////////////////////////////////////////////////////
// The message hook, one per message-pumping thread of this process

// Two hooks per pumping thread. The first is for the messages an application
// retrieves; the second is for the ones sent to its windows, which never go
// near a queue - a window says that it has gained or lost focus by being sent
// WM_NCACTIVATE, and that is the only word the mod gets about a window it has
// not otherwise touched - and a touchpad's two fingers are about to go to
// the app by DM_POINTERHITTEST, sent too (mouse.cpp). Native caption drags
// attach the shared snap handler on entry and start fading at the first move.
struct ThreadHooks {
    HHOOK getMessage = nullptr;
    HHOOK callWndProc = nullptr;
};

std::mutex g_messageHooksMutex;
std::unordered_map<DWORD, ThreadHooks> g_messageHooks;

// Set once per thread, so the common case - a thread that has its hook
// already - costs nothing. With "*" as the include pattern this runs for every
// window every application ever creates.
thread_local bool g_messageHookAttempted;

LRESULT CALLBACK GetMessageProc(int code, WPARAM wParam, LPARAM lParam) {
    ModRef ref;  // the image must not go away under this procedure

    // wParam carries the flags the caller passed to PeekMessage, which often
    // include the PM_QS_* filter bits, so it is a bitwise test. PM_NOREMOVE
    // means the app is only looking at the message; it stays in the queue and
    // we must not consume it.
    if (code == HC_ACTION && (wParam & PM_REMOVE) && lParam) {
        auto* msg = reinterpret_cast<MSG*>(lParam);
        if (!g_uninitializing) {
            ProcessRetrievedMessage(msg);
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

bool CallWndProcHookWanted() {
    return BorderColorsWanted() || g_settings.wheelScale || g_settings.titleBarDragEffects ||
           (g_settings.topEdgeDrag && g_settings.topEdgeDragEffects) ||
           g_settings.hideByDefault || HasManuallyShownWindows();
}

LRESULT CALLBACK CallWndProc(int code, WPARAM wParam, LPARAM lParam) {
    ModRef ref;  // the image must not go away under this procedure

    if (code == HC_ACTION && lParam && !g_uninitializing) {
        auto* sent = reinterpret_cast<CWPSTRUCT*>(lParam);
        switch (sent->message) {
            case WM_WINDOWPOSCHANGED:
                if (sent->lParam &&
                    (reinterpret_cast<const WINDOWPOS*>(sent->lParam)->flags & SWP_SHOWWINDOW) &&
                    CanAutomaticallyHide(sent->hwnd)) {
                    RequestFrameless(sent->hwnd, kActionAutoHide);
                }
                break;
            case WM_SYSCOMMAND:
                TrackCaptionMove(sent->hwnd, sent->wParam, sent->lParam);
                break;
            case WM_ENTERSIZEMOVE:
                if (g_captionMove.hwnd == sent->hwnd) {
                    BeginDragSnap(sent->hwnd, kDragMove, g_captionMove.grab, DragSource::Caption);
                }
                break;
            case WM_MOVING:
                if (g_captionMove.hwnd == sent->hwnd) {
                    g_captionMove = {};
                    BeginDragFade(sent->hwnd, kDragMove);
                }
                break;
            case WM_NCACTIVATE:
                OnWindowActivation(sent->hwnd, sent->wParam != FALSE);
                break;
            case WM_DWMCOLORIZATIONCOLORCHANGED:
                // The accent color moved, so a border set to "accent" follows
                // it. At once, not faded: this is not a focus change.
                if (IsBorderColorTarget(sent->hwnd)) {
                    ApplyBorderColor(sent->hwnd,
                                     GetForegroundWindow() == sent->hwnd);
                }
                break;
            case WM_NCDESTROY:
                ForgetManuallyShownWindow(sent->hwnd);
                ForgetBorderColor(sent->hwnd);
                [[fallthrough]];
            case WM_LBUTTONUP:
            case WM_NCLBUTTONUP:
            case WM_EXITSIZEMOVE:
                if (sent->hwnd == g_captionMove.hwnd) {
                    g_captionMove = {};
                }
                break;
            case DM_POINTERHITTEST:
                // Two fingers on a touchpad, about to go to the app.
                KeepTouchpadFromApp(sent->hwnd, sent->wParam);
                break;
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

// Callers hold g_messageHooksMutex, which is also what keeps an installation
// from slipping past the removal at uninit.
void InstallMessageHookLocked(DWORD threadId) {
    if (g_uninitializing) {
        return;
    }
    // A thread hook on a thread of this process wants no module handle.
    ThreadHooks& hooks = g_messageHooks[threadId];
    if (!hooks.getMessage) {
        hooks.getMessage =
            SetWindowsHookExW(WH_GETMESSAGE, GetMessageProc, nullptr, threadId);
        if (!hooks.getMessage) {
            ModLog(L"WH_GETMESSAGE hook failed for thread %u (%u)", threadId,
                   GetLastError());
        }
    }
    if (!hooks.callWndProc && CallWndProcHookWanted()) {
        hooks.callWndProc =
            SetWindowsHookExW(WH_CALLWNDPROC, CallWndProc, nullptr, threadId);
        if (!hooks.callWndProc) {
            ModLog(L"WH_CALLWNDPROC hook failed for thread %u (%u)", threadId,
                   GetLastError());
        }
    }
}

void InstallMessageHookForThread() {
    if (g_messageHookAttempted) {
        return;
    }
    g_messageHookAttempted = true;

    std::lock_guard<std::mutex> lock(g_messageHooksMutex);
    // Windows reuses the IDs of threads that have ended, and File Explorer
    // ends the thread of every folder window that closes. An entry for this
    // ID can be one such thread's, whose hooks went with it - and taking it
    // for this thread's left the window with no hook at all. So whatever is
    // there is taken off and the hooks are put in afresh: taking off a dead
    // thread's hook does nothing, and one this thread was given when the mod
    // was loaded comes straight back.
    DWORD threadId = GetCurrentThreadId();
    auto it = g_messageHooks.find(threadId);
    if (it != g_messageHooks.end()) {
        if (it->second.getMessage) {
            UnhookWindowsHookEx(it->second.getMessage);
        }
        if (it->second.callWndProc) {
            UnhookWindowsHookEx(it->second.callWndProc);
        }
        g_messageHooks.erase(it);
    }
    InstallMessageHookLocked(threadId);
}

// Covers the threads that already had windows when the mod was loaded; threads
// that come later are caught when they create their first window.
BOOL CALLBACK InstallHookEnumProc(HWND hwnd, LPARAM lParam) {
    DWORD pid = 0;
    DWORD threadId = GetWindowThreadProcessId(hwnd, &pid);
    if (pid != (DWORD)lParam || !threadId) {
        return TRUE;
    }

    std::lock_guard<std::mutex> lock(g_messageHooksMutex);
    InstallMessageHookLocked(threadId);
    return TRUE;
}

void InstallMessageHooks() {
    EnumWindows(InstallHookEnumProc, (LPARAM)GetCurrentProcessId());
}

void RemoveMessageHooks() {
    std::lock_guard<std::mutex> lock(g_messageHooksMutex);
    for (const auto& [threadId, hooks] : g_messageHooks) {
        if (hooks.getMessage) {
            UnhookWindowsHookEx(hooks.getMessage);
        }
        if (hooks.callWndProc) {
            UnhookWindowsHookEx(hooks.callWndProc);
        }
    }
    g_messageHooks.clear();
}

// Settings changes can add or remove the need to intercept sent messages.
void RefreshCallWndProcHooks() {
    if (CallWndProcHookWanted()) {
        InstallMessageHooks();
        return;
    }
    std::lock_guard<std::mutex> lock(g_messageHooksMutex);
    for (auto& [threadId, hooks] : g_messageHooks) {
        if (hooks.callWndProc) {
            UnhookWindowsHookEx(hooks.callWndProc);
            hooks.callWndProc = nullptr;
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
// Window creation hooks ("hide by default")

void OnWindowCreated(HWND hwnd, DWORD dwStyle) {
    if (!hwnd) {
        return;
    }
    // A thread that creates a window is a thread that will pump messages, so
    // this is where threads born after the mod loaded get their hook.
    InstallMessageHookForThread();
    if (dwStyle & WS_CHILD) {
        TrackFramelessEdgeChild(hwnd);
        return;
    }
    StartKeyboardServerForWindow();

    if (CanAutomaticallyHide(hwnd) && IsWindowVisible(hwnd)) {
        // Post instead of hiding right here. We are still inside the app's
        // CreateWindowEx call: the window exists but the code that owns it has
        // not run yet, and changing the frame at that point delivers a resize
        // into a half-initialized window. Some apps don't survive that - they
        // fail to start at all. Posting means the work happens once the window
        // is pumping messages, which is exactly when the hotkey path (which
        // has always worked) does it. The cost is that the title bar can be
        // visible for a frame or two first. Initially hidden windows are
        // handled when they are shown.
        RequestFrameless(hwnd, kActionAutoHide);
    }
}

CreateWindowExW_t CreateWindowExW_Original;
HWND WINAPI CreateWindowExW_Hook(DWORD dwExStyle,
                                 LPCWSTR lpClassName,
                                 LPCWSTR lpWindowName,
                                 DWORD dwStyle,
                                 int X,
                                 int Y,
                                 int nWidth,
                                 int nHeight,
                                 HWND hWndParent,
                                 HMENU hMenu,
                                 HINSTANCE hInstance,
                                 LPVOID lpParam) {
    ModRef ref;
    HWND hwnd = CreateWindowExW_Original(dwExStyle, lpClassName, lpWindowName,
                                         dwStyle, X, Y, nWidth, nHeight,
                                         hWndParent, hMenu, hInstance, lpParam);
    if (!g_uninitializing) {
        OnWindowCreated(hwnd, dwStyle);
    }
    return hwnd;
}

CreateWindowExA_t CreateWindowExA_Original;
HWND WINAPI CreateWindowExA_Hook(DWORD dwExStyle,
                                 LPCSTR lpClassName,
                                 LPCSTR lpWindowName,
                                 DWORD dwStyle,
                                 int X,
                                 int Y,
                                 int nWidth,
                                 int nHeight,
                                 HWND hWndParent,
                                 HMENU hMenu,
                                 HINSTANCE hInstance,
                                 LPVOID lpParam) {
    ModRef ref;
    HWND hwnd = CreateWindowExA_Original(dwExStyle, lpClassName, lpWindowName,
                                         dwStyle, X, Y, nWidth, nHeight,
                                         hWndParent, hMenu, hInstance, lpParam);
    if (!g_uninitializing) {
        OnWindowCreated(hwnd, dwStyle);
    }
    return hwnd;
}
