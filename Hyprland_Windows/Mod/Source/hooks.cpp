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

#include <tlhelp32.h>

#include <cstddef>

struct NativeCaptionMove {
    HWND hwnd = nullptr;
    POINT grab{};
};

struct PendingModifierDrag {
    HWND hwnd = nullptr;
    POINT grab{};
    WPARAM kind = kDragMove;
    HHOOK hook = nullptr;
    DWORD threadId = 0;
    WPARAM command = 0;
    LPARAM position = 0;
    bool cancelled = false;
    bool entering = false;
};

static thread_local NativeCaptionMove g_captionMove;
static thread_local PendingModifierDrag g_pendingModifierDrag;

static HHOOK InstallModifierDragHook(DWORD threadId);
static void RemoveModifierDragHook(DWORD threadId, HHOOK hook);

void CancelPendingModifierDrag() {
    const auto drag = std::exchange(g_pendingModifierDrag, PendingModifierDrag{});
    if (drag.hook) {
        RemoveModifierDragHook(drag.threadId, drag.hook);
    }
    if (drag.entering) {
        RestoreDragInput();
    }
}

bool PrepareModifierDrag(HWND root, WPARAM kind) {
    const DWORD threadId = GetWindowThreadProcessId(root, nullptr);
    if (!threadId || (threadId != GetCurrentThreadId() &&
                      !AreModifierDragHooksReady(GetCurrentThreadId()))) {
        return false;
    }
    CancelPendingModifierDrag();
    const HHOOK hook = InstallModifierDragHook(threadId);
    if (!hook) {
        return false;
    }
    g_pendingModifierDrag = {.hwnd = root, .kind = kind, .hook = hook, .threadId = threadId};
    return true;
}

bool TrackModifierDrag(HWND root, WPARAM kind, POINT point, const MSG* command) {
    const DWORD id = GetCurrentThreadId();
    if (GetWindowThreadProcessId(root, nullptr) != id ||
        !AreModifierDragHooksReady(id)) {
        return false;
    }
    if ((!g_pendingModifierDrag.hook || g_pendingModifierDrag.hwnd != root ||
         g_pendingModifierDrag.kind != kind ||
         g_pendingModifierDrag.cancelled) && !PrepareModifierDrag(root, kind)) {
        return false;
    }
    g_pendingModifierDrag.grab = point;
    g_pendingModifierDrag.command = command->wParam;
    g_pendingModifierDrag.position = command->lParam;
    return true;
}

static void ExpireModifierDragButton(bool right) {
    auto& drag = g_pendingModifierDrag;
    if (!drag.hwnd || (drag.kind == kDragResize) != right) {
        return;
    }
    if (!drag.command || drag.entering) {
        CancelPendingModifierDrag();
    } else {
        // The app may still hold the returned SC_SIZE. Without the CBT veto
        // it could start a keyboard resize after the physical right-up.
        drag.cancelled = true;
    }
}

static LRESULT CALLBACK ModifierDragCbtProc(int code, WPARAM command, LPARAM position) {
    ModRef ref;
    const LRESULT next = CallNextHookEx(nullptr, code, command, position);
    auto& drag = g_pendingModifierDrag;
    if (code != HCBT_SYSCOMMAND || !drag.command || drag.entering) {
        return next;
    }
    // CBT receives the normalized system command, but keeps its original
    // coordinates. The actual loop's target is checked at WM_ENTERSIZEMOVE.
    const WPARAM kind = command & 0xFFF0;
    if (kind != (drag.command & 0xFFF0) ||
        static_cast<DWORD>(position) != static_cast<DWORD>(drag.position)) {
        if (kind == SC_MOVE || kind == SC_SIZE) {
            CancelPendingModifierDrag();
        }
        return next;
    }
    if (next || g_uninitializing || drag.cancelled ||
        GetWindowThreadProcessId(drag.hwnd, nullptr) != drag.threadId ||
        !IsFrameWindow(drag.hwnd) || !IsWindowEnabled(drag.hwnd) || IsIconic(drag.hwnd) ||
        (drag.kind != kDragMove && IsZoomed(drag.hwnd)) ||
        !(GetAsyncKeyState(PhysicalButtonVk(drag.kind == kDragResize)) & 0x8000)) {
        CancelPendingModifierDrag();
        return next ? next : 1;
    }

    RemoveModifierDragHook(drag.threadId, drag.hook);
    drag.hook = nullptr;
    drag.entering = true;
    g_captionMove = {};
    if (!PrepareModifierDragInput(drag.kind)) {
        CancelPendingModifierDrag();
        return 1;
    }
    return 0;
}

static void TrackCaptionMove(HWND hwnd, WPARAM command, LPARAM position, bool sent) {
    const WPARAM kind = command & 0xFFF0;
    if (kind != SC_MOVE && kind != SC_SIZE) {
        return;
    }

    if (g_pendingModifierDrag.command &&
        (g_pendingModifierDrag.command & 0xFFF0) == kind &&
        static_cast<DWORD>(g_pendingModifierDrag.position) == static_cast<DWORD>(position)) {
        if (sent && g_pendingModifierDrag.hwnd == hwnd &&
            g_pendingModifierDrag.command == command) {
            return;  // the app can forward our returned command via SendMessage
        }
        // The CBT notification carries no HWND and drops the low command
        // bits. A different command seen here must not claim this intent.
        CancelPendingModifierDrag();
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

static void AdmitModifierDrag(HWND hwnd) {
    if (!g_pendingModifierDrag.entering) {
        return;
    }
    GUITHREADINFO info{sizeof(info)};
    if (!GetGUIThreadInfo(GetCurrentThreadId(), &info) ||
        !(info.flags & GUI_INMOVESIZE) || info.hwndMoveSize != hwnd) {
        return;
    }
    if (g_pendingModifierDrag.hwnd != hwnd) {
        CancelPendingModifierDrag();
        return;
    }

    const auto drag = std::exchange(g_pendingModifierDrag, PendingModifierDrag{});
    BeginModifierDrag(hwnd, drag.kind, drag.grab);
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
    if (g_pendingModifierDrag.hwnd && !g_pendingModifierDrag.command &&
        !(GetAsyncKeyState(PhysicalButtonVk(g_pendingModifierDrag.kind == kDragResize)) & 0x8000)) {
        CancelPendingModifierDrag();
    }
    if (!g_pendingModifierDrag.entering) {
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
            TrackCaptionMove(msg->hwnd, msg->wParam, msg->lParam, false);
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
            ExpireModifierDragButton(false);
            g_captionMove = {};
            if (ReplayHeldPress(msg, false)) {
                break;
            }
            consumed = HandleShortcutButtonUp(msg) || HandleLeftButtonUp();
            break;

        case WM_RBUTTONUP:
        case WM_NCRBUTTONUP:
            ExpireModifierDragButton(true);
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
// the app by DM_POINTERHITTEST, sent too (mouse.cpp). The sent move/size
// notification admits modifier drags and lets their effects follow the loop.
struct ThreadHooks {
    std::shared_ptr<void> owner;
    HHOOK getMessage = nullptr;
    HHOOK callWndProc = nullptr;
    HHOOK modifierDrag = nullptr;
    HWND teardownWindow = nullptr;
    bool teardownPosted = false;
    bool teardownSent = false;
    bool preparingTeardown = false;
    bool acknowledged = false;
};

std::mutex g_messageHooksMutex;
std::unordered_map<DWORD, ThreadHooks> g_messageHooks;
// A callback without a thread handle still owes a return proof. Keep its ID
// until we can track the current owner of that ID or prove the callback's
// thread exited.
static std::unordered_set<DWORD> g_pendingCallbackThreadRegistrations;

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
    CancelPendingModifierDrag();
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
            } else if (sent->message == WM_ENTERSIZEMOVE) {
                AdmitModifierDrag(sent->hwnd);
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
                TrackCaptionMove(sent->hwnd, sent->wParam, sent->lParam, true);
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
            case WM_EXITSIZEMOVE:
                if (sent->hwnd == g_pendingModifierDrag.hwnd) {
                    CancelPendingModifierDrag();
                }
                if (sent->hwnd == g_captionMove.hwnd) {
                    g_captionMove = {};
                }
                break;
            case WM_CANCELMODE:
                if (sent->hwnd == g_pendingModifierDrag.hwnd) {
                    ExpireModifierDragButton(g_pendingModifierDrag.kind == kDragResize);
                }
                break;
            case WM_LBUTTONUP:
            case WM_NCLBUTTONUP:
                ExpireModifierDragButton(false);
                if (sent->hwnd == g_captionMove.hwnd) {
                    g_captionMove = {};
                }
                break;
            case WM_RBUTTONUP:
            case WM_NCRBUTTONUP:
                ExpireModifierDragButton(true);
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

// Holding the thread object prevents an old registration from being mistaken
// for a fresh thread that happens to get the same ID.
static ThreadHooks* RegisterCallbackThreadLocked(DWORD id, bool* exited = nullptr) {
    auto it = g_messageHooks.find(id);
    if (it != g_messageHooks.end()) {
        const DWORD wait = WaitForSingleObject(it->second.owner.get(), 0);
        if (wait != WAIT_OBJECT_0) {
            return wait == WAIT_TIMEOUT ? &it->second : nullptr;
        }
    }
    std::erase_if(g_messageHooks, [](const auto& entry) {
        return WaitForSingleObject(entry.second.owner.get(), 0) == WAIT_OBJECT_0;
    });
    HANDLE owner = OpenCallbackThread(id);
    if (!owner) {
        return nullptr;
    }
    const DWORD process = GetCurrentProcessId();
    const DWORD ownerProcess = GetProcessIdOfThread(owner);
    const DWORD wait = WaitForSingleObject(owner, 0);
    if (ownerProcess != process || wait != WAIT_TIMEOUT) {
        if (exited) {
            // A live TID is system-wide unique. A foreign or terminated
            // thread at this ID proves that the original owner cannot run.
            *exited = (ownerProcess && ownerProcess != process) || wait == WAIT_OBJECT_0;
        }
        CloseHandle(owner);
        return nullptr;
    }
    auto& hooks = g_messageHooks[id];
    hooks.owner = std::shared_ptr<void>(owner, CloseHandle);
    return &hooks;
}

bool RecordModCallbackThread() {
    std::lock_guard lock(g_messageHooksMutex);
    const DWORD id = GetCurrentThreadId();
    if (RegisterCallbackThreadLocked(id)) {
        g_pendingCallbackThreadRegistrations.erase(id);
        return true;
    }
    g_pendingCallbackThreadRegistrations.insert(id);
    return false;
}

static void ReconcilePendingCallbackThreadsLocked() {
    std::erase_if(g_pendingCallbackThreadRegistrations, [](DWORD id) {
        bool exited = false;
        // A live same-process successor goes through the same return barrier
        // as the original owner. The stable handle follows that thread object.
        return RegisterCallbackThreadLocked(id, &exited) || exited;
    });
    if (g_pendingCallbackThreadRegistrations.empty()) {
        return;
    }

    // OpenThread can fail while the thread is still alive. Only a complete
    // snapshot taken after these registrations can prove a PID/TID is gone.
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return;
    }
    const DWORD process = GetCurrentProcessId();
    const DWORD coordinator = GetCurrentThreadId();
    std::unordered_set<DWORD> present;
    bool foundCoordinator = false;
    THREADENTRY32 thread{sizeof(thread)};
    BOOL haveThread = Thread32First(snapshot, &thread);
    constexpr size_t ownerFieldEnd = offsetof(THREADENTRY32, th32OwnerProcessID) +
                                     sizeof(thread.th32OwnerProcessID);
    while (haveThread && thread.dwSize >= ownerFieldEnd) {
        if (thread.th32OwnerProcessID == process) {
            const DWORD id = thread.th32ThreadID;
            foundCoordinator |= id == coordinator;
            if (g_pendingCallbackThreadRegistrations.contains(id)) {
                present.insert(id);
            }
        }
        thread.dwSize = sizeof(thread);
        haveThread = Thread32Next(snapshot, &thread);
    }
    const bool complete = !haveThread && GetLastError() == ERROR_NO_MORE_FILES &&
                          foundCoordinator;
    CloseHandle(snapshot);
    if (complete) {
        std::erase_if(g_pendingCallbackThreadRegistrations, [&](DWORD id) {
            return !present.contains(id);
        });
    }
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
    g_pendingCallbackThreadRegistrations.erase(threadId);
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

static bool ModifierDragHooksReadyLocked(const decltype(g_messageHooks)::iterator& it) {
    return !g_uninitializing && it != g_messageHooks.end() &&
           it->second.getMessage && it->second.callWndProc &&
           WaitForSingleObject(it->second.owner.get(), 0) == WAIT_TIMEOUT;
}

bool AreModifierDragHooksReady(DWORD threadId) {
    std::lock_guard lock(g_messageHooksMutex);
    return ModifierDragHooksReadyLocked(g_messageHooks.find(threadId));
}

static HHOOK InstallModifierDragHook(DWORD threadId) {
    std::lock_guard lock(g_messageHooksMutex);
    const auto it = g_messageHooks.find(threadId);
    if (!ModifierDragHooksReadyLocked(it)) {
        return nullptr;
    }
    auto& hook = it->second.modifierDrag;
    if (!hook) {
        hook = SetWindowsHookExW(WH_CBT, ModifierDragCbtProc, nullptr, threadId);
        if (!hook) {
            ModLog(L"Modifier drag WH_CBT hook failed for thread %u (%u)", threadId, GetLastError());
        }
    }
    return hook;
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

static void RemoveModifierDragHook(DWORD threadId, HHOOK hook) {
    std::lock_guard lock(g_messageHooksMutex);
    const auto it = g_messageHooks.find(threadId);
    if (it != g_messageHooks.end() && it->second.modifierDrag == hook) {
        RemoveMessageHook(it->second.modifierDrag);
    }
}

static bool RemoveThreadMessageHooks(ThreadHooks& hooks) {
    const bool removedDrag = RemoveMessageHook(hooks.modifierDrag);
    const bool removedSent = RemoveMessageHook(hooks.callWndProc);
    const bool removedPosted = RemoveMessageHook(hooks.getMessage);
    return removedDrag && removedSent && removedPosted;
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
        ReconcilePendingCallbackThreadsLocked();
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
    return complete && g_pendingCallbackThreadRegistrations.empty() && g_modRefCount == 0 &&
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
