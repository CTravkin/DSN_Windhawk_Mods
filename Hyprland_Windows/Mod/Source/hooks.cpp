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

struct PendingModifierDrag {
    HWND hwnd = nullptr;
    POINT grab{};
    WPARAM kind = kDragMove;
    UINT_PTR marker = 0;
};

static thread_local NativeCaptionMove g_captionMove;
static thread_local PendingModifierDrag g_pendingModifierDrag;
static thread_local UINT_PTR g_nextDragMarker;

bool TrackModifierDrag(HWND root, WPARAM kind, POINT pt) {
    // The system can retrieve mouse input before it sends WM_ENTERSIZEMOVE.
    // An ordinary posted message expires the intent when the app next pumps
    // those messages. A serial keeps an older marker from expiring a new drag.
    g_captionMove = {};
    const UINT_PTR marker = ++g_nextDragMarker;
    if (!PostMessageW(root, g_msgDrag, kDragExpireIntent, marker)) {
        return false;
    }
    g_pendingModifierDrag = {root, pt, kind, marker};
    return true;
}

static void CancelPendingModifierDrag() {
    if (g_pendingModifierDrag.hwnd) {
        g_pendingModifierDrag = {};
        RestoreDragInput();
    }
}

static void TrackCaptionMove(HWND hwnd, WPARAM command, LPARAM position) {
    const WPARAM kind = command & 0xFFF0;
    if (kind != SC_MOVE && kind != SC_SIZE) {
        return;
    }

    // Native captions and apps with custom chrome both use this mouse
    // variant of SC_MOVE. It can be sent directly or passed through the queue.
    CancelPendingModifierDrag();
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

static void AdmitModifierDrag(HWND hwnd) {
    if (g_pendingModifierDrag.hwnd != hwnd) {
        return;
    }
    GUITHREADINFO info{sizeof(info)};
    if (!GetGUIThreadInfo(GetCurrentThreadId(), &info) ||
        !(info.flags & GUI_INMOVESIZE) || info.hwndMoveSize != hwnd) {
        return;
    }

    const auto drag = std::exchange(g_pendingModifierDrag, PendingModifierDrag{});
    BeginModifierDrag(hwnd, drag.kind, drag.grab);
}

// Called for every message an application removes from its queue. Returns
// with the message replaced by WM_NULL if it was consumed by the mod.
void ProcessRetrievedMessage(MSG* msg) {
    if (msg->message == g_msgDrag && msg->wParam == kDragExpireIntent) {
        if (msg->hwnd == g_pendingModifierDrag.hwnd &&
            static_cast<UINT_PTR>(msg->lParam) == g_pendingModifierDrag.marker) {
            CancelPendingModifierDrag();
        }
        msg->message = WM_NULL;
        msg->wParam = 0;
        msg->lParam = 0;
        return;
    }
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
    if (!g_pendingModifierDrag.hwnd) {
        ReleaseForcedLeftButton();
        RestoreHiddenAlt();
    }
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
            if (g_pendingModifierDrag.kind != kDragResize) {
                CancelPendingModifierDrag();
            }
            g_captionMove = {};
            if (ReplayHeldPress(msg, false)) {
                break;
            }
            consumed = HandleShortcutButtonUp(msg) || HandleLeftButtonUp();
            break;

        case WM_RBUTTONUP:
        case WM_NCRBUTTONUP:
            if (g_pendingModifierDrag.kind == kDragResize) {
                CancelPendingModifierDrag();
            }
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
                if (msg->wParam == kDragMove || msg->wParam == kDragResize ||
                    msg->wParam == kDragResizeLeft) {
                    CancelPendingModifierDrag();
                }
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
// the app by DM_POINTERHITTEST, sent too (mouse.cpp). The sent move/size
// notification admits modifier drags and lets their effects follow the loop.
struct ThreadHooks {
    std::shared_ptr<void> owner;
    HHOOK getMessage = nullptr;
    HHOOK callWndProc = nullptr;
    HWND teardownWindow = nullptr;
    bool teardownPosted = false;
    bool teardownSent = false;
    bool preparingTeardown = false;
    bool acknowledged = false;
};

std::mutex g_messageHooksMutex;
std::unordered_map<DWORD, ThreadHooks> g_messageHooks;
// A failed ModRef registration still owes a return proof. Only that same
// thread can resolve the miss by obtaining a stable handle on a later call.
static size_t g_pendingCallbackThreadRegistrations;
static thread_local bool g_callbackThreadRegistrationPending;

// Set once per thread, so the common case - a thread that has its hook
// already - costs nothing. With "*" as the include pattern this runs for every
// window every application ever creates.
thread_local bool g_messageHookAttempted;

static WPARAM CallbackTeardownMarker() {
    return reinterpret_cast<WPARAM>(&g_messageHooks);
}

static bool RestoreCallbackThreadInput() {
    if (!CanTeardownOnCurrentThread()) {
        return false;
    }
    CancelPendingScale();
    return RestoreDragInput();
}

static void PrepareCallbackThreadTeardown(bool sent) {
    const DWORD id = GetCurrentThreadId();
    {
        std::lock_guard lock(g_messageHooksMutex);
        const auto it = g_messageHooks.find(id);
        if (it == g_messageHooks.end()) {
            return;
        }
        auto& hooks = it->second;
        bool& requested = sent ? hooks.teardownSent : hooks.teardownPosted;
        if (!requested) {
            return;
        }
        requested = false;
        if (hooks.teardownWindow || hooks.preparingTeardown) {
            return;
        }
        hooks.preparingTeardown = true;
    }

    HWND window = nullptr;
    // The system owns this window procedure. A sent message can prove the
    // owner left our removed hooks even if the app has no windows.
    if (RestoreCallbackThreadInput()) {
        window = CreateWindowExW(0, L"STATIC", nullptr, 0, 0, 0, 0, 0,
                                 HWND_MESSAGE, nullptr, nullptr, nullptr);
    }
    std::lock_guard lock(g_messageHooksMutex);
    auto& hooks = g_messageHooks.at(id);
    hooks.preparingTeardown = false;
    hooks.teardownWindow = window;
}

LRESULT CALLBACK GetMessageProc(int code, WPARAM wParam, LPARAM lParam) {
    ModRef ref;  // the image must not go away under this procedure

    // wParam carries the flags the caller passed to PeekMessage, which often
    // include the PM_QS_* filter bits, so it is a bitwise test. PM_NOREMOVE
    // means the app is only looking at the message; it stays in the queue and
    // we must not consume it.
    if (code == HC_ACTION && (wParam & PM_REMOVE) && lParam) {
        auto* msg = reinterpret_cast<MSG*>(lParam);
        if (g_uninitializing) {
            if (!msg->hwnd && msg->message == WM_NULL &&
                msg->wParam == CallbackTeardownMarker()) {
                msg->wParam = 0;
                PrepareCallbackThreadTeardown(false);
            } else if (msg->message == WM_TIMER && HandleScaleTimer(msg)) {
                msg->message = WM_NULL;
            }
        } else {
            ProcessRetrievedMessage(msg);
        }
    }
    return CallNextHookEx(nullptr, code, wParam, lParam);
}

LRESULT CALLBACK CallWndProc(int code, WPARAM wParam, LPARAM lParam) {
    ModRef ref;  // the image must not go away under this procedure

    if (code == HC_ACTION && lParam) {
        auto* sent = reinterpret_cast<CWPSTRUCT*>(lParam);
        if (g_uninitializing) {
            if (sent->message == WM_NULL && sent->wParam == CallbackTeardownMarker()) {
                PrepareCallbackThreadTeardown(true);
            }
            return CallNextHookEx(nullptr, code, wParam, lParam);
        }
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
                AdmitModifierDrag(sent->hwnd);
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
                if (sent->hwnd == g_pendingModifierDrag.hwnd) {
                    CancelPendingModifierDrag();
                }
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

static HANDLE OpenCallbackThread(DWORD id) {
    constexpr DWORD access = SYNCHRONIZE | THREAD_QUERY_LIMITED_INFORMATION;
    if (id == GetCurrentThreadId()) {
        HANDLE process = GetCurrentProcess();
        HANDLE owner = nullptr;
        if (DuplicateHandle(process, GetCurrentThread(), process, &owner,
                            access, FALSE, 0)) {
            return owner;
        }
    }
    return OpenThread(access, FALSE, id);
}

static ThreadHooks* ConfirmCallbackThreadRegistration(DWORD id, ThreadHooks& hooks) {
    if (g_callbackThreadRegistrationPending && id == GetCurrentThreadId()) {
        g_callbackThreadRegistrationPending = false;
        --g_pendingCallbackThreadRegistrations;
    }
    return &hooks;
}

// Holding the thread object prevents an old registration from being mistaken
// for a fresh thread that happens to get the same ID.
static ThreadHooks* RegisterCallbackThreadLocked(DWORD id) {
    auto it = g_messageHooks.find(id);
    if (it != g_messageHooks.end()) {
        const DWORD wait = WaitForSingleObject(it->second.owner.get(), 0);
        if (wait != WAIT_OBJECT_0) {
            return wait == WAIT_TIMEOUT
                ? ConfirmCallbackThreadRegistration(id, it->second) : nullptr;
        }
    }
    std::erase_if(g_messageHooks, [](const auto& entry) {
        return WaitForSingleObject(entry.second.owner.get(), 0) == WAIT_OBJECT_0;
    });
    HANDLE owner = OpenCallbackThread(id);
    if (!owner || GetProcessIdOfThread(owner) != GetCurrentProcessId() ||
        WaitForSingleObject(owner, 0) != WAIT_TIMEOUT) {
        if (owner) {
            CloseHandle(owner);
        }
        return nullptr;
    }
    auto& hooks = g_messageHooks[id];
    hooks.owner = std::shared_ptr<void>(owner, CloseHandle);
    return ConfirmCallbackThreadRegistration(id, hooks);
}

bool RecordModCallbackThread() {
    std::lock_guard lock(g_messageHooksMutex);
    if (RegisterCallbackThreadLocked(GetCurrentThreadId())) {
        return true;
    }
    if (!g_callbackThreadRegistrationPending) {
        g_callbackThreadRegistrationPending = true;
        ++g_pendingCallbackThreadRegistrations;
    }
    return false;
}

// Callers hold g_messageHooksMutex. Publish the owner before allowing Windows
// to enter either callback, including its first call before ModRef starts.
void InstallMessageHookLocked(DWORD threadId) {
    if (g_uninitializing) {
        return;
    }
    auto* registered = RegisterCallbackThreadLocked(threadId);
    if (!registered) {
        return;
    }
    // A thread hook on a thread of this process wants no module handle.
    ThreadHooks& hooks = *registered;
    if (!hooks.getMessage) {
        hooks.getMessage =
            SetWindowsHookExW(WH_GETMESSAGE, GetMessageProc, nullptr, threadId);
        if (!hooks.getMessage) {
            ModLog(L"WH_GETMESSAGE hook failed for thread %u (%u)", threadId,
                   GetLastError());
        }
    }
    // Modifier move and resize need the sent entry notification even with
    // every optional effect off.
    if (!hooks.callWndProc) {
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

    std::lock_guard lock(g_messageHooksMutex);
    InstallMessageHookLocked(GetCurrentThreadId());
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

static bool RemoveMessageHook(HHOOK& hook) {
    if (hook && !UnhookWindowsHookEx(hook) &&
        GetLastError() != ERROR_INVALID_HOOK_HANDLE) {
        return false;
    }
    hook = nullptr;
    return true;
}

static bool RemoveThreadMessageHooks(ThreadHooks& hooks) {
    const bool removedSent = RemoveMessageHook(hooks.callWndProc);
    const bool removedPosted = RemoveMessageHook(hooks.getMessage);
    return removedSent && removedPosted;
}

void RemoveMessageHooks() {
    std::lock_guard lock(g_messageHooksMutex);
    for (auto& [id, hooks] : g_messageHooks) {
        RemoveThreadMessageHooks(hooks);
    }
    if (g_uninitializing) {
        g_messageHooks.clear();
    }
}

struct CallbackWindowSearch {
    DWORD owner;
    HWND window = nullptr;
};

static BOOL CALLBACK FindCallbackChildWindow(HWND hwnd, LPARAM param) {
    auto& search = *reinterpret_cast<CallbackWindowSearch*>(param);
    if (GetWindowThreadProcessId(hwnd, nullptr) != search.owner) {
        return TRUE;
    }
    search.window = hwnd;
    return FALSE;
}

static BOOL CALLBACK FindCallbackWindowTree(HWND hwnd, LPARAM param) {
    if (FindCallbackChildWindow(hwnd, param)) {
        EnumChildWindows(hwnd, FindCallbackChildWindow, param);
    }
    return !reinterpret_cast<CallbackWindowSearch*>(param)->window;
}

static HWND FindCallbackThreadWindow(DWORD id) {
    CallbackWindowSearch search{id};
    auto param = reinterpret_cast<LPARAM>(&search);
    EnumThreadWindows(id, FindCallbackChildWindow, param);
    if (!search.window) {
        for (HWND candidate = nullptr;
             (candidate = FindWindowExW(HWND_MESSAGE, candidate, nullptr, nullptr));) {
            if (!FindCallbackWindowTree(candidate, param)) {
                break;
            }
        }
    }
    if (!search.window) {
        EnumWindows(FindCallbackWindowTree, param);
    }
    return search.window;
}

bool AcknowledgeCallbackReturns(DWORD start, DWORD budget, bool readyToAcknowledge) {
    const DWORD coordinator = GetCurrentThreadId();
    const bool coordinatorRestoredInput = RestoreCallbackThreadInput();
    std::vector<std::pair<DWORD, std::shared_ptr<void>>> owners;
    {
        std::lock_guard lock(g_messageHooksMutex);
        for (const auto& [id, hooks] : g_messageHooks) {
            if (!hooks.acknowledged) {
                owners.emplace_back(id, hooks.owner);
            }
        }
    }

    bool complete = readyToAcknowledge && coordinatorRestoredInput;
    for (const auto& [id, owner] : owners) {
        if (WaitForSingleObject(owner.get(), 0) == WAIT_OBJECT_0) {
            continue;
        }

        HWND window = nullptr;
        HWND sentProbe = nullptr;
        {
            std::lock_guard lock(g_messageHooksMutex);
            const auto it = g_messageHooks.find(id);
            if (it == g_messageHooks.end() || it->second.owner != owner) {
                // This thread exited and a callback recorded its successor.
                continue;
            }
            auto& hooks = it->second;
            if (id == coordinator) {
                hooks.acknowledged = coordinatorRestoredInput &&
                                     RemoveThreadMessageHooks(hooks) &&
                                     readyToAcknowledge;
                complete &= hooks.acknowledged;
                continue;
            }

            if (!hooks.teardownWindow && !hooks.preparingTeardown) {
                // ModRef also covers callbacks without a regular message
                // hook. Give those owners the same queue rendezvous.
                if (!hooks.getMessage) {
                    hooks.getMessage = SetWindowsHookExW(WH_GETMESSAGE, GetMessageProc,
                                                         nullptr, id);
                }
                const bool alreadyPosted = hooks.teardownPosted;
                if (hooks.getMessage && !hooks.teardownPosted) {
                    hooks.teardownPosted = PostThreadMessageW(id, WM_NULL,
                                                              CallbackTeardownMarker(), 0);
                }
                if ((alreadyPosted || !hooks.teardownPosted) && !hooks.teardownSent &&
                    GetTickCount() - start < budget) {
                    // A filtered queue may skip thread messages, but a
                    // sent probe can reach the owner through any of its HWNDs.
                    sentProbe = FindCallbackThreadWindow(id);
                    if (sentProbe && !hooks.callWndProc) {
                        hooks.callWndProc = SetWindowsHookExW(WH_CALLWNDPROC, CallWndProc,
                                                              nullptr, id);
                    }
                    hooks.teardownSent = sentProbe && hooks.callWndProc;
                    if (!hooks.teardownSent) {
                        sentProbe = nullptr;
                    }
                }
            } else if (hooks.teardownWindow && RemoveThreadMessageHooks(hooks)) {
                window = hooks.teardownWindow;
            }
        }

        if (sentProbe && !SendNotifyMessageW(sentProbe, WM_NULL, CallbackTeardownMarker(), 0)) {
            std::lock_guard lock(g_messageHooksMutex);
            auto it = g_messageHooks.find(id);
            if (it != g_messageHooks.end() && it->second.owner == owner) {
                it->second.teardownSent = false;
            }
        }

        const DWORD elapsed = GetTickCount() - start;
        // No callback can still be in its epilogue when the owner handles a
        // sent message after unhooking and the last ModRef decrement.
        if (!readyToAcknowledge || !window || g_modRefCount != 0 || elapsed >= budget ||
            GetWindowThreadProcessId(window, nullptr) != id ||
            !SendMessageTimeoutW(window, WM_NULL, 0, 0,
                                 SMTO_ABORTIFHUNG | SMTO_BLOCK | SMTO_ERRORONEXIT,
                                 std::min<DWORD>(50, budget - elapsed), nullptr)) {
            complete = false;
            continue;
        }

        SendNotifyMessageW(window, WM_CLOSE, 0, 0);
        std::lock_guard lock(g_messageHooksMutex);
        auto it = g_messageHooks.find(id);
        if (it != g_messageHooks.end() && it->second.owner == owner) {
            it->second.acknowledged = true;
        }
    }

    std::lock_guard lock(g_messageHooksMutex);
    return complete && !g_pendingCallbackThreadRegistrations && g_modRefCount == 0 &&
           std::all_of(g_messageHooks.begin(), g_messageHooks.end(), [](const auto& entry) {
               const auto& hooks = entry.second;
               return hooks.acknowledged ||
                      WaitForSingleObject(hooks.owner.get(), 0) == WAIT_OBJECT_0;
           });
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
