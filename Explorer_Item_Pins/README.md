# Explorer Item Pins

**English** · [Русский](README.ru.md) · [DSN Windhawk Mods](../README.md)

Explorer Item Pins keeps selected files and folders at the top of their parent folder in Windows File Explorer and dialog boxes. Each folder has its own pins.

## Features

[![Explorer Item Pins in File Explorer and file dialogs in dark and light themes](Assets/Screenshots/Overview.png)](Assets/Screenshots/Overview.png)

- **Pin and unpin.** Commands are available in the modern and classic context menus and on the File Explorer command bar.
- **File dialogs.** File Explorer pins also appear by default in standard Open and Save dialogs and in the modern folder picker.
- **Sort and group.** Pins stay at the top in either sort direction. With grouping on, they appear in the first group, **Pinned**. Explorer's sorting still applies within the group.
- **Pin indicator.** A pushpin appears at the upper-right corner of the file or folder icon. It follows the icon size and works with thumbnails, lists, details, tiles and content view.
- **Interface languages.** English, Russian, Spanish, German, Brazilian Portuguese, and Simplified Chinese.

## System requirements

The mod requires [Windhawk](https://windhawk.net/) and Windows 11 x64 or ARM64 with the tabbed File Explorer.

### Compatibility

Dialog support covers standard Windows file dialogs with a Shell folder view in x64 and ARM64 apps.

Compatibility with other Explorer builds depends on available symbols and compatible internal interfaces.

## Installation

Use the Windhawk catalog for the published version. To install the exact version in this repository, use the source file.

### Windhawk catalog

In Windhawk, open **Explore**, search for **Explorer Item Pins**, open its page, and select **Install**.

[Mod page in the Windhawk catalog](https://windhawk.net/mods/explorer-item-pins)

### From source

1. Open Windhawk and choose **Create a New Mod**.
2. Replace the contents of `mod.wh.cpp` with the complete [mod source](Mod/explorer-item-pins.wh.cpp).
3. Use **Compile Mod** or `Ctrl+B` with the Windhawk sidebar open. Exit the editor and check that **Explorer Item Pins** is enabled on the Windhawk home page.

To update an existing local installation, edit that mod in Windhawk, replace its source and compile it again.

[Windhawk editing mode guide](https://github.com/ramensoftware/windhawk/wiki/Editing-mode-guidelines)

## Data

Each Windows account uses a separate `pins-<SID>.json` file in the mod's Windhawk storage directory. Removing the mod removes its storage. Replacing a file under the same name keeps its pin. A rename within the same folder can keep the pin when the mod can identify the original file by its file ID. Copying or moving an item to another folder does not carry its pin with it.

## Usage

### Setup

In the mod's Windhawk settings, use **Show elements** to control the commands and pin indicator, and **Dialog boxes** to choose which dialogs show pins. All options are enabled by default.

When any file dialog type is enabled, Windhawk also loads the mod into other eligible apps. Disable all three options under **Dialog boxes** to keep the mod active only in File Explorer.

### Common tasks

1. Select a file or folder and choose **Pin to top** in its context menu, or click the pin on the command bar.
2. To remove the pin, select the item and choose **Unpin from top** or click the crossed-out pin on the command bar. The item returns to its usual position in the folder.

### Troubleshooting

If the pin commands are missing from a File Explorer window that was already open when the mod was enabled or updated, reopen that window.

## Development

### Verification

Tested in File Explorer on Windows 11 26H2 x64 (build `26300.9974`) with Windhawk 1.7.3. ARM64 verification covers native compilation, symbol resolution, and automated tests.

Run the tests from this mod directory on Windows with PowerShell and the compiler bundled with Windhawk 1.7.3.

```powershell
pwsh -NoProfile -File .\Tests\Test-PinStore.ps1
pwsh -NoProfile -File .\Tests\Test-ExplorerCommands.ps1
pwsh -NoProfile -File .\Tests\Test-Unload.ps1
```

The tests cover storage, concurrent access, pin operations, sorting, grouping, and indicator rendering in a native Explorer view hosted in the test process.

The unload test uses hidden windows to simulate delayed or intercepted messages, nested callbacks, and a destroyed window. It also checks that shutdown cancels background scans and completes pending pin writes.
