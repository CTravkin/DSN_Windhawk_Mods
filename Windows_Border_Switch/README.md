# Windows Border Switch

**English** · [Русский](README.ru.md) · [DSN Windhawk Mods](../README.md)

Windows Border Switch changes border colors and corner rounding for active windows, inactive windows, and dialogs in Windows 11. It also controls borders on the taskbar, Task View, the Start menu, Search, notifications, Quick Settings, the keyboard layout switcher, and Widgets.

## Features

![Windows, the keyboard layout switcher, and the Phone Link panel with default borders on the left and custom border colors and corners on the right. The active window on the right has no border or title bar accent.](Assets/Screenshots/Border_Comparison.png)

- **Window borders.** Borders can be hidden or recolored separately for each window category. Classic dialogs keep their own settings even when they lose focus.
- **System panel borders.** The mod changes the top edge of the taskbar and the border around the virtual desktops strip in Task View. Start menu settings also apply to the Phone Link panel. Notification settings cover the calendar and banners. The media panel shares its border settings with Quick Settings.
- **Border colors.** Use a custom RGB color or the Windows accent color. Borders that use the accent color update automatically when it changes.
- **Corner rounding.** Each window category can use a different Windows corner style. Most system panels accept a radius in pixels.
- **App settings.** Individual apps can have their own border colors and corner styles.
- **Window title bars.** The accent color can be turned off for title bars independently of window borders.
- **Interface languages.** English, Russian, Spanish, German, Brazilian Portuguese, and Simplified Chinese.

The mod uses built-in Windows features to style app windows and changes the properties of existing UI elements on system panels.

It responds to window and panel events without drawing extra borders over the interface or continuously polling windows.

## System requirements

Requires Windows 11 x64 or ARM64 and [Windhawk](https://windhawk.net/).

### Compatibility

Mods that change the same property can override each other. For example, one mod can control the border color while another sets the corner radius.

<details>
<summary>Mods that control the same properties</summary>

**Window borders and corners**

- [Invisible Window Borders](https://windhawk.net/mods/invisible-borders) hides window borders. [Windows 11 Accent Window Border](https://windhawk.net/mods/win11-accent-border) keeps the accent color on the border only.
- [Window Border Customizer](https://windhawk.net/mods/window-border-customizer) sets border color and opacity separately for normal windows, maximized windows, classic context menus, and tooltips.
- [Hyprland Windows](https://windhawk.net/mods/hyprland-windows) combines border and corner settings with window management. [Round Everything Interface](https://windhawk.net/mods/round-everything) sets a common border color and corner radius for windows and also styles the screen edges and taskbar.
- [Custom Window Corner Radius](https://windhawk.net/mods/custom-corner-radius) sets an arbitrary radius in DWM. Windows Border Switch uses the corner styles provided by Windows.

**Window title bars**

[Windows 11 Custom Title Bar Colours](https://windhawk.net/mods/win11-custom-title-bar-colours) and [Auto Custom Titlebar Colors](https://windhawk.net/mods/auto-custom-titlebar-colors) set active and inactive title bar colors. The latter also follows theme changes. Leave **Disable accent color** off when using these settings.

**System panels**

To use Windows Border Switch for system panels only, leave the border color blank and set corner rounding to **Windows-defined** for all three window categories. Remove any app rules and leave **Disable accent color** off.

- [Sharp & Flush](https://windhawk.net/mods/sharp-and-flush) squares panel corners and removes gaps between panels and the taskbar.
- [Windows 11 Start Menu Styler](https://windhawk.net/mods/windows-11-start-menu-styler) — styles the Start menu and Search panel ([styling guide](https://github.com/ramensoftware/windows-11-start-menu-styling-guide)).
- [Windows 11 Taskbar Styler](https://windhawk.net/mods/windows-11-taskbar-styler) — styles the taskbar, including its edge ([styling guide](https://github.com/ramensoftware/windows-11-taskbar-styling-guide)).
- [Windows 11 Notification Center Styler](https://windhawk.net/mods/windows-11-notification-center-styler) — styles notifications, the calendar, Quick Settings, and media controls ([styling guide](https://github.com/ramensoftware/windows-11-notification-center-styling-guide)).

If a Styler theme already sets the border color or corner radius of a panel, leave the corresponding field blank.

</details>

### Limitations

- Apps that draw their own window frames may ignore some or all border and title bar settings.
- Border and title bar settings may have no effect on apps running as administrator, including Windhawk.
- Windows may ignore corner preferences for maximized or snapped windows and windows with custom frames.
- Hiding a border leaves the size of the window and its content unchanged. Some apps may still show a one-pixel line or step along the edge.
- The available styling options for system panels depend on the Windows build and the version of the Windows Web Experience Pack.
- Some changes may require reopening a panel or restarting an app or Windows Explorer. In some cases, you may need to sign out and back in.

## Installation

### Windhawk catalog

In Windhawk, open **Explore**, search for **Windows Border Switch**, open its page, and select **Install**.

[Mod page in the Windhawk catalog](https://windhawk.net/mods/windows-border-switch)

### From source

1. Open Windhawk and choose **Create a New Mod**.
2. Replace the contents of `mod.wh.cpp` with the complete [mod source](Mod/windows-border-switch.wh.cpp).
3. Select **Compile Mod**, exit the editor, and check that **Windows Border Switch** is enabled on the Windhawk home page.

To update a local installation, open its editor, replace the source, and compile it again.

[Windhawk editing mode guide](https://github.com/ramensoftware/windhawk/wiki/Editing-mode-guidelines)

## Usage

### Setup

By default, the mod keeps the active window’s original border, hides borders on inactive windows, dialogs, and system panels, and turns off the accent color on title bars. Corner rounding stays unchanged.

#### Border color

| Value | Result |
| --- | --- |
| Blank | Keep the original appearance |
| `hide` | Hide the border |
| `accent` | Use the Windows accent color |
| `#RRGGBB` | Use a custom color, for example `#0078D4` |

The leading `#` is optional.

#### Window corner rounding

| Setting | Result |
| --- | --- |
| Windows-defined | Windows chooses the corner style for each window |
| Off | Square corners |
| Small radius | Less rounding than on a standard Windows 11 window |
| Standard radius | The usual rounded corners of a Windows 11 window |

#### System panel corner rounding

The radius is a nonnegative integer in logical pixels. Leave it blank to keep the original corners or enter `0` for square corners. Example radii are `4` for small, `8` for standard, and `16` for large.

Only border color and visibility can be changed for the taskbar and Widgets.

#### App settings

Enter the executable name in **Process**, for example `steam.exe`. Each app can have separate border colors for active windows, inactive windows, and dialogs.

Rules match the process that owns the window. Some UWP windows belong to `ApplicationFrameHost.exe`, so a rule for the app’s own executable may have no effect.

A blank color field inherits the general setting for that window category. Use `default` to keep the Windows border even if the general setting hides it or specifies a different color.

The selected corner style applies to all windows of the app. Choose **General settings** to use the corner style set for each window category.

#### Window title bars

**Disable accent color** keeps the usual title bar color even when the accent color for title bars is enabled in Windows personalization settings. This setting applies to all apps.

### Updates and removal

Version 2.0 introduced a new settings layout. Settings and exceptions from version 1.x do not carry over.
