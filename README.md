# DSN Windhawk Mods

**English** · [Русский](README.ru.md)

DSN Windhawk Mods is a collection of Windhawk mods for Windows. Each mod can be installed separately.

## Components

| Mod | Windhawk ID | Description |
| --- | --- | --- |
| [Explorer Item Pins](Explorer_Item_Pins/README.md) | `explorer-item-pins` | Pin files and folders in File Explorer and dialog boxes |
| [Windows Border Switch](Windows_Border_Switch/README.md) | `windows-border-switch` | Hide or recolor borders and adjust corner rounding for windows and system panels |
| [Cursor Scheme Extension](Cursor_Scheme_Extension/README.md) | `cursor-scheme-extension` | Extends the Windows cursor scheme to more system and app pointers, adds action indicators and lets you adjust smoothing and transparency |
| [Quick Link Menu](Quick_Link_Menu/README.md) | `quick-link-menu` | Customize the Win+X menu and add more commands (right-click the Start button) |
| [Refined Quick Settings, Sound & Separate Tray Icons](Refined_Quick_Settings_and_Sound/README.md) | `refined-quick-settings-and-sound` | Customize Quick Settings and the volume mixer, and reorder separate tray buttons for sound, Bluetooth and networks |
| [Modern Run Dialog UI](Modern_Run_Dialog_UI/README.md) | `modern-run-dialog-ui` | Replaces Run (Win + R) and the Run new task dialog in Task Manager, adding themes, history, suggestions, and custom commands |
| [Hyprland Windows](Hyprland_Windows/README.md) | `hyprland-windows` | Move and resize windows with mouse gestures, hide title bars, and switch virtual desktops |

## Development

### Verification

For original DSN mods, edit the English README in the mod directory and keep all
translations in sync. From the repository root, run
`node Tools/catalog-readme.mjs` to update the embedded Windhawk descriptions.
Add `--check` to verify them without writing files. See the [catalog tools](Tools/TOOLS.md)
for individual mods, preview links and tests.

## Credits and licenses

The [root MIT license](LICENSE) covers the original DSN mods.

- **GNU GPL v3** applies to Refined Quick Settings, Sound & Separate Tray Icons ([GPL-3.0-only](Refined_Quick_Settings_and_Sound/LICENSE)) and Hyprland Windows ([GPL-3.0](Hyprland_Windows/LICENSE)).
- Modern Run Dialog UI uses its [upstream MIT license](Modern_Run_Dialog_UI/LICENSE).
