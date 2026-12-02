// Win + mouse: moving and resizing windows through the system's own
// move/resize loops.
//
// The mod never runs such a loop itself. A drag is requested by posting
// g_msgDrag to the window that is to be moved or resized, and when that
// window's own thread retrieves the request, the message is rewritten into the
// system command the loop starts from. The loop then runs where a title-bar
// drag would run it - inside the application's DispatchMessage - instead of
// inside the mod's message hook, which matters twice:
//
//   * A drag can last minutes. With the loop below one of our frames, the mod
//     could not be unloaded for as long as it lasts: the image would go away
//     under a thread that still has to return into it.
//   * A request survives crossing a thread or a process boundary, which a
//     WM_SYSCOMMAND posted into another process would not - the UIPI message
//     filter drops that one.
//
// Neither drag touches the global mouse state. The only thing the loops want
// that a Win + mouse drag cannot give them is the left mouse button: they
// track the mouse while it is held and end when it is released. Both of those
// are per-thread rather than global - the button state a loop reads is its own
// thread's synchronized copy, and the release is just a message - so the mod
// fakes the first and posts the second, and no other window ever sees a click
// that wasn't there.
#include "common.h"

UINT g_msgDrag;  // RegisterWindowMessage, set in Wh_ModInit

bool IsDragModifierDown() {
    return g_settings.dragModifier == DragModifier::Alt ? AltKeyDown()
                                                        : WinKeyDown();
}

// The other one of Win and Alt, held along with the modifier: the left button
// then resizes, for a touchpad, whose right button can be clicked but not held
// down through a drag. Not while Alt is a key of the drag's own already, for
// the shape or the magnet.
bool IsLeftResizeDown() {
    if (!g_settings.leftResize || !IsDragModifierDown()) {
        return false;
    }
    if (g_settings.dragModifier == DragModifier::Alt) {
        return WinKeyDown();
    }
    return g_settings.keepAspectVk != VK_MENU &&
           g_settings.snapModifierVk != VK_MENU && AltKeyDown();
}

// Whether a system move/resize loop is running on a thread.
bool IsThreadInMoveSizeLoop(DWORD threadId) {
    GUITHREADINFO info{sizeof(info)};
    return GetGUIThreadInfo(threadId, &info) && (info.flags & GUI_INMOVESIZE);
}

// The same for this thread. The loop pumps messages, so the mod sees them
// while it runs.
bool IsInMoveSizeLoop() {
    return IsThreadInMoveSizeLoop(GetCurrentThreadId());
}

int PhysicalButtonVk(bool right) {
    bool swapped = GetSystemMetrics(SM_SWAPBUTTON) != 0;
    return (right != swapped) ? VK_RBUTTON : VK_LBUTTON;
}

// A move or size loop only follows the mouse if this thread's synchronized
// button state says the left button is down. For a resize it never is - the
// user is holding the right one - and for a move it isn't either when another
// thread retrieved the press. Without this the loop starts in its keyboard
// mode instead, where it waits for the arrow keys and ignores the mouse.
//
// Nothing lets the button go again in that state afterwards: the release that
// ends a resize is posted, and a posted message does not update it. So the
// thread remembers, and the first message it retrieves after the loop puts
// the button back the way the mouse has it - or GetKeyState would go on
// saying it is down until the next real click.
thread_local bool g_leftButtonForced;

void ForceLeftButtonDown() {
    if (GetKeyState(VK_LBUTTON) < 0) {
        return;
    }
    BYTE keyState[256];
    if (GetKeyboardState(keyState)) {
        keyState[VK_LBUTTON] |= 0x80;
        if (SetKeyboardState(keyState)) {
            g_leftButtonForced = true;
        }
    }
}

static bool RestoreForcedLeftButtonState() {
    if (!g_leftButtonForced) {
        return true;
    }
    if (!(GetAsyncKeyState(PhysicalButtonVk(false)) & 0x8000)) {
        BYTE keyState[256];
        if (!GetKeyboardState(keyState)) {
            return false;
        }
        keyState[VK_LBUTTON] &= ~0x80;
        if (!SetKeyboardState(keyState)) {
            return false;
        }
    }
    g_leftButtonForced = false;
    return true;
}

void ReleaseForcedLeftButton() {
    if (g_leftButtonForced && !IsInMoveSizeLoop()) {
        RestoreForcedLeftButtonState();
    }
}

// A move with Alt held is Aero Snap's cue for the other layouts, the ones
// without maximizing at the top edge. With Alt as the modifier it is held
// through every move, so the loop is kept from seeing it: it goes from this
// thread's key state as the move starts, and again after each repeat of the
// key, and comes back as the keyboard has it once the loop is over. Let go of
// and pressed again during the move, it is meant for Aero Snap and stays.
thread_local bool g_altHidden;
// The first messages of a loop come before the thread is marked as in one.
// Wait for it to enter or for its preparation to be canceled before restoring.
thread_local bool g_restoreAltAfterMove;

static bool SetAltState(bool left, bool right) {
    BYTE keyState[256];
    if (!GetKeyboardState(keyState)) {
        return false;
    }
    auto set = [&](int vk, bool down) {
        keyState[vk] = (keyState[vk] & ~0x80) | (down ? 0x80 : 0);
    };
    set(VK_LMENU, left);
    set(VK_RMENU, right);
    set(VK_MENU, left || right);
    return SetKeyboardState(keyState) != FALSE;
}

void HideAlt() {
    if (SetAltState(false, false)) {
        g_altHidden = true;
        g_restoreAltAfterMove = false;
    }
}

void TrackAltInMove(const MSG* msg) {
    if (!g_altHidden || msg->wParam != VK_MENU) {
        return;
    }
    if (msg->message == WM_KEYUP || msg->message == WM_SYSKEYUP) {
        g_altHidden = false;
    } else if (IsInMoveSizeLoop()) {
        SetAltState(false, false);
    }
}

static bool RestoreHiddenAltState() {
    if (!g_altHidden) {
        return true;
    }
    if (!SetAltState(GetAsyncKeyState(VK_LMENU) & 0x8000,
                     GetAsyncKeyState(VK_RMENU) & 0x8000)) {
        return false;
    }
    g_altHidden = g_restoreAltAfterMove = false;
    return true;
}

void RestoreHiddenAlt() {
    if (!g_altHidden) {
        return;
    }
    if (IsInMoveSizeLoop()) {
        g_restoreAltAfterMove = true;
        return;
    }
    if (g_restoreAltAfterMove) {
        RestoreHiddenAltState();
    }
}

bool RestoreDragInput() {
    if (!g_leftButtonForced && !g_altHidden) {
        return true;
    }
    if (g_altHidden) {
        g_restoreAltAfterMove = true;
    }
    if (IsInMoveSizeLoop()) {
        return false;
    }
    const bool restoredLeft = RestoreForcedLeftButtonState();
    return RestoreHiddenAltState() && restoredLeft;
}

// Nearest corner to the cursor, as the WMSZ_* code SC_SIZE expects (Hyprland
// resizes from the nearest corner).
UINT ResizeEdgeForPoint(const RECT& rc, POINT pt) {
    bool left = pt.x < (rc.left + rc.right) / 2;
    bool top = pt.y < (rc.top + rc.bottom) / 2;
    if (top) {
        return left ? WMSZ_TOPLEFT : WMSZ_TOPRIGHT;
    }
    return left ? WMSZ_BOTTOMLEFT : WMSZ_BOTTOMRIGHT;
}

bool RequestDrag(HWND root, WPARAM kind, POINT pt) {
    // Posted, not sent: the loop has to run on the window's own thread. It
    // also means the request is retrieved before any input still queued, so a
    // button release already on its way is seen by the loop rather than by the
    // application.
    if (!PostMessageW(root, g_msgDrag, kind, MAKELPARAM(pt.x, pt.y))) {
        ModLog(L"Drag request for %p failed (%u)", root, GetLastError());
        return false;
    }
    return true;
}

////////////////////////////////////////////////////////////////////////////////
// Move

bool StartMove(HWND root, POINT pt, MSG* msg) {
    if (IsIconic(root)) {
        return false;
    }
    if (!(GetAsyncKeyState(PhysicalButtonVk(false)) & 0x8000)) {
        return false;  // released already; the loop would stick to the cursor
    }
    // The system's own caption-drag loop, so the drag gives everything a
    // title-bar drag would: Aero Snap at the screen edges, the Windows 11
    // snap-layouts flyout when the cursor reaches the top, and automatic
    // restore of a maximized window.
    msg->message = WM_SYSCOMMAND;
    msg->wParam = SC_MOVE | HTCAPTION;
    msg->lParam = MAKELPARAM(pt.x, pt.y);
    return true;
}

////////////////////////////////////////////////////////////////////////////////
// Resize
//
// Started from where the cursor is rather than from the corner, so the grab
// offset is kept and the resize is relative, like Hyprland's. Because this is
// the system's own resize loop, GPU-composited windows (Chrome, Electron)
// reflow live and native menu bars don't flicker - moving the window from the
// outside leaves stale content behind instead (test/chrome_resize_probe.cpp).
//
// The loop ends when the left button is released, which is never going to
// happen here - the user releases the right one - so a thread waits for the
// loop to be running, then for the right button, and then posts the release
// the loop is waiting for.

// Set while a resize of ours is running: the release below is the mod's, and
// if the loop has already ended without it - cancelled with Esc - it is the
// mod's to swallow as well.
thread_local bool g_pendingRelease;

constexpr int kResizePollMs = 8;
constexpr int kResizeLoopPollEvery = 12;  // about a tenth of a second
// A second release 60 ms later is not something anyone can see; a resize that
// stays glued to the cursor is.
constexpr int kReleaseAttempts = 10;
constexpr int kReleaseRetryMs = 60;

struct ResizeRelease {
    HWND root;
    DWORD threadId;  // the one whose loop this release is for
    int rightVk;
};

bool PostResizeRelease(const ResizeRelease& release) {
    POINT pt{};
    GetCursorPos(&pt);
    return PostMessageW(release.root, WM_LBUTTONUP, 0, MAKELPARAM(pt.x, pt.y));
}

static bool ResizeLoopRunning(const ResizeRelease& release) {
    GUITHREADINFO info{sizeof(info)};
    return GetGUIThreadInfo(release.threadId, &info) &&
           (info.flags & GUI_INMOVESIZE) && info.hwndMoveSize == release.root;
}

DWORD WINAPI ResizeReleaseThread(LPVOID param) {
    {
        std::unique_ptr<ResizeRelease> release(
            static_cast<ResizeRelease*>(param));

        // Wait for the button or the end of the loop: one cancelled
        // with Esc has already put the window back and wants no release. The
        // mod being on its way out counts as the button being let go of - a
        // loop nobody is left to post to would never end. The loop is asked
        // after less often than the button: asking takes a lock the loop
        // itself needs at every step, and a heavy window feels it.
        for (int poll = 1; (GetAsyncKeyState(release->rightVk) & 0x8000) &&
                           !g_uninitializing;
             poll++) {
            if (poll % kResizeLoopPollEvery == 0 &&
                !ResizeLoopRunning(*release)) {
                break;
            }
            Sleep(kResizePollMs);
        }

        // The release is then offered until the loop takes it. Once is
        // normally enough, and more is what keeps a loop that did not get it
        // from following the cursor with no button held: the application can
        // have retrieved it first, which the mod answers for by swallowing
        // it. The loop is checked again before every attempt, so at most one
        // release can outlive it, which is the one g_pendingRelease is for.
        for (int attempt = 0; attempt < kReleaseAttempts; attempt++) {
            if (!ResizeLoopRunning(*release)) {
                break;
            }
            PostResizeRelease(*release);
            Sleep(kReleaseRetryMs);
        }
    }
    g_modRefCount--;  // the last thing this thread does in the mod's image
    return 0;
}

// The thread owns its state and nothing waits for it, so a resize leaves no
// frame of the mod's on the stack of the window's thread. The reference it
// holds is what keeps the image around for as long as it runs.
static void StartResizeRelease(HWND root) {
    auto release = std::make_unique<ResizeRelease>(
        ResizeRelease{root, GetCurrentThreadId(), PhysicalButtonVk(true)});
    if (StartModThread(ResizeReleaseThread, release.get())) {
        release.release();
        g_pendingRelease = true;
    } else {
        // The loop has entered already. End it immediately if nobody can
        // watch for the physical right button.
        g_pendingRelease = PostResizeRelease(*release);
    }
}

// With the left button held for it instead, the loop has the button it wants
// and ends on its release, the way a move does: nothing to wait for or post.
bool StartResize(HWND root, POINT pt, MSG* msg, bool byLeft) {
    if (IsIconic(root) || IsZoomed(root)) {
        return false;
    }
    if (!(GetWindowLongPtrW(root, GWL_STYLE) & WS_THICKFRAME)) {
        return false;  // fixed-size window
    }
    RECT rc;
    if (!GetWindowRect(root, &rc)) {
        return false;
    }
    if (!(GetAsyncKeyState(PhysicalButtonVk(!byLeft)) & 0x8000)) {
        return false;  // released already; the loop would stick to the cursor
    }
    msg->message = WM_SYSCOMMAND;
    msg->wParam = SC_SIZE | ResizeEdgeForPoint(rc, pt);
    msg->lParam = MAKELPARAM(pt.x, pt.y);
    return true;
}

bool PrepareModifierDragInput(WPARAM kind) {
    ForceLeftButtonDown();
    if (GetKeyState(VK_LBUTTON) >= 0) {
        return false;
    }
    if (kind == kDragMove && g_settings.dragModifier == DragModifier::Alt) {
        HideAlt();
    }
    return true;
}

void BeginModifierDrag(HWND root, WPARAM kind, POINT pt) {
    if (kind == kDragResize) {
        StartResizeRelease(root);
    }
    if (g_uninitializing) {
        return;
    }
    if (kind == kDragMove && g_altHidden) {
        g_restoreAltAfterMove = true;
    }
    BeginDragSnap(root, kind == kDragMove ? kDragMove : kDragResize, pt);
    BeginDragFade(root, kind);
}

////////////////////////////////////////////////////////////////////////////////
// A click that may yet go to the application
//
// Alt + click means something in plenty of applications, so with Alt the
// press is held on to instead of starting a drag at once: the drag starts once
// the mouse moves, and a release before that hands the application the click
// after all. Win + click means nothing anywhere, so with Win the window is
// grabbed at once - unless the settings say otherwise.

bool ClickGoesToApp() {
    switch (g_settings.modifierClick) {
        case ModifierClick::App:
            return true;
        case ModifierClick::Window:
            return false;
        default:
            return g_settings.dragModifier == DragModifier::Alt;
    }
}

struct HeldPress {
    bool active;
    bool replayed;  // pressed again by the window for the shell's mouse hook
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
};
thread_local HeldPress g_heldPress[2];  // [0] = left, [1] = right

struct PressWatch {
    HWND root;
    POINT pt;
    WPARAM kind;
    int buttonVk;
};

// Waits for the mouse to move past the drag threshold, and asks for the drag
// then. A release first leaves the press to ReplayHeldPress.
DWORD WINAPI PressWatchThread(LPVOID param) {
    {
        std::unique_ptr<PressWatch> watch(static_cast<PressWatch*>(param));
        int cx = GetSystemMetrics(SM_CXDRAG);
        int cy = GetSystemMetrics(SM_CYDRAG);
        while (!g_uninitializing &&
               (GetAsyncKeyState(watch->buttonVk) & 0x8000)) {
            POINT pt;
            GetCursorPos(&pt);
            if (abs(pt.x - watch->pt.x) > cx || abs(pt.y - watch->pt.y) > cy) {
                RequestDrag(watch->root, watch->kind, watch->pt);
                break;
            }
            Sleep(kResizePollMs);
        }
    }
    g_modRefCount--;  // the last thing this thread does in the mod's image
    return 0;
}

bool HoldPress(HWND root, const MSG* msg, bool right, WPARAM kind) {
    auto* watch = new PressWatch{root, msg->pt, kind, PhysicalButtonVk(right)};
    if (!StartModThread(PressWatchThread, watch)) {
        delete watch;
        return false;
    }
    g_heldPress[right] = {true,
                          GetMessageExtraInfo() == (LPARAM)kReplayMarker,
                          msg->hwnd, msg->message, msg->wParam, msg->lParam};
    return true;
}

// The release comes before any drag did: the press goes to the application
// in its place, and the release is posted to follow it.
bool ReplayHeldPress(MSG* msg, bool right) {
    HeldPress press = g_heldPress[right];
    if (!press.active) {
        return false;
    }
    g_heldPress[right].active = false;

    if (press.replayed) {
        // It went through a hole in content that takes its input past the
        // queue (mouse.cpp), so posting it would miss the content. As input,
        // with the hole closed, it goes where the click was meant to.
        INPUT input[2]{};
        input[0].type = INPUT_MOUSE;
        input[0].mi.dwFlags =
            right ? MOUSEEVENTF_RIGHTDOWN : MOUSEEVENTF_LEFTDOWN;
        input[0].mi.dwExtraInfo = kInjectedMarker;
        input[1] = input[0];
        input[1].mi.dwFlags = right ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_LEFTUP;
        SendInput(ARRAYSIZE(input), input, sizeof(INPUT));
        msg->message = WM_NULL;
        return true;
    }

    bool nonClient = press.message == WM_NCLBUTTONDOWN ||
                     press.message == WM_NCLBUTTONDBLCLK ||
                     press.message == WM_NCRBUTTONDOWN ||
                     press.message == WM_NCRBUTTONDBLCLK;
    UINT up = nonClient ? (right ? WM_NCRBUTTONUP : WM_NCLBUTTONUP)
                        : (right ? WM_RBUTTONUP : WM_LBUTTONUP);
    WPARAM upParam = nonClient ? press.wParam
                               : press.wParam & ~(MK_LBUTTON | MK_RBUTTON);
    PostMessageW(press.hwnd, up, upParam, press.lParam);

    msg->hwnd = press.hwnd;
    msg->message = press.message;
    msg->wParam = press.wParam;
    msg->lParam = press.lParam;
    return true;
}

////////////////////////////////////////////////////////////////////////////////
// The requests, and the presses that make them

// Set while the requests to scale that are still waiting are taken out of
// the queue: the message hook sees them go, and leaves them be.
thread_local bool g_takingScaleSteps;

// A window draws itself somewhere else than on the thread that takes these -
// a browser in its own processes, a XAML app on its own thread - so taking
// one step after another keeps up while the drawing does not: a touchpad's
// stream of small turns would have the window lay itself out anew for every
// one, and its picture fall further and further behind the fingers. So the
// steps come no closer together than this, with what came in between added
// to the next one; the first of a turn goes at once.
constexpr DWORD kScaleStepMs = 40;
struct PendingScale {
    HWND root;
    int delta;
    UINT_PTR timer;  // a timer of the thread's, for the next step
};
thread_local PendingScale g_pendingScale;
thread_local DWORD g_lastScaleStep;

void CancelPendingScale() {
    if (g_pendingScale.timer) {
        KillTimer(nullptr, g_pendingScale.timer);
    }
    g_pendingScale = {};
}

void TakeScaleStep() {
    PendingScale step = g_pendingScale;
    CancelPendingScale();
    g_lastScaleStep = GetTickCount();
    if (step.root && step.delta && !g_uninitializing) {
        ScaleWindow(step.root, step.delta);
    }
}

// The timer has nothing of the mod's to call: its message is taken here,
// before the application gets it.
bool HandleScaleTimer(const MSG* msg) {
    if (msg->hwnd || !g_pendingScale.timer ||
        msg->wParam != g_pendingScale.timer) {
        return false;
    }
    TakeScaleStep();
    return true;
}

bool HandleDragRequest(MSG* msg) {
    HWND root = msg->hwnd;
    POINT pt{GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam)};

    if (msg->wParam == kDragUnfade) {
        EndDragFade(root);
        return false;  // ours, and there is nothing to dispatch
    }

    if (msg->wParam == kDragCover) {
        RestoreUncovered();
        return false;
    }
    if (msg->wParam == kDragUncover) {
        UncoverAndPress(root, msg);
        return false;
    }

    if (msg->wParam == kDragScale) {
        if (g_takingScaleSteps) {
            return true;  // left as it is, for the loop below to add up
        }
        // The wheel turns notch by notch, and a window slow to resize would
        // take them one at a time, long after the wheel has stopped: the
        // notches already waiting go into the same step.
        int delta = (int)msg->lParam;
        MSG next;
        g_takingScaleSteps = true;
        while (PeekMessageW(&next, root, g_msgDrag, g_msgDrag,
                            PM_NOREMOVE | PM_NOYIELD) &&
               next.wParam == kDragScale &&
               PeekMessageW(&next, root, g_msgDrag, g_msgDrag,
                            PM_REMOVE | PM_NOYIELD)) {
            delta += (int)next.lParam;
        }
        g_takingScaleSteps = false;
        if (g_pendingScale.root && g_pendingScale.root != root) {
            TakeScaleStep();  // another window's, which is not to wait
        }
        g_pendingScale.root = root;
        g_pendingScale.delta += delta;
        if (g_pendingScale.timer || g_uninitializing) {
            return false;
        }
        DWORD since = GetTickCount() - g_lastScaleStep;
        if (since < kScaleStepMs) {
            g_pendingScale.timer =
                SetTimer(nullptr, 0, kScaleStepMs - since, nullptr);
        }
        if (!g_pendingScale.timer) {
            TakeScaleStep();
        }
        return false;
    }

    if (msg->wParam == kDragAction) {
        auto action = (WindowAction)msg->lParam;
        return !g_uninitializing && TakeWindowAction(msg, action);
    }

    // Checked again here: the request came from another thread, possibly in
    // another process, so the window may no longer be what it was.
    if (g_uninitializing || !IsFrameWindow(root) || IsInMoveSizeLoop() ||
        !AreModifierDragHooksReady(GetCurrentThreadId())) {
        return false;
    }
    // Kept, because starting the drag is what overwrites it with the system
    // command the loop needs.
    WPARAM kind = msg->wParam;
    bool resize = kind == kDragResize || kind == kDragResizeLeft;
    bool started = resize ? StartResize(root, pt, msg, kind == kDragResizeLeft)
                          : StartMove(root, pt, msg);
    if (started && !TrackModifierDrag(root, kind, pt, msg)) {
        return false;
    }
    if (started) {
        // A held press is a drag after all, and the release is the loop's -
        // or, for a resize with the right button, the mod's to swallow.
        g_heldPress[kind == kDragResize].active = false;
        if (kind == kDragResize) {
            g_swallowButtonUp[1] = true;
        }
    }
    return started;
}

// Per-thread: a button-up to swallow because we swallowed its button-down.
thread_local bool g_swallowButtonUp[2];  // [0] = left, [1] = right

////////////////////////////////////////////////////////////////////////////////
// Spotting a double click, including on windows without CS_DBLCLKS

thread_local DWORD g_lastPressTick;
thread_local POINT g_lastPressPt;
thread_local HWND g_lastPressRoot;
static thread_local bool g_lastPressReleased;
static thread_local DWORD g_lastReleaseTick;
static thread_local WindowAction g_lastPressAction;
static thread_local DragModifier g_lastPressModifier;

void ResetModifierDoubleClick() {
    g_lastPressRoot = nullptr;
    g_lastPressReleased = false;
}

static bool IsInDoubleClickRectangle(POINT point) {
    return abs(point.x - g_lastPressPt.x) <= GetSystemMetrics(SM_CXDOUBLECLK) / 2 &&
           abs(point.y - g_lastPressPt.y) <= GetSystemMetrics(SM_CYDOUBLECLK) / 2;
}

static HWND ButtonWindowRoot(HWND hwnd) {
    HWND root = GetAncestor(hwnd, GA_ROOT);
    return root ? root : hwnd;
}

bool IsDoubleClickAt(HWND root, POINT pt, DWORD tick) {
    if (g_lastPressRoot && g_lastPressRoot == root &&
        tick - g_lastPressTick <= static_cast<DWORD>(DoubleClickTimeMs()) &&
        IsInDoubleClickRectangle(pt)) {
        ResetModifierDoubleClick();  // A third click starts over.
        return true;
    }
    g_lastPressPt = pt;
    g_lastPressRoot = root;
    g_lastPressTick = tick;
    return false;
}

void TrackModifierDoubleClickInput(const MSG* msg) {
    if (!g_lastPressRoot || GetMessageExtraInfo() == (LPARAM)kInjectedMarker) {
        return;
    }
    switch (msg->message) {
        case WM_LBUTTONUP:
        case WM_NCLBUTTONUP:
            if (!g_lastPressReleased) {
                g_lastPressReleased = ButtonWindowRoot(msg->hwnd) == g_lastPressRoot &&
                                     msg->time - g_lastPressTick <=
                                         static_cast<DWORD>(DoubleClickTimeMs()) &&
                                     IsInDoubleClickRectangle(msg->pt);
                if (g_lastPressReleased) {
                    g_lastReleaseTick = msg->time;
                } else {
                    ResetModifierDoubleClick();
                }
            }
            return;
        case WM_MOUSEMOVE:
        case WM_NCMOUSEMOVE:
            if (!g_lastPressReleased && !IsInDoubleClickRectangle(msg->pt)) {
                ResetModifierDoubleClick();
            }
            return;
        case WM_KEYUP:
        case WM_SYSKEYUP:
            if (g_lastPressModifier == DragModifier::Alt
                    ? (msg->wParam == VK_MENU || msg->wParam == VK_LMENU ||
                       msg->wParam == VK_RMENU)
                    : (msg->wParam == VK_LWIN || msg->wParam == VK_RWIN)) {
                ResetModifierDoubleClick();
            }
            return;
        case WM_MOUSEWHEEL:
        case WM_MOUSEHWHEEL:
            ResetModifierDoubleClick();
            return;
    }
    const UINT button = ButtonVkForMessage(msg->message, msg->wParam);
    if (button && button != VK_LBUTTON) {
        ResetModifierDoubleClick();
    }
}

bool HandleModifierButtonDown(const MSG* msg, bool right) {
    if (GetMessageExtraInfo() == (LPARAM)kInjectedMarker) {
        return false;  // a held click, handed back to the application
    }
    // A fresh press means a release we were still waiting to swallow is not
    // coming: a drag cancelled with Esc can leave the cursor outside the
    // window it started on, and the release then goes somewhere else. Same
    // for a resize whose loop never started, which leaves nothing to post
    // the release the flag below is waiting for.
    g_swallowButtonUp[right] = false;
    g_pendingRelease = false;
    g_heldPress[right].active = false;

    // A drag is already running on this thread: its loop pumps messages, so
    // presses during one arrive here too.
    if (g_uninitializing || IsInMoveSizeLoop() || !IsDragModifierDown()) {
        ResetModifierDoubleClick();
        return false;
    }

    const HWND root = ButtonWindowRoot(msg->hwnd);
    if (!IsFrameWindow(root) || !AreModifierDragHooksReady(GetCurrentThreadId())) {
        ResetModifierDoubleClick();
        return false;  // desktop, taskbar, menus... - normal click
    }

    bool byLeft = !right && IsLeftResizeDown();
    // Both keys are part of a resize with the left button, and either let go
    // of alone would be a tap of its own.
    bool usingWin = byLeft || g_settings.dragModifier == DragModifier::Win;
    bool usingAlt = byLeft || g_settings.dragModifier == DragModifier::Alt;

    // The first press may have started a native drag loop. It is a click
    // only once the matching release arrives without a drag or other input.
    const auto action = g_settings.doubleClickAction.load();
    const auto modifier = g_settings.dragModifier.load();
    if (!right && !byLeft && CanTakeActionUnderCursor(root, action)) {
        if (!g_lastPressReleased || g_lastPressAction != action ||
            g_lastPressModifier != modifier ||
            g_lastReleaseTick - g_lastPressTick > msg->time - g_lastPressTick) {
            ResetModifierDoubleClick();
        }
        if (IsDoubleClickAt(root, msg->pt, msg->time)) {
            ModLog(L"Double click on %p", root);
            ArmWinMask(usingWin, usingAlt);
            g_swallowButtonUp[0] = true;  // we took the press, so its release too
            RequestWindowAction(root, action);
            return true;
        }
        g_lastPressReleased = false;
        g_lastPressAction = action;
        g_lastPressModifier = modifier;
    } else {
        ResetModifierDoubleClick();
    }

    WPARAM kind = right ? kDragResize : byLeft ? kDragResizeLeft : kDragMove;
    if (!PrepareModifierDrag(root, kind)) {
        ResetModifierDoubleClick();
        return false;
    }
    ModLog(L"%s %p", kind == kDragMove ? L"Move" : L"Resize", root);

    if (ClickGoesToApp()) {
        // Swallowed for now, and handed back if the mouse doesn't move.
        if (HoldPress(root, msg, right, kind)) {
            ArmWinMask(usingWin, usingAlt);
            return true;
        }
        CancelPendingModifierDrag();
        ResetModifierDoubleClick();
        return false;
    }
    if (!RequestDrag(root, kind, msg->pt)) {
        CancelPendingModifierDrag();
        ResetModifierDoubleClick();
        return false;
    }
    ArmWinMask(usingWin, usingAlt);
    if (right) {
        // We consumed the right button-down, so swallow its matching up too:
        // the resize loop ends on the release the mod posts, not on the
        // physical right-up, which would otherwise reach the app.
        g_swallowButtonUp[1] = true;
    }
    // The loop consumes the physical left-up itself, so a drag with the left
    // button leaves nothing to swallow.
    return true;
}

bool HandleButtonUp(bool right) {
    if (!g_swallowButtonUp[right]) {
        return false;
    }
    g_swallowButtonUp[right] = false;
    return true;
}

bool HandleLeftButtonUp() {
    if (IsInMoveSizeLoop()) {
        // The loop is what this release is for, and what consumes it.
        g_pendingRelease = false;
        return false;
    }
    if (g_pendingRelease) {
        // The loop ended without it, so the application never saw the press
        // this would have released either.
        g_pendingRelease = false;
        return true;
    }
    return HandleButtonUp(false);
}
