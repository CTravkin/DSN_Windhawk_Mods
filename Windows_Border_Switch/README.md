# Windows Border Switch

**English** · [Русский](README.ru.md) · [DSN Windhawk Mods](../README.md)

Windows Border Switch customizes border colors and corner rounding for windows and shell panels in Windows 11.

## Features

| ![Dark theme comparison, with default borders on the left and hidden borders on the right](Assets/Screenshots/Dark_Border_Comparison.png) | ![Light theme comparison, with default borders on the left and hidden borders on the right](Assets/Screenshots/Light_Border_Comparison.png) |
| :---: | :---: |

| Setting | Controls |
| --- | --- |
| Active window | Border color and corner rounding for the focused window |
| Inactive windows | Border color and corners of unfocused windows |
| Dialogs | Border color and corners of classic Win32 dialogs, with or without focus |
| Taskbar | Top edge color and visibility |
| Task View | Virtual desktops strip |
| Start menu | The Start menu and its Phone Link panel |
| Search | The Windows Search panel |
| Notifications | The notification center, calendar, and notification banners on the desktop |
| Quick Settings | Quick Settings and the media controls above them |
| Keyboard layout | The outer border of the keyboard layout selector |
| Widgets | Border color and visibility of the Widgets board |
| App settings | Separate colors for active windows, inactive windows and dialogs, plus one corner preference for the app |
| Window title bars | Suppress the Windows accent color in the title bar area across apps |

The interface is available in English, Russian, Spanish, German, Brazilian Portuguese, and Simplified Chinese.

### Limitations

- Shell borders depend on the Windows build and Windows Web Experience Pack. After enabling or updating the mod, some panels may require restarting Windows Explorer or signing out and back in.
- The mod looks for existing panels at startup, then reacts to window and content events. Some panels may need to be reopened to receive focus. Content added later without a new event may keep its original appearance until the next opening.
- If the taskbar is already visible when the mod loads, its top edge may remain until Windows next lays out the taskbar, for example when a new app button appears.
- When a panel override is cleared, the mod restores the saved XAML value. If a later theme change leaves a stale color or shadow, reopen the panel or restart its host to recreate the theme resource reference.
- With **Disable accent color** enabled, apps that extend their content to the top edge keep a transparent system caption when they lose focus. Standard inactive title bars keep their Windows appearance.
- Hiding a panel border preserves its layout.
- Hiding a window border leaves its client area unchanged. Some apps may show a one-pixel step at the title bar.
- Apps running as administrator, including Windhawk, may retain their borders. Apps that draw their own frames control their appearance.

## Platforms

Requires Windows 11 x64 or ARM64 and [Windhawk](https://windhawk.net/).

### Compatibility

The following mods overlap with Windows Border Switch for application window borders:

- [Invisible Window Borders](https://windhawk.net/mods/invisible-borders) — also hides system-drawn window borders.
- [Windows 11 Accent Window Border](https://windhawk.net/mods/win11-accent-border) — sets window border colors, which can conflict with hiding those borders.

Use one mod per border or title bar. To control only shell panels, clear all three window colors, set their corners to **Windows-defined**, remove app rules and leave **Disable accent color** unchecked.

The following Styler mods customize shell panels. Their themes and custom rules may also change borders:

- [Windows 11 Start Menu Styler](https://windhawk.net/mods/windows-11-start-menu-styler) — styles the Start menu and Search panel ([styling guide](https://github.com/ramensoftware/windows-11-start-menu-styling-guide)).
- [Windows 11 Taskbar Styler](https://windhawk.net/mods/windows-11-taskbar-styler) — styles the taskbar, including its edge ([styling guide](https://github.com/ramensoftware/windows-11-taskbar-styling-guide)).
- [Windows 11 Notification Center Styler](https://windhawk.net/mods/windows-11-notification-center-styler) — styles notifications, the calendar, Quick Settings, and media controls ([styling guide](https://github.com/ramensoftware/windows-11-notification-center-styling-guide)).

Clear the corresponding panel color or radius if a Styler theme already manages it.

## Operations

### Installation

#### Windhawk catalog (recommended)

In Windhawk, open **Explore**, search for **Windows Border Switch**, open its page, and select **Install**.

[Mod page in the Windhawk catalog](https://windhawk.net/mods/windows-border-switch)

#### From source (manual)

1. Open Windhawk and choose **Create a New Mod**.
2. Replace the contents of `mod.wh.cpp` with the complete [mod source](Mod/windows-border-switch.wh.cpp).
3. Select **Compile Mod**, exit the editor, and check that **Windows Border Switch** is enabled on the Windhawk home page.

To update a local installation, open its editor, replace the source, and compile it again.

[Windhawk editing mode guide](https://github.com/ramensoftware/windhawk/wiki/Editing-mode-guidelines)

### Usage

Version 2.0 uses a new settings layout. Previous settings and exceptions are not imported. By default, the mod leaves the active border alone, disables title bar accents and hides inactive, dialog and panel borders. Corner preferences are unchanged.

- **Border color** accepts an empty field for Windows styling, `hide`, `accent` for the current Windows accent, or a color such as `#0078D4`. The leading `#` is optional.
- **Corner rounding** offers Windows defaults, square corners, a small radius or the standard rounded style. Windows can ignore rounding for snapped, maximized and custom windows.
- **System panels** accept a nonnegative integer radius in logical pixels, except for the taskbar and Widgets. Leave it empty for the original shape or enter `0` for square corners. Layers and shadows vary between Windows builds.
- **App settings** match an executable name such as `steam.exe`. Empty colors inherit their category. Use `default` to keep Windows styling. Dialogs have their own color regardless of focus. A corner override applies to all windows of the app. The title bar setting is global.

Clearing an override restores DWM defaults. Apps with custom styling may need to reopen their windows to restore it.
