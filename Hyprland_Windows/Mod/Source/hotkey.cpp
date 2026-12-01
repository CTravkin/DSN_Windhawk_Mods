// The keyboard bindings act on the focused window.
#include "common.h"

thread_local std::bitset<256> g_takenWindowKeys;

static WindowShortcut FindKeyboardWindowShortcut(UINT vk, bool now) {
    if (IsMouseButtonVk(vk)) {
        return {};
    }
    Hotkey titleBar = g_settings.hotkey;
    if (MatchesShortcut(titleBar, vk, now)) {
        return {titleBar, WindowAction::ToggleTitleBar};
    }
    return FindWindowShortcut(vk, now);
}

bool HandleHotkey(const MSG* msg) {
    UINT vk = (UINT)msg->wParam;
    if (vk >= g_takenWindowKeys.size()) {
        return false;
    }
    if (msg->message == WM_KEYUP || msg->message == WM_SYSKEYUP) {
        bool taken = g_takenWindowKeys.test(vk);
        g_takenWindowKeys.reset(vk);
        return taken;
    }
    if (msg->lParam & (1 << 30)) {
        return g_takenWindowKeys.test(vk);  // auto-repeat
    }
    g_takenWindowKeys.reset(vk);
    if (g_uninitializing) {
        return false;
    }
    const WindowShortcut shortcut = FindKeyboardWindowShortcut(vk, false);
    HWND target = GetAncestor(msg->hwnd ? msg->hwnd : GetForegroundWindow(), GA_ROOT);
    if (!CanTakeAction(target, shortcut.action)) {
        return false;
    }

    ModLog(L"Shortcut key on %p", target);
    ArmWinMask(shortcut.hotkey.win, shortcut.hotkey.alt);
    g_takenWindowKeys.set(vk);
    RequestWindowAction(target, shortcut.action);
    return true;
}

////////////////////////////////////////////////////////////////////////////////
// The same bindings, before Windows sees them
//
// Windows takes the keys of its own shortcuts - Win+W, Win+E... - before any
// window gets them, so a binding on one of those never reaches HandleHotkey.
// The keyboard thread's hook (keyboard.cpp) sees every key first and hands
// it here. A key it takes never reaches a window, so nothing is done
// twice, and HandleHotkey keeps working where there is no such hook.

// Tracks repeats and releases of consumed presses on the server thread.
std::bitset<256> g_takenKeys;

// Returns true if the key is to be swallowed.
bool HandleBindingKey(UINT vk, bool down) {
    if (vk >= g_takenKeys.size()) {
        return false;
    }
    if (!down) {
        bool taken = g_takenKeys.test(vk);
        g_takenKeys.reset(vk);
        return taken;
    }
    if (g_takenKeys.test(vk)) {
        return true;  // auto-repeat of a key that was taken
    }

    const WindowShortcut shortcut = FindKeyboardWindowShortcut(vk, true);
    if (g_uninitializing || shortcut.action == WindowAction::None) {
        return false;
    }
    // Taken even with nothing to act on - the desktop, the taskbar: a binding
    // is the user's, and Windows' own shortcut on the same keys doesn't come
    // back just because no window is in front.
    HWND target = GetAncestor(GetForegroundWindow(), GA_ROOT);
    g_takenKeys.set(vk);
    // Win or Alt would otherwise count as tapped on their own when they come
    // up, the key between them having been taken: Start would open, or the
    // window's menu.
    if (shortcut.hotkey.win || shortcut.hotkey.alt) {
        MaskModifierTap();
    }
    if (CanTakeAction(target, shortcut.action)) {
        ModLog(L"Shortcut key on %p (keyboard hook)", target);
        RequestWindowAction(target, shortcut.action);
    }
    return true;
}
