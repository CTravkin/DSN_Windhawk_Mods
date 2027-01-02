# Refined Quick Settings, Sound & Separate Tray Icons

**English** · [Русский](README.ru.md)

Refined Quick Settings, Sound & Separate Tray Icons adds shortcuts to Windows 11 Quick Settings, combines audio devices and the volume mixer in Sound, and lets you rearrange the tray buttons.

This edition is based on [HeyOkay's original mod](https://github.com/HeyOkay/Refined-Quick-Settings-and-Sound).

## Features

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="Assets/Previews/Dark_Preview.webp">
  <source media="(prefers-color-scheme: light)" srcset="Assets/Previews/Light_Preview.webp">
  <img alt="Quick Settings and Sound panels with the volume mixer in use" src="Assets/Previews/Dark_Preview.gif">
</picture>

The mod uses the native Windows panels and taskbar. It keeps system themes and Acrylic effects and restores the original layout when disabled.

The interface is available in English, Russian, Spanish, German, Brazilian Portuguese and Simplified Chinese.

### Quick Settings

- Choose up to four **Additional shortcuts** to the right of **Settings**. Empty slots and duplicates are skipped. **Display settings** appears here automatically when the brightness row has no Display button.
- **Display brightness** uses the Windows slider in the default **Auto** mode and falls back to DDC/CI on compatible monitors with DDC/CI enabled. **Disable** hides the brightness row.
- The mod places Night light and Display settings beside the brightness slider. If the native slider cannot be moved, Windows keeps its original row. Night light uses the native quick action when available and opens Night light settings otherwise.
- On devices with a battery, the battery button moves into the **Settings** row.
- For an external HDR monitor, the added slider adjusts Windows SDR-content brightness (80–480 nits). The built-in display still uses its native slider when available.
- **Hide the media widget** hides the playback card above Quick Settings by default. Playback continues.
- **Rows of tiles** sets 1–4 rows per page with Windows pagination. The default is three. If the mod cannot recognize the tile grid layout, Windows uses its default row count.
- **Tile shape** rounds the outer edges of Quick Settings tiles in **Pills** mode, the default.

### Sound

- The "Sound output" page is now simply "Sound".
- Change the output and input devices and the spatial sound provider from dropdown lists.
- Sound loads devices as it opens. The per-app mixer starts collapsed on each ShellHost UI thread and loads app controls when expanded. It remembers its state on subsequent openings.
- **Microphone volume** defaults to **Auto**. It adds a volume slider above system volume when the selected microphone has an adjustable level. The button on the left mutes and unmutes the microphone without changing its level.
- **Microphone settings shortcut** shows the volume percentage by default. **Device settings** replaces it with a button for the selected microphone's Windows settings.
- **Sound settings shortcut** puts the Windows Sound settings button beside system volume by default. **None (Percentage)** shows the volume percentage. **Device settings** opens the selected output device's settings. Both modes move the Sound settings button to the header.
- **Spatial sound** controls whether the spatial audio menu appears. It is on by default.
- **Sound field shape** rounds the closed output, input and spatial sound selectors in **Pills** mode, the default.
- Volume sliders show the new value in compact native Windows tooltips when dragged or scrolled. The default wheel step is 2 percentage points.
- Press a volume number to set that slider to 100. The app icon mutes or restores the app.
- **Hide from the volume mixer** takes app names or executable names, one per row. Hidden apps keep playing audio.

### Taskbar

- **Separate tray buttons** is on by default. Open Sound, Bluetooth devices, available networks or Quick Settings with one click. The active button stays highlighted. Click it again to close the panel. On battery-powered devices the battery button opens power settings.
- Drag a button to change its position. Release to save the order or press Esc to cancel. [Watch the demo](<https://raw.githubusercontent.com/HeyOkay/Refined-Quick-Settings-and-Sound/13516af7b00855636c557588c6e9bc390cb97b20/docs/assets/preview-1.0.0-hq.webp>).
- **Quick access to Sound** opens Sound with a click on the taskbar volume icon.
- **Middle-click to mute** toggles sound from the volume icon and preserves the volume level. On by default.
- **More sound settings** in the volume icon menu opens the classic Sound Control Panel.
- **Device Manager** is available in the network and battery icon menus.
- **Alternative icons** includes the animated volume and wired network icons from the original mod. Ethernet uses its Windows icon by default. Each location has its own switch. Switching one off uses the Windows icon there. The mod also picks up existing volume and network icons on secondary taskbars when it can discover their controls.

## System requirements

Requires Windows 11 24H2 or later and [Windhawk](https://windhawk.net/). The mod builds for x64 and ARM64. ARM64 runtime behavior is untested, and Windows controls the tile row count there.

### Limitations

Keep **Separate System Tray Icons** disabled while using separate buttons. Both mods replace the same group of tray icons.
When the native pointer handler is unavailable, slider tooltips use the standard Windows hover delay.

## Installation

[HeyOkay’s catalog release](https://windhawk.net/mods/refined-quick-settings-and-sound) and this build use the same 1.0.0 code. To install the local build, follow the steps below.

1. Open [the standalone source](Mod/refined-quick-settings-and-sound.wh.cpp).
2. Disable the catalog version and any mods or styles that change the same controls.
3. In Windhawk, choose **Create a New Mod** and replace the contents of `mod.wh.cpp` with the standalone source. Select **Compile Mod**, exit the editor and check that the mod is enabled.
4. If the panels do not update, close and reopen them. If needed, restart ShellHost and check the Windhawk log.

## Usage

Open Quick Settings with Win+A and Sound with Win+Ctrl+V. When **Quick access to Sound** is enabled, the taskbar volume icon opens Sound as well. Adjust the mod's options on its **Settings** tab in Windhawk.

### Updates and removal

Version 1.0.0 ignores the first shortcut from 0.9.13. Slots 2–5 become slots 1–4. Display settings now appears automatically if the brightness row has no Display button. Turn off **Separate tray buttons** to restore the Windows group.
When updating from catalog version 0.1.154, enter the hidden-app list again under **Sound**. Its setting moved to a new key.

## Development

### Requirements

Run from this mod directory with Python 3 on `PATH` and Windhawk installed. `Build-Mod.ps1` uses `C:/Program Files/Windhawk/Compiler` and Engine 1.7.3.

### Build

```powershell
.\Tools\Build-Mod.ps1
```

`Build-Mod.ps1` first runs `package_mod.py`, which assembles the standalone source in `Mod/` from `Mod/Source/`. The x64 DLL goes to `Builds/Refined_Quick_Settings_and_Sound/` at the repository root. Use `Build-Mod.ps1 -Local` to build for the Windhawk editor's `local@` mod ID.

### Verification

```powershell
.\Tests\Test-Model.ps1
.\Tests\Test-Brightness.ps1
.\Tests\Test-Tooltips.ps1
.\Tests\Test-Exit.ps1
.\Tests\Test-VolumeNotifications.ps1
```

The tests cover tray button ordering and transitions, media widget restoration, model and binding behavior, HDR conversion and backend selection, native tooltip cleanup, navigation teardown, and audio and registry notifications. The XAML tests run in an isolated process without opening a shell panel. Use `Tools/Measure-PanelOpen.ps1` to measure panel opening time.

See the [preview recording guide](Preview.ru.md) to reproduce the demo.

## Credits and licenses

The mod is [GPL-3.0-only](LICENSE). The UI-thread dispatch technique follows m417z's Notification Center Styler (GPL-3.0). The hidden-apps parser is adapted from Sound Output Direct and Taller (GPL-3.0-only). The `sliders-horizontal` and `ethernet-port` icons are from [Lucide](Mod/LUCIDE-LICENSE.txt) (ISC). See the [third-party notices](THIRD-PARTY-NOTICES.md) for details.
