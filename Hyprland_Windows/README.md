# Hyprland Windows

**English** · [Русский](README.ru.md)

Window handling the way [Hyprland](https://hypr.land/) does it, on Windows.

This edition is based on [HiWord9's original mod](https://github.com/HiWord9/hyprland-windows).

![Hyprland Windows in action](Assets/Previews/Demo.gif)

## Features

* **Win + left mouse button** — drag a window from anywhere on it, not just by
  its title bar.
* **Win + right mouse button** — resize a window from anywhere on it, from
  whichever corner is closest to the cursor. With a setting turned on,
  **Win + Alt + left mouse button** does the same, which a touchpad can hold
  through a drag.
* **Win + mouse wheel** — scale a resizable window around its center or the
  cursor. Two-finger scrolling works on a touchpad.
* **Win + double click** — maximize a window, or restore it. The title bar is
  gone, so the double click that used to be on it now works anywhere on the
  window; the settings offer other things for it to do.
* **Win + middle click** — close the window under the cursor by default. Enable
  **Use additional shortcuts** to assign several key or mouse combinations to
  different actions, including minimize. The first matching entry takes
  priority. An empty list disables the window shortcuts while the list is in use.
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

Enable **Use translucency and magnetic edges on the title bar** to apply the
same settings when moving a window by its title bar.

Hide title bars automatically for all eligible windows or for selected apps.
Both app lists accept up to 256 entries by executable name or full path and
skip blank rows. Exclusions take priority. Paint and the Snipping Tool are
excluded by default. Restoring a
title bar with a shortcut keeps it visible for that window.

Turn on **Drag from the top edge** to move a window with a hidden title bar
without a modifier. With both top-edge options on, the window resizes from
the upper half of the system resize strip and moves from the adjustable
strip below it. Right-click opens the system menu and double-click maximizes
or restores the window by default. Both actions can be configured below the
switch, along with using the same translucency and magnetic edge settings.

**Show window buttons on hover** reveals the system icons in the upper-right
corner of a window with a hidden title bar, including inactive windows. The
panel stays hidden if the app keeps its own drag area or title-bar buttons.
Unavailable buttons are omitted and the remaining buttons align to the right.
The reveal area starts at the top and right edges and can be sized separately
from the buttons. The fade-in and fade-out times are adjustable.

Give windows a border color — your own, or `accent` to follow the Windows
accent color — and it fades from one color to the other as focus moves, the
way a Hyprland border does. That goes for every window with a frame, or only
for the ones whose title bar is hidden, whichever the settings say.

Everything is configurable in the settings — the hotkey, the modifier key, the
translucency, the magnet, the border, and how much of the frame goes away with
the title bar.

## Installing

- Find [Hyprland Windows](https://windhawk.net/mods/hyprland-windows) in [Windhawk](https://windhawk.net/), and click install.

<details>
  <summary>OR from github</summary>
  
1. Download `hyprland-windows.wh.cpp` from the
   [latest release](../../releases/latest).
2. In Windhawk, choose **Create new mod**.
3. Open the downloaded file, copy everything in it, and paste it into the
   editor, replacing what is already there.
4. Press **Compile** (<kbd>Ctrl</kbd>+<kbd>B</kbd>) and the mod is ready.

</details>

## Good to know

* Apps that draw their own title bar instead of using the system one (Chrome,
  Electron apps, VS Code, Office) are not affected by the hotkey.
* Windows whose message delivery is owned by InputHost keep their native title
  bar and move and resize controls. Subclass-based options are skipped for
  those windows.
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

## Conflicts

* [AltDrag](https://windhawk.net/mods/alt-drag) moves and resizes windows with
  a key and the mouse as well, and
  [Slick Window Arrangement](https://windhawk.net/mods/slick-window-arrangement)
  snaps windows while they are dragged. Running either of them alongside this
  mod, two mods act on the same drag: use one of them at a time — or, with
  Slick Window Arrangement, turn this mod's magnetic edges off.

## Working on the source

Windhawk compiles one file per mod, so the mod is written as a set of modules
and assembled into that single file:

| path | what it is |
| --- | --- |
| `Mod/Source/metadata.wh` | the Windhawk header: `@id`, `@name`, the mod's own readme and its settings |
| `Mod/Source/common.h` | shared headers, the settings, and everything that crosses a file boundary |
| `Mod/Source/settings.cpp` | reading and parsing the settings |
| `Mod/Source/window_info.cpp` | which windows the mod may touch, plus window metrics |
| `Mod/Source/frame_geometry.cpp` | non-client layout, top-edge hit testing, and caption detection |
| `Mod/Source/caption_panel.cpp` | layout, painting, and input for the hover buttons |
| `Mod/Source/decorations.cpp` | border colors and the fade between them |
| `Mod/Source/titlebar.cpp` | hiding and restoring the title bar and managing corner preferences |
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

Assembling the single file needs nothing but Python 3:

```powershell
python Tools\bundle.py          # -> build\hyprland-windows.wh.cpp
```

`build.ps1` wraps that and builds the tests around it, which additionally needs
Windhawk installed for its bundled clang:

```powershell
.\build.ps1            # bundle + harness
.\build.ps1 -Bundle    # only build\hyprland-windows.wh.cpp
.\build.ps1 -Harness   # bundle + test\harness.exe
.\build.ps1 -Check     # syntax-check every Mod\Source\*.cpp on its own
.\build.ps1 -Shell     # bundle + test\desktops_in_shell.exe/.dll
```

The mod itself is never compiled here: Windhawk compiles the `.wh.cpp` on the
user's machine, so a DLL is not something this project produces.

`test\harness.exe` includes the *bundled* mod (with Windhawk's editing stubs),
so the bundler is covered too, and drives it against real windows on the
desktop: non-client geometry, hit testing, maximize/restore, the unload path,
screenshots into `test\out\`, and the move/resize loops with injected mouse
input.

```powershell
.\test\harness.exe                 # everything (moves the mouse for a few seconds)
.\test\harness.exe --no-input      # skip the mouse-input tests
.\test\harness.exe --dpi-unaware   # run as a DPI-unaware process
.\test\harness.exe --review        # window and caption regressions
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
.\test\desktops_in_shell.exe burst 12 110   # Tab again and again, Win held
.\test\desktops_in_shell.exe taps 10 400    # Win+Tab again and again
.\test\desktops_in_shell.exe type 6         # keys typed right after a switch
```

The other `Tests\*_probe.cpp` files are standalone experiments that document
platform behaviour the mod relies on.

## License

Hyprland Windows is distributed under [GPL-3.0](LICENSE).
