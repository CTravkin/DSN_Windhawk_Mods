# Explorer Item Pins

**English** · [Русский](https://github.com/CTravkin/DSN_Windhawk_Mods/blob/main/Explorer_Item_Pins/README.ru.md) · [DSN Windhawk Mods](../README.md)

Explorer Item Pins keeps selected files and folders at the top of their parent folder in Windows File Explorer and dialog boxes. Each folder has its own pins.

## Features

| ![Dark theme with large icons and the Pin command](https://raw.githubusercontent.com/CTravkin/DSN_Windhawk_Mods/main/Explorer_Item_Pins/Assets/Screenshots/Dark_Large_Icons.png) | ![Light theme with the Unpin command and its toolbar tooltip](https://raw.githubusercontent.com/CTravkin/DSN_Windhawk_Mods/main/Explorer_Item_Pins/Assets/Screenshots/Light_Small_Icons.png) |
| :---: | :---: |

- **Pin commands.** Use the modern or classic context menu, or the pin button between **Share** and **Delete** on the command bar.
- **File dialogs.** The same pins appear in modern and classic Open and Save dialogs with a file list, and in the modern folder picker. Use the item's context menu to pin or unpin it.
- **Sort and group.** Pins stay at the top in either sort direction. With grouping on, they appear in the first group, **Pinned**. Explorer's sorting still applies within the group.
- **Pin indicator.** A pushpin appears at the upper-right corner of the file or folder icon. It follows the icon size and works with thumbnails, lists, details, tiles and content view.
- **Interface languages.** English, Russian, Spanish, German, Brazilian Portuguese, and Simplified Chinese.

## Platforms

The mod requires [Windhawk](https://windhawk.net/) and Windows 11 x64 or ARM64 with the tabbed File Explorer. Tested in File Explorer on Windows 11 26H2 x64 (build `26300.9974`) with Windhawk 1.7.3. ARM64 verification covers native compilation, symbol resolution, and automated tests. Compatibility with other Explorer builds depends on available symbols and compatible internal interfaces.

## Data exchange

Each Windows account uses a separate `pins-<SID>.json` file in the mod's Windhawk storage directory. Removing the mod removes its storage. Replacing a file under the same name keeps its pin. A rename within the same folder can keep the pin when the mod can identify the original file by its file ID. Copying or moving an item to another folder does not carry its pin with it.

## Operations

### Installation

#### Windhawk catalog (recommended)

In Windhawk, open **Explore**, search for **Explorer Item Pins**, open its page, and select **Install**.

[Mod page in the Windhawk catalog](https://windhawk.net/mods/explorer-item-pins)

#### From source (manual)

1. Open Windhawk and choose **Create a New Mod**.
2. Replace the contents of `mod.wh.cpp` with the complete [mod source](https://github.com/CTravkin/DSN_Windhawk_Mods/blob/main/Explorer_Item_Pins/Mod/explorer-item-pins.wh.cpp).
3. Use **Compile Mod** or `Ctrl+B` with the Windhawk sidebar open. Exit the editor and check that **Explorer Item Pins** is enabled on the Windhawk home page.

To update an existing local installation, edit that mod in Windhawk, replace its source and compile it again.

[Windhawk editing mode guide](https://github.com/ramensoftware/windhawk/wiki/Editing-mode-guidelines)

### Usage

1. Select a file or folder and choose **Pin to top** in its context menu, or click the pin on the command bar.
2. To remove the pin, select the item and choose **Unpin from top** or click the crossed-out pin on the command bar. The item returns to its usual position in the folder.

In Windhawk, open the mod's **Settings** and find **Show elements** to control these options independently. All four are enabled by default.

Under **Dialog boxes**, choose which standard dialogs show pins and offer the pin command. **Open files**, **Save files**, and **Select folder** are enabled by default. **Pinned item indicator** also controls the pushpin in supported dialogs. Dialog support requires an x64 or ARM64 host process and an available Shell view. Tree-only folder pickers and app-specific dialogs are outside this scope.

If the pin commands are missing from a File Explorer window that was already open when the mod was enabled or updated, reopen that window.

| Setting | Controls |
| --- | --- |
| Modern context menu commands | Pin and unpin in the modern File Explorer context menu |
| Classic context menu commands | Pin and unpin under **Show more options** in File Explorer and in the context menus of supported dialogs |
| Command bar button | Pin and unpin on the File Explorer command bar |
| Pinned item indicator | The pushpin on pinned file and folder icons |

### Verification

Run the tests from this mod directory on Windows with PowerShell and the compiler bundled with Windhawk 1.7.3.

```powershell
pwsh -NoProfile -File .\Tests\Test-PinStore.ps1
pwsh -NoProfile -File .\Tests\Test-ExplorerCommands.ps1
```

The tests cover storage, concurrent access, pin operations, sorting, grouping, and indicator rendering in a native Explorer view hosted in the test process.
