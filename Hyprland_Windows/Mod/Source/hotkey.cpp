// The keyboard bindings act on the focused window.
#include "common.h"

thread_local std::bitset<256> g_takenWindowKeys;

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

    HWND target =
        msg->hwnd ? GetAncestor(msg->hwnd, GA_ROOT) : GetForegroundWindow();

    Hotkey titleBar = g_settings.hotkey;
    if (MatchesShortcut(titleBar, vk)) {
        Wh_Log(L"Hotkey: toggling %p", target);
        RequestFrameless(target, kActionToggle);
        return true;
    }

    if (g_uninitializing || IsMouseButtonVk(vk)) {
        return false;
    }
    WindowAction action = FindWindowShortcut(vk).action;
    if (action != WindowAction::None && CanTakeAction(target, action)) {
        Wh_Log(L"Shortcut key on %p", target);
        RequestWindowAction(target, action);
        g_takenWindowKeys.set(vk);
        return true;
    }
    return false;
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

    Hotkey titleBar = g_settings.hotkey;
    bool toggle = MatchesShortcut(titleBar, vk, true);
    WindowShortcut shortcut;
    if (!toggle && !IsMouseButtonVk(vk)) {
        shortcut = FindWindowShortcut(vk, true);
    }
    if (!toggle && shortcut.action == WindowAction::None) {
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
    Hotkey used = toggle ? titleBar : shortcut.hotkey;
    if (used.win || used.alt) {
        MaskModifierTap();
    }
    if (toggle) {
        Wh_Log(L"Hotkey: toggling %p (keyboard hook)", target);
        RequestFrameless(target, kActionToggle);
    } else if (CanTakeAction(target, shortcut.action)) {
        Wh_Log(L"Shortcut key on %p (keyboard hook)", target);
        RequestWindowAction(target, shortcut.action);
    }
    return true;
}
