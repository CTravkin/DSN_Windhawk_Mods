# Quick Link Menu

**English** · [Русский](README.ru.md)

Quick Link Menu customizes the native Windows 11 menu opened by **Win+X** or by
right-clicking the Start button.

## Features

![Windows 11 Win+X and three Quick Link Menu configurations showing the System, Shut down, and Event Viewer submenus](Assets/Previews/Comparison.png)

### Customization and command availability

- **Menu contents.** Hide individual rows, submenu commands, or entire sections.
  Turning off a section preserves its settings. By default, a disabled row hides its submenu.
- **Automatic filtering.** The mod hides unavailable commands based on the Windows
  edition, installed components, hardware, and system policies. If a main action is
  unavailable, its available shortcuts remain. An empty menu falls back to standard Win+X.
- **User permissions.** An optional filter hides administrator commands that require
  credentials or whose elevation is blocked. Commands that only need UAC consent
  stay visible.
- **Run as administrator.** Hold Shift when clicking a command, pressing Enter
  or using a quick launch key. This is on by default. Unsupported actions run
  normally. Canceling the UAC prompt stops the launch.
- **Submenu controls.** Submenus open immediately on hover by default. Other options
  include delayed hover, hovering over the arrow, and clicking the arrow. A hand
  cursor marks areas that run a command. This indicator can be turned off.
- **Quick launch keys.** Enable Windows letter shortcuts for supported Win+X
  commands. In **All commands** mode, a letter can open a closed submenu and
  focus the matching item.
- **Terminal.** Terminal (Admin) is hidden by default. Hold Shift to run Terminal
  as administrator even when the separate entry is hidden. Swapping the two
  commands also swaps their labels and keys. The submenu stays in place.

### Customize commands and placement

In **Customize commands**, select a **Command** by its original menu path and
enter a **Display name**. For example, rename **Task Manager** to `&Tasks` to
assign T when quick launch keys are enabled. Use `&&` for a literal ampersand.
Without a marker the Windows shortcut is preserved, if available.

In **Placement**, select a **Built-in command**, its **Position**, and a
**Related item**. Choose **Before item** or **After item** to keep the command
at the same level as the related item. **Start of submenu** and **End of submenu**
move the entire branch before or after the existing children. Both create a
submenu if needed. Each group keeps its rule order, even in a new submenu.
Moves that create a cycle are skipped. There is no fixed nesting limit.
Windows may overlap earlier menus near the edge of the screen.

**Separator** adds a line before the command only if needed. Leave **Position**
at **Default** to add just a separator. A disabled parent can open a path to an
explicitly moved item without running its own command or revealing other hidden
children. The power menu and its actions are excluded from the lists.

Each section can be turned off independently without losing its rules.
Later assignments override earlier ones for the same property. Empty names
and default positions leave earlier assignments intact.

### Additional commands

Enter a **Path** to add a program, shortcut, folder, document, URL or protocol.
**Arguments** and **Working directory** are separate. Paths may contain spaces
and environment variables. A custom **Display name** can include a quick launch
key using &. Automatic names use Windows labels, Explorer names or the web host.
If the label is unavailable, the identifier or file name is used. Unavailable
targets stay in the menu.

The mod passes the working directory to Windows. When run as administrator,
`cmd.exe` may start in `%SystemRoot%\System32` even if a different folder is set.

Use an **Identifier** to refer to an additional command on either side of a
placement rule. It overrides the built-in selection. Missing references skip the
rule. Matching ignores case and surrounding spaces. The first entry with an
identifier owns it. Later duplicates remain independent and are logged.
Leave the path empty to create a submenu with a name or identifier and visible
children. A parent with a path keeps its action. Commands without placement
appear together at the bottom in list order.

For example, set **Identifier** to `notes`, **Path** to `notepad.exe` and
**Display name** to `&Notes`. In **Placement**, enter `notes` as the additional
command and select **End of submenu** under **File Explorer**. Moving File
Explorer moves Notes with it. Remove the placement rule to return Notes to
the bottom group. Remove the additional command to delete it from the menu.

### Menu sections

- **Settings.** Open Windows Settings categories or go directly to pages such
  as Display, Sound, VPN, Default apps, and Windows Update.
- **Control Panel.** Open classic categories and tools such as Device Manager,
  Network Connections, Power Options, and Programs and Features.
- **Administration.** Open Computer Management, Services, Event Viewer, Registry
  Editor, and Terminal. Related shortcuts include Task Scheduler, certificates,
  Windows PowerShell, and Command Prompt.
- **Basic commands.** Open Run, Task Manager, Search, and File Explorer, show
  the desktop, or access power and sign-in options. File Explorer opens its
  configured start page. Its submenu includes shortcuts such as This PC, Downloads,
  and the Recycle Bin. Search, Desktop, and the Documents and Pictures shortcuts in
  File Explorer's submenu are off by default.

### Quick access to power actions

The main power row shuts down Windows in one click by default. It can run another
action, such as Restart or Lock. Choose **None** to open the power submenu without
running a command. When Windows offers **Update and shut down** or **Update and
restart** in Win+X, the corresponding Shut down or Restart switch also controls
that entry.

### Labels and icons

The menu uses Windows labels in the system display language and Segoe Fluent Icons.

**Icon** accepts a Segoe Fluent Icons name or hex code (`Folder`, `E8B7`), a PNG or ICO path, or an EXE or DLL with an optional index (`shell32.dll,3`). Use `auto` for the command type, `explorer` for the shell icon or `none` to hide it. A blank field keeps the built-in icon or uses `auto` for additional commands. Use `Folder | explorer` or `C:\Icons\Light.png | C:\Icons\Dark.png` for light and dark themes, respectively. Until a source is available, the type icon is used. Reopen the menu after loading.

Supported names (case-insensitive) include all of the following.

AppIconDefault, Apps, OpenInNewWindow, Package, ProvisioningPackage, Download, CommandPrompt, Code, Go, DeveloperTools, BulletedList, ViewAll, GlobalNavButton, Folder, FolderOpen, FileExplorer, HardDrive, ThisPC, TVMonitor, OpenFile, Globe, Link, World, Settings, Processing, Manage, Repair, System, Document, Page, PageList, ZipFolder, Library, Photo, Picture, Camera, Audio, MusicNote, MusicAlbum, Movies, Slideshow, Video, Unknown, AllApps, Work, OpenLocal, PreviewLink, FolderList, PhotoCollection, Headphone, Play, SwitchApps, Admin, Diagnostic, PC1, Website, FolderFill, GridViewSmall.
Settings shortcuts use the matching Windows icons where available.

Windhawk settings are available in English, Russian, Spanish, German, Brazilian
Portuguese, and Simplified Chinese.

## Platforms

Requires [Windhawk](https://windhawk.net/) and Windows 11 x64 or ARM64.
Win+X interaction was tested on Windows 11 24H2 Home and Pro x64 (build
`26100.4349`) with Windhawk 1.7.3. An earlier version was also tested on
Windows 11 26H2 x64 (build `26300.10075`). ARM64 verification in GitHub Actions
covers native compilation and automated command availability tests.

### Compatibility

Quick Link Menu works with the standard Windows 11 Win+X menu. Mods that replace
it are incompatible. One example is [Windows 10 Win+X restorer on Win11 24H2](https://github.com/ramensoftware/windhawk-mods/blob/main/mods/windows-10-winx-restorer.wh.cpp).

## Operations

### Installation

#### Windhawk catalog (recommended)

In Windhawk, open **Explore**, search for **Quick Link Menu**, open its page, and select **Install**.

[Mod page in the Windhawk catalog](https://windhawk.net/mods/quick-link-menu)

#### From source (manual)

1. Open Windhawk and choose **Create a New Mod**.
2. Replace the contents of `mod.wh.cpp` with the complete [mod source](Mod/quick-link-menu.wh.cpp).
3. Select **Compile Mod** or press `Ctrl+B` with the Windhawk sidebar open. Exit
   the editor and check that **Quick Link Menu** is enabled on the home page.

To update a local installation, open the installed mod in the Windhawk editor,
replace its source, and compile again.

[Windhawk editing mode guide](https://github.com/ramensoftware/windhawk/wiki/Editing-mode-guidelines)

### Usage

Click a row's label or press **Enter** to run its main action. Click the arrow
or press **→** to open the submenu. Click the label if a row only has a submenu.

**Quick launch keys** is off by default under **General settings**. **Visible only**
works in the main menu and any open submenu. **All commands** also finds commands
in closed submenus and opens them for selection. When several eligible items
share a letter, press it again to cycle and press **Enter** to run the focused
command. A letter assigned to a submenu opener opens that submenu.

To change the menu, open **Quick Link Menu → Settings** in Windhawk. Section
switches are below their descriptions. Row and submenu switches follow the menu
order. Find submenu behavior and the administrator filter under **General settings**,
and Terminal and power actions under **Special settings**.

### Verification

Run both commands from the repository root with Node.js.

```powershell
node Quick_Link_Menu/Tools/package-mod.mjs --check
node --test Quick_Link_Menu/Tests/menu-settings.test.mjs
```

The first command checks that the standalone source matches its inputs. The
tests cover menu settings, defaults, and localization.
