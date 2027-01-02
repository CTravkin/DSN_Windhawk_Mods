# Quick Link Menu

**English** · [Русский](README.ru.md) · [DSN Windhawk Mods](../README.md)

Quick Link Menu lets you customize the native **Win+X** menu in Windows 11.
Open it with **Win+X** or, by default, by right-clicking Start.

## Features

![Windows 11 Win+X and four Quick Link Menu configurations, including the Development, Projects and Windhawk submenus](Assets/Previews/Comparison.png)

Add programs, files, folders, and URLs alongside Windows tools. Group commands in
submenus and choose a name, icon, position, and quick launch key for each one.
You can also open Win+X with a left click on Start and give the button an X-shaped icon.

### Menu sections

- **Settings** — Windows pages such as Display, Sound, VPN, and Windows Update.
- **Control Panel** — Device Manager, Network Connections, Power Options, and more.
- **Administration** — Services, Event Viewer, Registry Editor, and Terminal.
- **Basic commands** — Run, Task Manager, File Explorer, Search, Desktop, and power actions.

## System requirements

[Windhawk](https://windhawk.net/) and Windows 11 x64 or ARM64.
Settings are available in English, Russian, Spanish, German, Brazilian Portuguese,
and Simplified Chinese.

Win+X was tested on x64. ARM64 checks cover native builds and automated
command availability tests in GitHub Actions.

### Compatibility

Quick Link Menu requires the native Win+X menu. Mods that replace it are incompatible,
including [Windows 10 Win+X restorer on Win11 24H2](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/windows-10-winx-restorer.wh.cpp).

### Limitations

The Windows edition, installed components, hardware, and policies determine which
built-in commands are available. If a command is unavailable, its available
subcommands remain accessible. If the menu is empty, Windows shows the standard Win+X menu.

## Installation

### Windhawk catalog

In **Explore**, open
[Quick Link Menu](https://windhawk.net/mods/quick-link-menu) and select **Install**.

### From source

1. In Windhawk, select **Create a New Mod**.
2. Replace the contents of `mod.wh.cpp` with the complete [mod source](Mod/quick-link-menu.wh.cpp).
3. Select **Compile Mod** or press `Ctrl+B` with the Windhawk sidebar open.
   Exit the editor and check that the mod is enabled.

To update a local mod, replace its source and compile again.
[Windhawk editing mode guide](https://github.com/ramensoftware/windhawk/wiki/Editing-mode-guidelines)

## Usage

### Setup

Open **Windhawk → Quick Link Menu → Settings**. Section switches appear below
their descriptions. Command switches follow menu order.

File Explorer opens its configured start page. Search, Desktop, and the Documents
and Pictures shortcuts under File Explorer are hidden by default.

#### General settings

- **Open submenus** on hover (default), after a delay, on arrow hover, or on arrow click.
- **Quick launch keys** are off by default. **Visible only** covers open menus.
  **All commands** also opens closed submenus and focuses the match.
- **Run as administrator** is on by default. Hold **Shift** with a click,
  **Enter**, or a quick launch key.
- **Hide administrator commands** filters out built-in admin commands when
  credentials are required or elevation is blocked. Commands that only need
  UAC consent stay visible.
- **Command indication** shows a hand cursor over clickable commands.

If elevation is unavailable, commands run normally. Canceling UAC stops the launch.

#### Start button

Both settings are independent and off by default.

- **Open Win+X with a left click** swaps the mouse buttons on Start. Left-click
  to open Win+X and right-click to open the Start menu. **Win**, **Win+X**,
  touch, and pen input keep their usual behavior.
- **Start button icon** offers **Default**, **Cutouts**, and **Rotation**.
  Both custom shapes keep the Windows colors and animation. If the taskbar
  layout is unsupported, the original icon stays in place.

#### Special settings

- **Terminal as administrator** swaps the two commands, names, and keys without
  moving the submenu. Terminal (Admin) is hidden by default. **Shift** still works.
- **Power action** sets what happens when you click the power menu label.
  The Shut down and Restart switches also cover updates.

> [!WARNING]
> By default, clicking the power menu label shuts down Windows. Click the arrow
> to open the submenu, or set **Power action** to **None** to open it from the label too.

#### Customize commands

Select a command by its original path to rename it or change its icon.
Built-in labels follow the Windows display language.

- The first single `&` before a letter or digit sets the key. Use `&Tasks` for **T**
  or `&&` for a literal `&`.
- Without a marker, built-in commands keep their original shortcut, if any.

#### Additional commands

- **Path** is enough to add a program, script, shortcut, folder, document, URL,
  or protocol. Spaces and environment variables are supported.
- **Arguments** and **Working directory** are separate. Elevated `cmd.exe` may
  start in `%SystemRoot%\System32` instead of the specified folder.
- **Display name** comes from Windows, the app, File Explorer, or the web host.
  Fallbacks are the identifier, then the file name.
- **Identifier** links a command to placement rules. For a submenu without an
  action, set an identifier, leave the path blank, and add children.

Unplaced commands appear below a separator at the bottom in list order.
Unavailable custom commands stay in the menu.

#### Placement

Choose a command, its **Position**, and a **Related item**.

- **Before item** or **After item** places the command at the same level as the related item.
- **Start of submenu** or **End of submenu** places it before or after the
  existing children, creating the submenu if needed.
- **Default** keeps the current position.
- **Separator** adds a line before the command only if one is missing.

A command moves with its submenu. Each group follows rule order. If rules
conflict, the latest valid rule takes precedence. There is no fixed depth limit,
but submenus may overlap near the screen edge. The lists exclude the power menu
and its actions.

#### Icons

| Icon field | Result |
| --- | --- |
| Empty | Built-in icon or `auto` for additional commands |
| `auto` | Icon based on command type |
| `explorer` | File Explorer icon for the target |
| `none` | No icon |
| `Folder` or `E8B7` | Supported Segoe Fluent Icons name or hex code |
| `C:\Icons\Folder.png` | PNG or ICO file |
| `shell32.dll,3` | Icon from a DLL or EXE, with an optional index |

Separate light and dark theme icons with `|`, as in `Folder | explorer`
or `C:\Icons\Light.png | C:\Icons\Dark.png`.

<details>
<summary>Automatic icon selection</summary>

In `auto` mode, recognized Windows commands and Settings pages use their own
icons. Other icons depend on the command type.

- Programs, installers, consoles, and scripts.
- Submenus, folders, drives, and `.lnk` shortcuts.
- Web links, `.url` shortcuts, and other protocols.
- Windows Settings, MMC snap-ins, and Control Panel items.
- Documents, archives, images, audio, video, and other files.

While an icon source is unavailable, the automatic icon is used. Reopen the menu
after the icon loads. Network icon files and Explorer icons for network paths
use automatic icons. A local icon file still works for a network command.

</details>

#### Rules and limits

- Each list accepts up to 64 consecutive blank rows. A longer gap ends the list.
- Disabling a section preserves its settings. Later rules override earlier values
  for the same property. Blank names and **Default** positions preserve earlier assignments.
- Identifiers override built-in selections on either side of a rule.
  Rules with unknown identifiers are skipped.
- Matching ignores case and surrounding spaces. Only the first entry keeps
  a duplicate identifier. Later entries still work. Windhawk logs a warning.
- Disabled parents hide their children but can open paths to explicitly moved
  commands without running their own actions.

### Common tasks

- **Click the label** or press **Enter** to run a command or open a submenu with no action.
- **Click the arrow** or press **→** to open the submenu.
- A **quick launch key** runs a visible command or opens a submenu with no
  main action. If several commands share a key, press it again to cycle
  through them and **Enter** to run the selected command.

### Examples

#### Add Notepad to the File Explorer submenu

1. In **Additional commands**, enter `notepad` as the identifier, `notepad.exe`
   as the path, and `&Notepad` as the display name.
2. In **Placement**, enter `notepad` under **Additional command**. Choose
   **End of submenu** and select **File Explorer** as the related item.

Remove the rule to return Notepad to the bottom group. Remove the command
to take it off the menu.

## Development

### Verification

Win+X was tested on Windows 11 x64 with Windhawk 1.7.3. Earlier tests
covered 24H2 Home and Pro (`26100.4349`) and 26H2 (`26300.10075`).

From the repository root, use Node.js to verify the standalone source, including
the catalog text generated from this README, and test settings, defaults, and translations.

```powershell
node Quick_Link_Menu/Tools/package-mod.mjs --check
node --test Quick_Link_Menu/Tests/menu-settings.test.mjs
```
