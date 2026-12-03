// Mod lifecycle: what Windhawk calls to load, reconfigure and unload us.
#include "common.h"

std::atomic<bool> g_uninitializing;
std::mutex g_registrationMutex;
std::mutex g_modLogMutex;
std::atomic<int> g_modRefCount;
static thread_local unsigned g_runningModCallbacks;
static thread_local bool g_callbackThreadRecorded;
static std::atomic<bool> g_deferredTeardown;
static bool g_modPinnedForTeardown;

ModRef::ModRef() {
    ++g_modRefCount;
    if (!g_callbackThreadRecorded) {
        g_callbackThreadRecorded = RecordModCallbackThread();
    }
    duringShutdown = g_uninitializing;
    if (!duringShutdown) {
        ++g_runningModCallbacks;
    }
}

ModRef::~ModRef() {
    if (!duringShutdown) {
        --g_runningModCallbacks;
    }
    --g_modRefCount;
}

// Every worker is started here and tracked by its thread handle. Dropping
// its reference is the last thing a worker does before returning, so only
// a signaled handle proves that it's left the image.
std::mutex g_threadsMutex;
std::vector<HANDLE> g_threads;

bool StartModThread(LPTHREAD_START_ROUTINE proc, void* param, DWORD* threadId) {
    std::lock_guard admission(g_registrationMutex);
    if (g_uninitializing) {
        return false;
    }
    g_modRefCount++;  // the thread's own, dropped as it ends
    HANDLE thread = CreateThread(nullptr, 0, proc, param, 0, threadId);
    if (!thread) {
        ModLog(L"CreateThread failed (%u)", GetLastError());
        g_modRefCount--;
        return false;
    }
    std::lock_guard<std::mutex> lock(g_threadsMutex);
    // The ones that are done go, or a long session piles up a handle a drag.
    g_threads.erase(std::remove_if(g_threads.begin(), g_threads.end(),
                                   [](HANDLE h) {
                                       if (WaitForSingleObject(h, 0) !=
                                           WAIT_OBJECT_0) {
                                           return false;
                                       }
                                       CloseHandle(h);
                                       return true;
                                   }),
                    g_threads.end());
    g_threads.push_back(thread);
    return true;
}

static bool ModThreadsStopped() {
    std::lock_guard lock(g_threadsMutex);
    return std::all_of(g_threads.begin(), g_threads.end(), [](HANDLE thread) {
        return WaitForSingleObject(thread, 0) == WAIT_OBJECT_0;
    });
}

void JoinModThreads() {
    std::vector<HANDLE> threads;
    {
        std::lock_guard<std::mutex> lock(g_threadsMutex);
        threads.swap(g_threads);
    }
    for (HANDLE thread : threads) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
}

HANDLE CreateModReadyEvent(HANDLE* workerReady) {
    HANDLE callerReady = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!callerReady) {
        return nullptr;
    }
    HANDLE process = GetCurrentProcess();
    if (!DuplicateHandle(process, callerReady, process, workerReady,
                         EVENT_MODIFY_STATE, FALSE, 0)) {
        CloseHandle(callerReady);
        return nullptr;
    }
    return callerReady;
}

struct WindowTeardown {
    HWND hwnd;
    UINT message;
    WPARAM action;
};

static std::vector<WindowTeardown> PendingWindowTeardowns() {
    std::vector<WindowTeardown> pending;
    const auto append = [&](const std::vector<HWND>& windows, UINT message,
                            WPARAM action) {
        for (HWND hwnd : windows) {
            DWORD pid = 0;
            if (GetWindowThreadProcessId(hwnd, &pid) &&
                pid == GetCurrentProcessId()) {
                pending.push_back({hwnd, message, action});
            }
        }
    };
    append(SnapshotModifierDragWindows(), g_msgDrag, kDragStop);
    append(SnapshotFadedWindows(), g_msgDrag, kDragUnfade);
    append(SnapshotSnappedWindows(), g_msgDrag, kDragUnsnap);
    append(SnapshotTouchpadWindows(), g_msgDrag, kDragUntouch);
    append(SnapshotFramelessWindows(), g_msgFrameless, kActionShow);
    return pending;
}

static LPARAM TeardownToken() {
    // Both message IDs are shared across mod versions and processes. A late
    // cleanup belongs only to the copy that requested it.
    return reinterpret_cast<LPARAM>(&g_uninitializing);
}

bool IsModTeardownRequest(LPARAM token) {
    // A sent message can arrive inside a modal loop or a reentrant window
    // procedure while an earlier callback on this thread is still mutating
    // the same window. Retry after that callback has returned.
    return MatchesModTeardownToken(token) && CanTeardownOnCurrentThread();
}

bool MatchesModTeardownToken(LPARAM token) {
    return token == TeardownToken() && g_uninitializing;
}

bool CanTeardownOnCurrentThread() {
    return g_runningModCallbacks == 0;
}

static void SendWindowTeardown(const WindowTeardown& request, DWORD timeout) {
    DWORD pid = 0;
    if (!GetWindowThreadProcessId(request.hwnd, &pid) ||
        pid != GetCurrentProcessId()) {
        return;
    }
    SendMessageTimeoutW(request.hwnd, request.message, request.action,
                        TeardownToken(),
                        SMTO_ABORTIFHUNG | SMTO_BLOCK | SMTO_ERRORONEXIT,
                        timeout, nullptr);
}

static bool FinishWindowTeardown(DWORD budget) {
    const DWORD start = GetTickCount();
    const auto remaining = [=] {
        if (budget == INFINITE) {
            return budget;
        }
        const DWORD elapsed = GetTickCount() - start;
        return elapsed < budget ? budget - elapsed : 0;
    };

    for (DWORD time = remaining(); time; time = remaining()) {
        const auto pending = PendingWindowTeardowns();
        if (pending.empty()) {
            if (HasUncoveredWindows()) {
                RestoreAllUncovered();
            }
            const bool ready = ModThreadsStopped() && UnregisterCaptionPanelClass();
            if (AcknowledgeCallbackReturns(GetTickCount(), std::min<DWORD>(50, remaining()), ready)) {
                RemoveMessageHooks();
                JoinModThreads();
                return true;
            }
        } else {
            AcknowledgeCallbackReturns(GetTickCount(), std::min<DWORD>(50, remaining()), false);
            for (const WindowTeardown& request : pending) {
                const DWORD left = remaining();
                if (!left) {
                    break;
                }
                SendWindowTeardown(request, std::min<DWORD>(50, left));
            }
        }
        Sleep(std::min<DWORD>(100, remaining()));
    }
    return false;
}

static DWORD WINAPI DeferredWindowTeardownThread(void*) {
    constexpr DWORD waitBudget = 1500;
    if (FinishWindowTeardown(waitBudget)) {
        g_deferredTeardown = false;
    } else {
        // The image is pinned. Keep pending owner-thread cleanup valid, but
        // leave no coordinator polling when an owner cannot answer.
        AbandonCallbackReturnProof();
    }
    return 0;
}

BOOL Wh_ModInit() {
    Wh_Log(L"Init");

    if (g_deferredTeardown) {
        Wh_Log(L"The previous instance still has pending window cleanup");
        return FALSE;
    }
    if (g_modPinnedForTeardown) {
        Wh_Log(L"Restart this process before loading the same mod build again");
        return FALSE;
    }
    g_uninitializing = false;

    g_msgFrameless = RegisterWindowMessageW(L"HyprlandWindows_" WH_MOD_ID);
    g_msgDrag = RegisterWindowMessageW(L"HyprlandWindowsDrag_" WH_MOD_ID);
    g_msgEdgeInput = RegisterWindowMessageW(L"HyprlandWindows_EdgeInput_" WH_MOD_ID);
    if (!g_msgFrameless || !g_msgDrag || !g_msgEdgeInput) {
        Wh_Log(L"RegisterWindowMessage failed");
        return FALSE;
    }

    // Both messages cross process boundaries: a UWP window, for one, is framed
    // by a window of ApplicationFrameHost.exe, which runs at a higher
    // integrity level than the app itself. Without this the UIPI message
    // filter drops the request and nothing happens at all.
    ChangeWindowMessageFilter(g_msgFrameless, MSGFLT_ADD);
    ChangeWindowMessageFilter(g_msgDrag, MSGFLT_ADD);

    LoadSettings();

    // Only short, non-blocking functions are hooked. Message interception is a
    // WH_GETMESSAGE hook instead, installed per thread below.
    WindhawkUtils::SetFunctionHook(CreateWindowExW, CreateWindowExW_Hook,
                                   &CreateWindowExW_Original);
    WindhawkUtils::SetFunctionHook(CreateWindowExA, CreateWindowExA_Hook,
                                   &CreateWindowExA_Original);

    return TRUE;
}

void Wh_ModAfterInit() {
    InstallMessageHooks();
    // In the shell, the thread that keeps the Start menu shut after a Win +
    // mouse gesture and sees the key bindings first - up from the start, so it
    // is there to be found.
    StartKeyboardServer();
    // And the one that takes Win+Tab through the desktops.
    if (IsShellProcess()) {
        StartDesktopThread();
    }
    RefreshBorderColors();
    if (g_settings.hideByDefault) {
        AutoHideExistingWindows();
    }
}

void Wh_ModBeforeUninit() {
    Wh_Log(L"BeforeUninit: restoring title bars");

    // Before anything else, so that nothing installs a hook or subclasses a
    // window behind the teardown's back.
    {
        std::lock_guard admission(g_registrationMutex);
        std::lock_guard logging(g_modLogMutex);
        g_uninitializing = true;
    }
    ClearModifierDragReadiness();

    // The message hooks now only service owner-thread cleanup. They are
    // detached before the final acknowledgment in Wh_ModUninit.
    ShutdownKeyboardServer();
    ShutdownDesktopThread();

    // And stop the border fades before the windows get their defaults back:
    // a color written after that would stay on the window for good.
    FinishBorderFades();
    RestoreAllBorderColors();

    // Let responsive owners restore their windows now. The deadline covers
    // the sweep as a whole, even if a process owns many blocked windows.
    constexpr DWORD waitBudget = 200;
    const DWORD start = GetTickCount();
    for (const WindowTeardown& request : PendingWindowTeardowns()) {
        const DWORD elapsed = GetTickCount() - start;
        const bool sameThread = GetWindowThreadProcessId(request.hwnd, nullptr) ==
                                GetCurrentThreadId();
        if (sameThread || elapsed < waitBudget) {
            const DWORD timeout = sameThread ? 0 : std::min<DWORD>(50, waitBudget - elapsed);
            SendWindowTeardown(request, timeout);
        }
    }
    for (const WindowTeardown& request : PendingWindowTeardowns()) {
        DWORD pid = 0;
        const DWORD owner = GetWindowThreadProcessId(request.hwnd, &pid);
        Wh_Log(L"Window %p (thread %u) still needs owner-thread cleanup",
               request.hwnd, owner);
        // A responsive owner may be inside one of our modal loops. Let every
        // owner see the shutdown token even if the bounded sweep ran out of
        // time before it could send to this window.
        if (owner && owner != GetCurrentThreadId() && pid == GetCurrentProcessId()) {
            SendNotifyMessageW(request.hwnd, request.message, request.action,
                               TeardownToken());
        }
    }
}

void Wh_ModUninit() {
    Wh_Log(L"Uninit");

    ChangeWindowMessageFilter(g_msgFrameless, MSGFLT_REMOVE);
    ChangeWindowMessageFilter(g_msgDrag, MSGFLT_REMOVE);

    // Let workers that were already asked to stop return normally. A GUI
    // callback can be inside an application's procedure and never return,
    // so the engine gets a bounded wait even if all subclasses are detached.
    constexpr DWORD waitBudget = 200;
    const DWORD start = GetTickCount();
    do {
        const bool ready = ModThreadsStopped() && PendingWindowTeardowns().empty() &&
                           !HasUncoveredWindows() && UnregisterCaptionPanelClass();
        if (AcknowledgeCallbackReturns(start, waitBudget, ready)) {
            RemoveMessageHooks();
            JoinModThreads();
            return;
        }
        Sleep(10);
    } while (GetTickCount() - start < waitBudget);

    // Windhawk can now release its image reference and engine context. A
    // callback on an unresponsive GUI thread may still have to return through
    // this image after dropping its last reference count in a destructor.
    // Only the exceptional path pins the DLL, until the process exits.
    const auto address = reinterpret_cast<LPCWSTR>(&DeferredWindowTeardownThread);
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            address, &module)) {
        Wh_Log(L"Cannot locate the mod image (%u)", GetLastError());
        FinishWindowTeardown(INFINITE);
        return;
    }
    if (module != GetModuleHandleW(nullptr)) {
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                    GET_MODULE_HANDLE_EX_FLAG_PIN,
                                address, &module)) {
            Wh_Log(L"Cannot retain the mod image (%u)", GetLastError());
            FinishWindowTeardown(INFINITE);
            return;
        }
        g_modPinnedForTeardown = true;
        Wh_Log(L"The mod image stays mapped until the process exits");
    }
    g_deferredTeardown = true;
    HANDLE thread = CreateThread(nullptr, 0, DeferredWindowTeardownThread,
                                 nullptr, 0, nullptr);
    if (thread) {
        CloseHandle(thread);
        return;
    }

    // The requests already queued may still be handled. Without a worker to
    // confirm completion, keep the reference and reject reloading this copy.
    Wh_Log(L"Cannot start deferred window cleanup (%u); retaining the image",
           GetLastError());
}

void Wh_ModSettingsChanged() {
    Wh_Log(L"SettingsChanged");

    bool wasHidingByDefault = g_settings.hideByDefault;
    const MenuBarMode previousMenuBarMode = g_settings.menuBarMode;
    LoadSettings();

    for (HWND hwnd : SnapshotFramelessWindows()) {
        ApplyCorners(hwnd);
        if (previousMenuBarMode != g_settings.menuBarMode) {
            RequestFrameless(hwnd, kActionRefreshLayout);
        }
    }
    // Which windows the border colors apply to is a setting of its own, so
    // this goes over all of them rather than over the frameless ones.
    InstallMessageHooks();
    RefreshBorderColors();
    DesktopSettingsChanged();

    if (g_settings.hideByDefault) {
        AutoHideExistingWindows();
    } else if (wasHidingByDefault) {
        RestoreAutoHiddenWindows();
    }
}
