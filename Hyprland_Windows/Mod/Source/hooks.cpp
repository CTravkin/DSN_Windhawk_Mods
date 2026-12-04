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
// message is handed over. A modifier drag uses a separate owner-thread
// dispatch and cancels its own modal loop before unloading.
#include "common.h"

#include <tlhelp32.h>

#include <cstddef>

struct NativeCaptionMove {
    HWND hwnd = nullptr;
    POINT grab{};
};

static thread_local NativeCaptionMove g_captionMove;
static bool AreModifierDragHooksReady(DWORD threadId);
static HHOOK InstallModifierDragHook(DWORD threadId);
static void RemoveModifierDragHook(DWORD threadId, HHOOK hook);

namespace {
constexpr UINT_PTR kModifierDragDispatchSubclass = 1;
constexpr PCWSTR kModifierDragReadyProperty = L"HyprlandWindows.ModifierDragReady_" WH_MOD_ID;

struct ModifierDrag {
    HWND hwnd;
    POINT grab;
    WPARAM kind;
    UINT_PTR cookie;
    ULONGLONG postedAt;
};

struct ActiveModifierDrag {
    ModifierDrag request;
    WPARAM command;
    LPARAM position;
    bool attempted = false;
    bool prepared = false;
    bool entered = false;
    bool stopPosted = false;
};

std::mutex g_modifierDragWindowsMutex;
std::unordered_set<HWND> g_modifierDragWindows;
thread_local ModifierDrag g_queuedModifierDrag{};
thread_local ActiveModifierDrag* g_activeModifierDrag;
thread_local ULONGLONG g_modifierDragReleaseTime[2]{};

bool ProbeModifierDragHook(DWORD owner) {
    const HHOOK hook = InstallModifierDragHook(owner);
    if (!hook) {
        return false;
    }
    RemoveModifierDragHook(owner, hook);
    return true;
}

LRESULT CALLBACK ModifierDragDispatchProc(HWND hwnd, UINT message, WPARAM wParam,
                                         LPARAM lParam, UINT_PTR id, DWORD_PTR data);

void ForgetModifierDragWindow(HWND hwnd) {
    std::lock_guard lock(g_modifierDragWindowsMutex);
    g_modifierDragWindows.erase(hwnd);
}

bool DiscardQueuedModifierDrag(bool keepTracked = false) {
    auto& request = g_queuedModifierDrag;
    if (!request.hwnd) {
        return true;
    }
    request.cookie = 0;
    const HWND hwnd = request.hwnd;
    if (IsWindow(hwnd) &&
        !RemoveWindowSubclass(hwnd, ModifierDragDispatchProc, kModifierDragDispatchSubclass)) {
        return false;
    }
    request = {};
    if (!keepTracked) {
        ForgetModifierDragWindow(hwnd);
    }
    return true;
}

void ExpireQueuedModifierDrag(bool right) {
    const auto& request = g_queuedModifierDrag;
    if (request.hwnd && (request.kind == kDragResize) == right) {
        DiscardQueuedModifierDrag();
    }
}

ULONGLONG ModifierDragMessageTime(DWORD timestamp) {
    // MSG::time is the low 32 bits of the system tick at enqueue time.
    const ULONGLONG now = GetTickCount64();
    const DWORD age = static_cast<DWORD>(now) - timestamp;
    return age <= now ? now - age : 0;
}

void ObserveModifierDragRelease(const MSG& msg, bool right) {
    const ULONGLONG releasedAt = ModifierDragMessageTime(msg.time);
    g_modifierDragReleaseTime[right] = std::max(g_modifierDragReleaseTime[right], releasedAt);
    if (g_queuedModifierDrag.postedAt <= releasedAt) {
        ExpireQueuedModifierDrag(right);
    }
}

bool IsMovingOrSizingWindow(HWND hwnd) {
    GUITHREADINFO info{sizeof(info)};
    return GetGUIThreadInfo(GetCurrentThreadId(), &info) &&
           (info.flags & GUI_INMOVESIZE) && info.hwndMoveSize == hwnd;
}

WPARAM ModifierDragStopReleaseMarker() {
    return reinterpret_cast<WPARAM>(&g_modifierDragWindows);
}

void StopActiveModifierDrag(HWND hwnd) {
    auto* drag = g_activeModifierDrag;
    if (drag && !drag->stopPosted && drag->request.hwnd == hwnd && IsMovingOrSizingWindow(hwnd)) {
        // The native loop consumes a left-button release. With no HWND the
        // packet cannot reach a window procedure if the loop has ended.
        drag->stopPosted = PostThreadMessageW(GetCurrentThreadId(), WM_LBUTTONUP,
                                              ModifierDragStopReleaseMarker(),
                                              static_cast<LPARAM>(drag->request.cookie));
    }
}

bool FilterModifierDragStopRelease(MSG* msg) {
    if (msg->hwnd || msg->message != WM_LBUTTONUP ||
        msg->wParam != ModifierDragStopReleaseMarker()) {
        return false;
    }
    auto* drag = g_activeModifierDrag;
    if (!drag || drag->request.cookie != static_cast<UINT_PTR>(msg->lParam) ||
        !IsMovingOrSizingWindow(drag->request.hwnd)) {
        msg->message = WM_NULL;
    } else {
        drag->stopPosted = false;
    }
    msg->wParam = 0;
    msg->lParam = 0;
    return true;
}

void AdmitModifierDrag(HWND hwnd) {
    auto* drag = g_activeModifierDrag;
    if (!drag || !drag->attempted || drag->entered || !IsMovingOrSizingWindow(hwnd)) {
        return;
    }
    if (drag->request.hwnd != hwnd) {
        // An app can call DefWindowProc for another HWND while it handles
        // our sent system command. CBT does not report that HWND.
        RestoreModifierDragPreparation();
        drag->attempted = false;
        drag->prepared = false;
        return;
    }
    drag->entered = true;
    if (g_uninitializing || !drag->prepared) {
        StopActiveModifierDrag(hwnd);
    } else {
        BeginModifierDrag(hwnd, drag->request.kind, drag->request.grab);
    }
}

LRESULT CALLBACK ModifierDragCbtProc(int code, WPARAM command, LPARAM position) {
    ModRef ref;
    const LRESULT next = CallNextHookEx(nullptr, code, command, position);
    auto* drag = g_activeModifierDrag;
    if (next || !drag || code != HCBT_SYSCOMMAND || drag->entered || drag->attempted ||
        (command & 0xFFF0) != (drag->command & 0xFFF0) ||
        static_cast<DWORD>(position) != static_cast<DWORD>(drag->position)) {
        return next;
    }
    drag->attempted = true;
    WPARAM currentCommand = 0;
    if (!g_uninitializing &&
        MakeModifierDragCommand(drag->request.hwnd, drag->request.kind,
                                drag->request.grab, &currentCommand)) {
        drag->prepared = PrepareModifierDragInput(drag->request.kind);
    }
    return next;
}

void ExecuteModifierDrag(const ModifierDrag& request) {
    const DWORD owner = GetCurrentThreadId();
    WPARAM command = 0;
    if (g_uninitializing || g_activeModifierDrag || IsInMoveSizeLoop() ||
        GetWindowThreadProcessId(request.hwnd, nullptr) != owner ||
        !MakeModifierDragCommand(request.hwnd, request.kind, request.grab, &command)) {
        return;
    }
    const HHOOK hook = InstallModifierDragHook(owner);
    if (!hook) {
        return;
    }
    ActiveModifierDrag active{request, command, MAKELPARAM(request.grab.x, request.grab.y)};
    g_activeModifierDrag = &active;
    g_captionMove = {};
    if (!g_uninitializing) {
        SendMessageW(request.hwnd, WM_SYSCOMMAND, command, active.position);
    }
    g_activeModifierDrag = nullptr;
    RemoveModifierDragHook(owner, hook);
    if (active.entered && !g_uninitializing) {
        ReleaseForcedLeftButton();
        RestoreHiddenAlt();
    } else {
        RestoreModifierDragPreparation();
    }
}

LRESULT CALLBACK ModifierDragDispatchProc(HWND hwnd, UINT message, WPARAM wParam,
                                         LPARAM lParam, UINT_PTR id, DWORD_PTR) {
    ModRef ref;
    if (message == g_msgDrag && wParam == kDragDispatch) {
        const auto request = g_queuedModifierDrag;
        if (request.hwnd == hwnd && request.cookie && request.cookie == static_cast<UINT_PTR>(lParam) &&
            DiscardQueuedModifierDrag(true)) {
            ExecuteModifierDrag(request);
            ForgetModifierDragWindow(hwnd);
        }
        return 0;
    }
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, ModifierDragDispatchProc, id);
        g_queuedModifierDrag = {};
        ForgetModifierDragWindow(hwnd);
    } else if (hwnd == g_queuedModifierDrag.hwnd &&
               (message == WM_CANCELMODE || (message == g_msgDrag && wParam == kDragStop &&
                                             IsModTeardownRequest(lParam)))) {
        DiscardQueuedModifierDrag();
    }
    return DefSubclassProc(hwnd, message, wParam, lParam);
}
}  // namespace

bool QueueModifierDragDispatch(MSG* msg) {
    WPARAM command = 0;
    const DWORD owner = GetCurrentThreadId();
    const POINT point{GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam)};
    const bool right = msg->wParam == kDragResize;
    const ULONGLONG postedAt = ModifierDragMessageTime(msg->time);
    // A filtered pump can see the button-up before removing the old request.
    // On a time tie the queue timestamp cannot prove a request is newer.
    if (postedAt <= g_modifierDragReleaseTime[right] ||
        g_activeModifierDrag || IsInMoveSizeLoop() ||
        GetWindowThreadProcessId(msg->hwnd, nullptr) != owner ||
        !MakeModifierDragCommand(msg->hwnd, msg->wParam, point, &command) ||
        !ProbeModifierDragHook(owner) || !DiscardQueuedModifierDrag()) {
        return false;
    }
    std::lock_guard admission(g_registrationMutex);
    if (g_uninitializing ||
        !TryInstallWindowSubclass(msg->hwnd, ModifierDragDispatchProc, kModifierDragDispatchSubclass, 0)) {
        return false;
    }
    static std::atomic<UINT_PTR> nextCookie{[] {
        LARGE_INTEGER counter{};
        QueryPerformanceCounter(&counter);
        return static_cast<UINT_PTR>(counter.QuadPart);
    }()};
    UINT_PTR cookie = ++nextCookie;
    if (!cookie) {
        cookie = ++nextCookie;
    }
    g_queuedModifierDrag = {msg->hwnd, point, msg->wParam, cookie, postedAt};
    {
        std::lock_guard lock(g_modifierDragWindowsMutex);
        g_modifierDragWindows.insert(msg->hwnd);
    }
    msg->wParam = kDragDispatch;
    msg->lParam = static_cast<LPARAM>(cookie);
    return true;
}

std::vector<HWND> SnapshotModifierDragWindows() {
    std::lock_guard lock(g_modifierDragWindowsMutex);
    return {g_modifierDragWindows.begin(), g_modifierDragWindows.end()};
}

static void TrackCaptionMove(HWND hwnd, WPARAM command, LPARAM position) {
    const WPARAM kind = command & 0xFFF0;
    if (kind != SC_MOVE && kind != SC_SIZE) {
        return;
    }

    if (g_activeModifierDrag && g_activeModifierDrag->request.hwnd == hwnd &&
        command == g_activeModifierDrag->command &&
        static_cast<DWORD>(position) == static_cast<DWORD>(g_activeModifierDrag->position)) {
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

static bool ForwardHostedEdgeButton(const MSG* msg, UINT nonClientMessage) {
    const HWND child = msg->hwnd;
    if (!child || GetCapture() || (!g_settings.topEdgeDrag && !g_settings.topEdgeResize)) {
        return false;
    }
    const HWND owner = GetAncestor(child, GA_ROOT);
    if (!owner || owner == child || GetWindowThreadProcessId(owner, nullptr) == GetCurrentThreadId() ||
        !GetPropW(owner, kManagedFrameProperty)) {
        return false;
    }

    POINT pt = msg->pt;
    if (!AreDpiAwarenessContextsEqual(GetWindowDpiAwarenessContext(child),
                                      GetWindowDpiAwarenessContext(owner)) &&
        (!LogicalToPhysicalPointForPerMonitorDPI(child, &pt) ||
         !PhysicalToLogicalPointForPerMonitorDPI(owner, &pt))) {
        return false;
    }
    const bool right = nonClientMessage == WM_NCRBUTTONDOWN || nonClientMessage == WM_NCRBUTTONUP;
    const LPARAM point = MAKELPARAM(pt.x, pt.y);
    const auto candidate = AdjustHitTest(owner, HTCLIENT, point, false);
    if ((candidate != HTCAPTION && (right || !IsTopResizeHit(candidate))) ||
        !FillsClientArea(child, owner)) {
        return false;
    }

    // The owner confirms it can take the hit. Leave the click with the
    // embedded window if the owner is busy, inaccessible or no longer managed.
    DWORD_PTR hit = HTNOWHERE;
    if (!SendMessageTimeoutW(owner, g_msgEdgeInput, 0, point,
                             SMTO_ABORTIFHUNG | SMTO_BLOCK | SMTO_ERRORONEXIT, 50, &hit) ||
        (hit != HTCAPTION && (right || !IsTopResizeHit(hit))) ||
        GetAncestor(child, GA_ROOT) != owner) {
        return false;
    }
    return PostMessageW(owner, g_msgEdgeInput, nonClientMessage, point);
}

// Called for every message an application removes from its queue. Returns
// with the message replaced by WM_NULL if it was consumed by the mod.
void ProcessRetrievedMessage(MSG* msg) {
    TrackModifierDoubleClickInput(msg);
    const bool onCaptionPanel = IsCaptionPanelWindow(msg->hwnd);
    switch (msg->message) {
        case WM_RBUTTONUP:
        case WM_NCRBUTTONUP:
            ObserveModifierDragRelease(*msg, true);
            break;
        case WM_LBUTTONUP:
        case WM_NCLBUTTONUP:
            ObserveModifierDragRelease(*msg, false);
            [[fallthrough]];
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
        case WM_NCLBUTTONDOWN:
        case WM_NCLBUTTONDBLCLK:
            if (!onCaptionPanel) {
                CancelCaptionPanelPressFromOtherWindow();
            }
            break;
    }
    if (onCaptionPanel) {
        if (msg->message == WM_LBUTTONDOWN || msg->message == WM_LBUTTONDBLCLK) {
            ResetModifierDoubleClick();
        }
        return;
    }
    if (g_queuedModifierDrag.hwnd &&
        !(GetAsyncKeyState(PhysicalButtonVk(g_queuedModifierDrag.kind == kDragResize)) & 0x8000)) {
        DiscardQueuedModifierDrag();
    }
    if (!g_activeModifierDrag) {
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
                if (!consumed && (msg->message == WM_LBUTTONDOWN || msg->message == WM_LBUTTONDBLCLK)) {
                    consumed = ForwardHostedEdgeButton(msg, msg->message == WM_LBUTTONDOWN
                        ? WM_NCLBUTTONDOWN : WM_NCLBUTTONDBLCLK);
                }
            }
            break;

        case WM_RBUTTONDOWN:
        case WM_RBUTTONDBLCLK:
        case WM_NCRBUTTONDOWN:
        case WM_NCRBUTTONDBLCLK:
            consumed =
                HandleShortcutButton(msg) || HandleModifierButtonDown(msg, true);
            if (!consumed && (msg->message == WM_RBUTTONDOWN || msg->message == WM_RBUTTONDBLCLK)) {
                consumed = ForwardHostedEdgeButton(msg, WM_NCRBUTTONDOWN);
            }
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
            if (!consumed && msg->message == WM_RBUTTONUP) {
                consumed = ForwardHostedEdgeButton(msg, WM_NCRBUTTONUP);
            }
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
                } else if (msg->wParam == kActionRefreshBorder) {
                    ReapplyBorderColorAfterActivation(msg->hwnd);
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
    HWND teardownProbeWindow = nullptr;
    bool teardownPosted = false;
    bool teardownSent = false;
    bool teardownProbeSearched = false;
    bool preparingTeardown = false;
    bool acknowledged = false;
};

std::mutex g_messageHooksMutex;
std::unordered_map<DWORD, ThreadHooks> g_messageHooks;
static bool g_teardownFallbackSearched;
static std::unordered_map<DWORD, HWND> g_teardownFallbackWindows;
static bool g_teardownProofAbandoned;
static constexpr PCWSTR kTeardownProofProperty = L"HyprlandWindows.TeardownProof_" WH_MOD_ID;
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

static HANDLE CallbackTeardownProofMarker() {
    return reinterpret_cast<HANDLE>(&g_teardownProofAbandoned);
}

static bool IsCallbackTeardownProofWindow(HWND window, DWORD owner) {
    return GetWindowThreadProcessId(window, nullptr) == owner &&
           GetPropW(window, kTeardownProofProperty) == CallbackTeardownProofMarker();
}

static bool RestoreCallbackThreadInput() {
    if (!CanTeardownOnCurrentThread()) {
        return false;
    }
    CancelPendingScale();
    return DiscardQueuedModifierDrag() && RestoreDragInput();
}

static void PrepareCallbackThreadTeardown(bool sent) {
    const DWORD id = GetCurrentThreadId();
    bool needProof;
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
        needProof = !g_teardownProofAbandoned;
    }

    HWND window = nullptr;
    // The system owns this window procedure. A sent message can prove the
    // owner left our removed hooks even if the app has no windows.
    if (RestoreCallbackThreadInput() && needProof) {
        window = CreateWindowExW(0, L"STATIC", nullptr, 0, 0, 0, 0, 0,
                                 HWND_MESSAGE, nullptr, nullptr, nullptr);
        if (window && !SetPropW(window, kTeardownProofProperty, CallbackTeardownProofMarker())) {
            DestroyWindow(window);
            window = nullptr;
        }
    }
    {
        std::lock_guard lock(g_messageHooksMutex);
        auto& hooks = g_messageHooks.at(id);
        hooks.preparingTeardown = false;
        if (!g_teardownProofAbandoned) {
            hooks.teardownWindow = window;
            return;
        }
    }
    if (window) {
        DestroyWindow(window);
    }
}

LRESULT CALLBACK GetMessageProc(int code, WPARAM wParam, LPARAM lParam) {
    ModRef ref;  // the image must not go away under this procedure

    // wParam carries the flags the caller passed to PeekMessage, which often
    // include the PM_QS_* filter bits, so it is a bitwise test. PM_NOREMOVE
    // means the app is only looking at the message; it stays in the queue and
    // we must not consume it.
    if (code == HC_ACTION && (wParam & PM_REMOVE) && lParam) {
        auto* msg = reinterpret_cast<MSG*>(lParam);
        if (FilterModifierDragStopRelease(msg)) {
            return CallNextHookEx(nullptr, code, wParam, lParam);
        }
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
        if (sent->message == WM_NCDESTROY && GetPropW(sent->hwnd, kModifierDragReadyProperty)) {
            RemovePropW(sent->hwnd, kModifierDragReadyProperty);
        }
        if (g_uninitializing) {
            if (sent->message == WM_NULL && sent->wParam == CallbackTeardownMarker()) {
                PrepareCallbackThreadTeardown(true);
            } else if (sent->message == WM_ENTERSIZEMOVE) {
                AdmitModifierDrag(sent->hwnd);
            } else if (sent->message == g_msgDrag && sent->wParam == kDragStop &&
                       MatchesModTeardownToken(sent->lParam)) {
                StopActiveModifierDrag(sent->hwnd);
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
            case WM_ACTIVATE:
                // Apps can replace the DWM color while handling activation,
                // after WM_NCACTIVATE. Reapply on the owning thread's queue.
                if (IsBorderColorTarget(sent->hwnd)) {
                    PostMessageW(sent->hwnd, g_msgFrameless, kActionRefreshBorder, 0);
                }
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
                if (sent->hwnd == g_captionMove.hwnd) {
                    g_captionMove = {};
                }
                break;
            case WM_LBUTTONUP:
            case WM_NCLBUTTONUP:
                ExpireQueuedModifierDrag(false);
                if (sent->hwnd == g_captionMove.hwnd) {
                    g_captionMove = {};
                }
                break;
            case WM_RBUTTONUP:
            case WM_NCRBUTTONUP:
                ExpireQueuedModifierDrag(true);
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

static bool AreModifierDragHooksReady(DWORD threadId) {
    std::lock_guard lock(g_messageHooksMutex);
    return ModifierDragHooksReadyLocked(g_messageHooks.find(threadId));
}

bool CanRequestModifierDrag(HWND root) {
    DWORD pid = 0;
    const DWORD owner = GetWindowThreadProcessId(root, &pid);
    if (!owner || !CanInstallWindowSubclass(root) ||
        !AreModifierDragHooksReady(GetCurrentThreadId())) {
        return false;
    }
    // We can verify a temporary hook synchronously on the current thread.
    // Another owner checks the hook itself before it hands out a dispatch
    // token. The property is the cross-process readiness notification.
    if (owner == GetCurrentThreadId()) {
        return !g_activeModifierDrag && ProbeModifierDragHook(owner);
    }
    return pid == GetCurrentProcessId() ? AreModifierDragHooksReady(owner)
                                       : GetPropW(root, kModifierDragReadyProperty) != nullptr;
}

static void PublishModifierDragReadiness(HWND root, DWORD owner) {
    std::lock_guard admission(g_registrationMutex);
    if (AreModifierDragHooksReady(owner)) {
        SetPropW(root, kModifierDragReadyProperty, reinterpret_cast<HANDLE>(1));
    }
}

static BOOL CALLBACK ClearModifierDragReadinessForWindow(HWND hwnd, LPARAM pid) {
    DWORD ownerPid = 0;
    if (GetWindowThreadProcessId(hwnd, &ownerPid) && ownerPid == static_cast<DWORD>(pid)) {
        RemovePropW(hwnd, kModifierDragReadyProperty);
    }
    return TRUE;
}

void ClearModifierDragReadiness() {
    EnumWindows(ClearModifierDragReadinessForWindow, GetCurrentProcessId());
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

    {
        std::lock_guard<std::mutex> lock(g_messageHooksMutex);
        InstallMessageHookLocked(threadId);
    }
    PublishModifierDragReadiness(hwnd, threadId);
    return TRUE;
}

void InstallMessageHooks() {
    EnumWindows(InstallHookEnumProc, (LPARAM)GetCurrentProcessId());
    if (!g_settings.topEdgeDrag && !g_settings.topEdgeResize && !g_settings.captionPanelEnabled) {
        return;
    }

    // EnumWindows skips threads whose only windows are embedded in another
    // process. They must be hooked even if their child existed before mod load.
    const HANDLE threads = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (threads == INVALID_HANDLE_VALUE) {
        return;
    }
    const DWORD process = GetCurrentProcessId();
    THREADENTRY32 entry{sizeof(entry)};
    for (BOOL have = Thread32First(threads, &entry); have; have = Thread32Next(threads, &entry)) {
        if (entry.th32OwnerProcessID != process) {
            continue;
        }
        GUITHREADINFO gui{sizeof(gui)};
        if (GetGUIThreadInfo(entry.th32ThreadID, &gui)) {
            std::lock_guard lock(g_messageHooksMutex);
            InstallMessageHookLocked(entry.th32ThreadID);
        }
    }
    CloseHandle(threads);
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
        g_teardownFallbackWindows.clear();
        g_teardownFallbackSearched = false;
        g_teardownProofAbandoned = false;
    }
}

void AbandonCallbackReturnProof() {
    std::vector<std::pair<HWND, DWORD>> probes;
    {
        std::lock_guard lock(g_messageHooksMutex);
        g_teardownProofAbandoned = true;
        g_teardownFallbackWindows.clear();
        for (auto& [id, hooks] : g_messageHooks) {
            if (hooks.teardownWindow) {
                probes.emplace_back(std::exchange(hooks.teardownWindow, nullptr), id);
            }
        }
    }
    // The pinned image still services pending cleanup on each owner. Close
    // only the system-owned proof windows, which have no coordinator now.
    for (const auto& [window, owner] : probes) {
        if (IsCallbackTeardownProofWindow(window, owner)) {
            SendNotifyMessageW(window, WM_CLOSE, 0, 0);
        }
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

struct CallbackFallbackSearch {
    DWORD process;
    DWORD start;
    DWORD budget;

    bool HasTime() const {
        return GetTickCount() - start < budget;
    }
};

static BOOL CALLBACK RememberCallbackWindow(HWND hwnd, LPARAM param) {
    const auto& search = *reinterpret_cast<const CallbackFallbackSearch*>(param);
    if (!search.HasTime()) {
        return FALSE;
    }
    DWORD process = 0;
    const DWORD owner = GetWindowThreadProcessId(hwnd, &process);
    if (process == search.process && g_messageHooks.contains(owner)) {
        g_teardownFallbackWindows.try_emplace(owner, hwnd);
    }
    return TRUE;
}

static BOOL CALLBACK RememberCallbackWindowTree(HWND hwnd, LPARAM param) {
    if (!RememberCallbackWindow(hwnd, param)) {
        return FALSE;
    }
    // The owning thread can have only a child hosted by a foreign process.
    EnumChildWindows(hwnd, RememberCallbackWindow, param);
    return reinterpret_cast<const CallbackFallbackSearch*>(param)->HasTime();
}

static HWND FindCallbackThreadWindow(DWORD id, DWORD start, DWORD budget) {
    GUITHREADINFO gui{sizeof(gui)};
    if (!GetGUIThreadInfo(id, &gui)) {
        return nullptr;
    }
    CallbackWindowSearch search{id};
    EnumThreadWindows(id, FindCallbackChildWindow, reinterpret_cast<LPARAM>(&search));
    if (search.window) {
        return search.window;
    }
    // EnumThreadWindows misses child and message-only windows. Build one
    // shared index for all recorded owners rather than rescan for each one.
    CallbackFallbackSearch fallback{GetCurrentProcessId(), start, budget};
    if (!g_teardownFallbackSearched && fallback.HasTime()) {
        g_teardownFallbackSearched = true;
        const auto param = reinterpret_cast<LPARAM>(&fallback);
        for (HWND candidate = nullptr;
             fallback.HasTime() &&
             (candidate = FindWindowExW(HWND_MESSAGE, candidate, nullptr, nullptr));) {
            if (!RememberCallbackWindowTree(candidate, param)) {
                break;
            }
        }
        if (fallback.HasTime()) {
            EnumWindows(RememberCallbackWindowTree, param);
        }
    }
    const auto found = g_teardownFallbackWindows.find(id);
    return found == g_teardownFallbackWindows.end() ? nullptr : found->second;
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
                    if (!hooks.teardownProbeSearched) {
                        hooks.teardownProbeSearched = true;
                        hooks.teardownProbeWindow = FindCallbackThreadWindow(id, start, budget);
                    }
                    sentProbe = hooks.teardownProbeWindow;
                    if (sentProbe && GetWindowThreadProcessId(sentProbe, nullptr) != id) {
                        hooks.teardownProbeWindow = sentProbe = nullptr;
                    }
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
            !IsCallbackTeardownProofWindow(window, id) ||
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
            it->second.teardownWindow = nullptr;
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
    PublishModifierDragReadiness(hwnd, GetCurrentThreadId());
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
