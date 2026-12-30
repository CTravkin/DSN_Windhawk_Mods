# Hyprland Windows

**English** · [Русский](README.ru.md)

Hyprland Windows brings [Hyprland](https://hypr.land/)-style window controls to Windows. Hold **Win** and use the mouse to move, resize, maximize or close a window.

This edition is based on [HiWord9's original mod](https://github.com/HiWord9/hyprland-windows).

## Features

![Hyprland Windows in action](Assets/Previews/Demo.gif)

- Move and resize windows from anywhere inside them. Windows still snap to screen edges and offer snap layouts in Windows 11.
- Hide system title bars, keep exceptions for individual apps, and change border colors as focus moves.
- Cycle through virtual desktops with open windows and skip empty ones.

## System requirements

Windows 10 or 11 and [Windhawk](https://windhawk.net/).

### Compatibility

* [AltDrag](https://windhawk.net/mods/alt-drag) moves and resizes windows with
  a key and the mouse as well, and
  [Slick Window Arrangement](https://windhawk.net/mods/slick-window-arrangement)
  snaps windows while they are dragged. Running either of them alongside this
  mod, two mods act on the same drag: use one of them at a time — or, with
  Slick Window Arrangement, turn this mod's magnetic edges off.

### Limitations

* Apps that draw their own title bar instead of using the system one (Chrome,
  Electron apps, VS Code, Office) are not affected by the hotkey.
* A window with a classic menu bar (File, Edit, …) can't keep that menu where it
  is once the title bar is gone, so by default it is hidden along with it and
  stays reachable from the keyboard: letting go of `Alt`, or `F10`, brings it
  up over the window until you are done with it. The settings offer the other
  choices.
* Win+Tab switches desktops through a part of Windows that Microsoft doesn't
  publish. It is known for Windows 10 and for Windows 11 from 22H2 on; on a
  build the mod doesn't recognize, Win+Tab stays Task View.
* File Explorer scrolls with two fingers on a touchpad its own way, which the
  mod has no say in: there, Win + two fingers scroll as they always do, and
  the mouse wheel is what scales the window.
* The hotkey, and a window shortcut that is a key, are taken everywhere: a
  program that uses the same keys for something of its own doesn't get them
  while the mod is on. Pick other keys in the settings if one does.

## Installation

### Windhawk catalog

In **Explore**, open [Hyprland Windows](https://windhawk.net/mods/hyprland-windows) and select **Install**.

### From source

Use the [source in this repository](Mod/hyprland-windows.wh.cpp) or download `hyprland-windows.wh.cpp` from [HiWord9’s releases](https://github.com/HiWord9/hyprland-windows/releases).

Choose **Create a New Mod** in Windhawk. Replace the editor contents with the entire file, compile it with **Ctrl+B** and enable the mod.

## Usage

### Setup

Everything is configurable in the settings — the hotkey, the modifier key, the
translucency, the magnet, the border, and how much of the frame goes away with
the title bar.

Title bars can also go away on their own: with hiding by default turned on,
every new window opens without one, except the programs on a list of
exceptions (Paint and the Snipping Tool to begin with).

Give windows a border color — your own, or `accent` to follow the Windows
accent color — and it fades from one color to the other as focus moves, the
way a Hyprland border does. That goes for every window with a frame, or only
for the ones whose title bar is hidden, whichever the settings say.

### Common tasks

* **Win + left mouse button** — drag a window from anywhere on it, not just by
  its title bar.
* **Win + right mouse button** — resize a window from anywhere on it, from
  whichever corner is closest to the cursor. With a setting turned on,
  **Win + Alt + left mouse button** does the same, which a touchpad can hold
  through a drag.
* **Win + mouse wheel** — make a window larger or smaller, around its center or
  the cursor; two fingers on a touchpad do it too.
* **Win + double click** — maximize a window, or restore it. The title bar is
  gone, so the double click that used to be on it now works anywhere on the
  window; the settings offer other things for it to do.
* **Win + middle click** — close the window under the cursor. The button, the
  modifiers and the action are all settings; it can be a key instead, such as
  Win+Q — even one Windows already uses, like Win+W.
* **Ctrl+Alt+H** — hide the focused window's title bar; press it again to bring
  the title bar back.
* **Win+Tab** — go to the next virtual desktop that has windows on it, at once;
  Win+Shift+Tab goes back. With no other one that has windows, it goes to an
  empty desktop - a new one, if there is no other desktop at all, which stays
  like one made with Win+Ctrl+D. Task View moves to Win+Ctrl+Tab.

Moving and resizing feel like the real thing: windows still snap to the screen
edges, dragging one to the top still offers the Windows 11 snap layouts, and
`Esc` cancels a drag in progress. A window you are dragging fades to slightly
translucent while you hold it, the way a Hyprland window does. Hold `Ctrl` as
well and its edges turn magnetic: bring one close to another window or to the
edge of the screen and it lines up with it. Hold `Shift` while resizing to
keep the window's proportions.

## Development

### Requirements

PowerShell 7 to run the commands below and Python 3.10 or later for [the bundler](Tools/bundle.py). The checks also require the Clang compiler bundled with Windhawk under `C:\Program Files\Windhawk`.

### Build

Run these commands from the mod directory. [build.ps1](build.ps1) assembles [Mod/Source](Mod/Source/) into `build\hyprland-windows.wh.cpp`. Windhawk compiles that file when installing the mod.

```powershell
pwsh -NoProfile -File .\build.ps1 -Bundle
```

To refresh the installable source, run `python Tools/bundle.py --out-dir Mod`.

<details>
<summary>Source files and build options</summary>

| path | what it is |
| --- | --- |
| `Mod/Source/metadata.wh` | the Windhawk header: `@id`, `@name`, the mod's own readme and its settings |
| `Mod/Source/common.h` | shared headers, the settings, and everything that crosses a file boundary |
| `Mod/Source/settings.cpp` | reading and parsing the settings |
| `Mod/Source/window_info.cpp` | which windows the mod may touch, plus window metrics |
| `Mod/Source/frame_geometry.cpp` | non-client layout of a window with a hidden title bar |
| `Mod/Source/decorations.cpp` | border color (and the fade between the two of them) and corner preference |
| `Mod/Source/titlebar.cpp` | hiding/restoring a title bar and the per-window bookkeeping |
| `Mod/Source/hotkey.cpp` | the key bindings: the title-bar hotkey, and the window shortcut when it is a key |
| `Mod/Source/keyboard.cpp` | the mod's keyboard thread: keeping the Start menu shut after a `Win` + gesture, and the key bindings ahead of Windows' own shortcuts |
| `Mod/Source/mouse.cpp` | the low-level mouse hook on that thread: presses over WinUI and XAML content, the mouse wheel, and two fingers on a touchpad |
| `Mod/Source/desktops.cpp` | `Win`+`Tab` through the virtual desktops |
| `Mod/Source/drag.cpp` | `Win` + mouse move and resize |
| `Mod/Source/drag_fade.cpp` | fading a window to translucent while it is dragged |
| `Mod/Source/actions.cpp` | mouse gestures with the modifier held, and what they do |
| `Mod/Source/snap.cpp` | magnetic edges while dragging, and the aspect ratio while resizing |
| `Mod/Source/hooks.cpp` | the hooked APIs (messages, window creation) |
| `Mod/Source/mod.cpp` | the Windhawk lifecycle entry points |
| `Tools/bundle.py` | assembles all of the above into `build/hyprland-windows.wh.cpp` |

Every module includes only `Mod/Source/common.h`, so each one is a valid translation
unit on its own — `.\build.ps1 -Check` compiles each file separately to prove
it. `build/` is generated and not committed.

```powershell
python Tools\bundle.py          # -> build\hyprland-windows.wh.cpp
```

```powershell
pwsh -NoProfile -File .\build.ps1            # bundle + harness
pwsh -NoProfile -File .\build.ps1 -Bundle    # only build\hyprland-windows.wh.cpp
pwsh -NoProfile -File .\build.ps1 -Harness   # bundle + test\harness.exe
pwsh -NoProfile -File .\build.ps1 -Check     # syntax-check every Mod\Source\*.cpp on its own
pwsh -NoProfile -File .\build.ps1 -Shell     # bundle + test\desktops_in_shell.exe/.dll
```

</details>

### Verification

Check the individual modules and build the test harness from [Tests](Tests/).

```powershell
pwsh -NoProfile -File .\build.ps1 -Check -Harness
```

`test\harness.exe` includes the *bundled* mod (with Windhawk's editing stubs),
so the bundler is covered too, and drives it against real windows on the
desktop: non-client geometry, hit testing, maximize/restore, the unload path,
screenshots into `test\out\`, and the move/resize loops with injected mouse
input.

> [!WARNING]
> The full harness moves the mouse. The shell tests load code into Explorer, send keystrokes and switch desktops. Run them in an isolated Windows session.

<details>
<summary>Harness options and shell tests</summary>

```powershell
.\test\harness.exe                 # everything (moves the mouse for a few seconds)
.\test\harness.exe --no-input      # skip the mouse-input tests
.\test\harness.exe --dpi-unaware   # run as a DPI-unaware process
.\test\harness.exe --desktops      # only the Win+Tab tests
.\test\harness.exe --new-desktop   # also make a desktop, and take it away again
```

What Win+Tab does is decided by the shell as much as by the mod, and a
harness is not the shell. `test\desktops_in_shell.exe` loads the bundled mod
into Explorer itself and presses the keys, counting how the desktops change —
or, with `--mod`, presses them for the copy Windhawk has compiled. It switches
the desktops of whoever runs it; run it elevated for the keys to reach elevated
windows as well.

```powershell
pwsh -NoProfile -File .\build.ps1 -Shell
.\test\desktops_in_shell.exe burst 12 110   # Tab again and again, Win held
.\test\desktops_in_shell.exe taps 10 400    # Win+Tab again and again
.\test\desktops_in_shell.exe type 6         # keys typed right after a switch
```

The other `Tests\*_probe.cpp` files are standalone experiments that document
platform behaviour the mod relies on.

</details>

## Credits and licenses

Hyprland Windows is distributed under [GPL-3.0](LICENSE).
