# Cursor Scheme Extension

**English** · [Русский](README.ru.md) · [DSN Windhawk Mods](../README.md)

Cursor Scheme Extension replaces built-in application pointers with pointers from the selected Windows scheme. This includes middle-button autoscroll, the pointing hand, resizing, and text and table selection.

The mod uses the scheme already selected in Windows and picks up changes to it automatically. Transformed pointers are created and cached in memory.

## Features

![Nine pointers before and after applying Windows Aero, W11 Concept and Vision, including Unavailable, Copy and Link](Assets/Previews/Comparison.png)

Cursor artwork: Windows and Office by Microsoft, [W11 Concept](https://www.deviantart.com/jepricreations/art/Windows-11-Cursors-Concept-HD-v2-890672103) by jepriCreations, [Vision](https://www.deviantart.com/idarques/art/Vision-Cursor-911891424) by IDarques.

| Setting | Controls |
| --- | --- |
| Normal select | Built-in application arrows |
| Hand | Links, buttons and other interactive elements |
| Help select | An arrow with a question mark |
| Unavailable | A slashed circle when an action is not allowed |
| Text select | Upright or slanted pointers for horizontal and vertical text |
| Handwriting | Pencil for drawing and handwriting |
| Precision select | Crosshair for drawing and selecting areas |
| Margin selection | Mirrored arrow for selecting text from the left margin |
| Selection arrows | Selecting rows, columns or an entire table |
| Cell selection | Cross for cells and ranges, off by default |
| Move | Dragging cells, ranges and objects |
| Resize | Two-way arrows for objects and guides |
| Splitters | Pane, row and column boundaries |
| Page margins | Inward arrows to hide margins, outward arrows to show them |
| Special pointers | Simplified application-specific arrows, off by default |
| Origin | Available axes after a wheel click |
| Direction | All eight scrolling directions |

Crop handles retain their original appearance. Turning off page margins restores the original Word and Excel pointers independently of resize and selection settings.

At the start of autoscroll, the pointer indicates vertical, horizontal, or both axes. Direction arrows use **Alternate select** (`Up`) from the Windows scheme, rotated to match the scrolling direction. Selection arrows use the same role. Transforms account for the pointer hotspot, and animated pointers retain their frame order and timing.

### Additional features

- **Drag sheets** shows one diamond for a single Excel sheet and two for a group. Copying adds a plus sign. One switch controls all four states.
- **Office actions** include rotation, object anchors and Format Painter on an arrow, text pointer or crosshair. With cell selection disabled, Excel’s own crosshair is used when available.
- **Windows actions** include the context menu, help or prohibition beside a hand, and the compact disc pointer.

- **Action indicators** add a right arrow for moving, a plus for copying, or a diagonal arrow for linking to the scheme’s normal pointer during supported drag operations. Each action can be disabled separately. Thanks to [alkali210](https://github.com/alkali210) for the idea of replacing legacy OLE pointers!
- **Smoothing** softens the edges of autoscroll and selection pointers.
- **Transparency** adjusts the visibility of recognized pointers, including the mod’s replacements, during active use and while idle.
- **System cursor repair** restores the active scheme’s Location Select and Person Select pointers throughout the session when Windows falls back to Aero.

The interface is available in English, Russian, Spanish, German, Brazilian Portuguese, and Simplified Chinese.

### Limitations

- Action indicators keep a fixed position relative to the click throughout the animation. Applications that draw their own drag feedback keep it. Inverted pointers keep their XOR behavior with hard edges on the indicator.
- System cursor repair uses files on local fixed drives. If Explorer exits before it can restore a repaired pointer, the pointer can stay in place until Windows reloads the scheme.
- Replacement applies to recognized pointers displayed through Windows cursor APIs. The application controls whether autoscroll is available, its speed, and its direction.
- Excel and Firefox draw their stationary autoscroll markers separately. These markers keep their original appearance.
- Monochrome cursors that invert the background are drawn without smoothing. They keep their original appearance below 50% transparency and are hidden at 50% or above.
- Each mod load creates at most 128 replacement instances per process. Returning to a previously used scheme or smoothing setting reuses matching instances. When the limit is reached, cursors that need a new replacement are shown in their original form.
- Published replacement images share a budget of 4,194,304 pixels. Replacements and transparency variants together can use 512 animation frames beyond the first frame of each pointer.
- Each mod load can create up to 256 transparency variants per process, with a total budget of 4.2 million pixels. Existing variants remain usable. If a needed variant cannot be created, the cursor is shown without added transparency.
- After disabling, the application restores its pointer at its next cursor update, usually the next mouse move. Replacement cursor handles remain allocated until the process exits so that pointers still used by Windows stay valid.

## Platforms

Requires Windows 11 and [Windhawk](https://windhawk.net/). Runtime checks cover x86 and x64 processes on Windows 11 x64 with Windhawk 1.7.3. ARM64 has been compiled without a runtime check. Microsoft 365 and Qt WebEngine have not been verified.

### Compatibility

Some of this mod's features may overlap with the following mods:

- [Chromium Cursor Remap](https://windhawk.net/mods/chromium-cursor-remap) — additional cursor replacement in Chromium and Electron.
- [Cursor Override](https://windhawk.net/mods/cursor-override) — additional cursor replacement using `.cur` and `.ani` files.
- [Cursor Idle Fade](https://windhawk.net/mods/cursor-idle-fade) — fades standard Windows cursors after a pause by updating them system-wide.
- [Cursor auto-hide on idle](https://windhawk.net/mods/cursor-auto-hide) — hides standard Windows cursors after a pause and restores them on movement or click.

When multiple mods replace the same cursors in one application, the final appearance can depend on the order of the replacements. When using a mod that also changes cursor visibility, turn off **Transparency** in Cursor Scheme Extension.

## Operations

### Installation

#### Windhawk catalog (recommended)

In Windhawk, open **Explore**, search for **Cursor Scheme Extension**, open its page, and select **Install**.

[Mod page in the Windhawk catalog](https://windhawk.net/mods/cursor-scheme-extension)

#### From source (manual)

1. Open Windhawk and choose **Create a New Mod**.
2. Replace the contents of `mod.wh.cpp` with the complete [mod source](Mod/cursor-scheme-extension.wh.cpp).
3. Select **Compile Mod**, exit the editor, and check that **Cursor Scheme Extension** is enabled on the Windhawk home page.

To update a local installation, open its editor, replace the source, and compile it again.

For catalog updates from 1.11 or earlier, note the old settings before updating. Copy **Move** independently. If **Resize** was off, turn off **Resize**, **Splitters** and **Page margins**. Leave **Special pointers** off. Transfer **Vertical text** to **Text select** and preserve **Margin selection**, **Selection arrows**, **Cell selection** and both autoscroll settings. For 1.6.6 or earlier, enable **Background** if the old indicator used a square or circle.

When updating a local installation from 1.11 or earlier, run [Migrate-Settings.ps1](Tools/Migrate-Settings.ps1) with a new `-BackupPath` before compiling to migrate grouped settings and the previous background shape. Splitters and page margins inherit Resize once and can then be changed independently. Vertical text input becomes Text select. See the [tool instructions](Tools/TOOLS.md).

[Windhawk editing mode guide](https://github.com/ramensoftware/windhawk/wiki/Editing-mode-guidelines)

### Usage

Select a pointer scheme in Windows, then open the mod's **Settings** in Windhawk. **Applications and processes** selects pointer sources, and **Pointer types** selects the shapes to replace. Both must be enabled for a replacement to apply.

| Family | Coverage |
| --- | --- |
| Windows | Native Windows pointers, standard controls, and Windows Forms |
| Office | Desktop Word, Excel, PowerPoint, classic Outlook, and Visio |
| Chromium | Chrome, Edge, Electron, and compatible embedded browsers |
| Gecko | Firefox and compatible apps: cell selection, resizing, and vertical text |
| Qt | Panel splitters in applications with a Qt interface |
| VCL | Splitters, dragging and no-drop pointers in WinSCP and AIMP |
| Other sources | Recognized pointers outside the listed sources |

An app can use several sources. Source switches control replacements only. Exclusions also disable transparency.

Under **Application exclusions**, below the family switches, add one executable name or full path per row. A name matches any installation of that executable; a full path matches one location.

**Smoothing** has separate switches for **Autoscroll activation**, **Autoscroll arrows**, and **Selection arrows**. Autoscroll smoothing covers all eight directions.

### Action indicators

In auto mode, the prohibition symbol is always red. An explicit icon color takes precedence.

Supported sources include OLE, Common Controls, Chromium, Gecko, MSHTML, EdgeHTML, VCL and selected Office resources. Dragging without an explicit operation uses the Move indicator. Disabling an explicit action restores the original pointer.

The move, copy and link indicators share a position on the arrow. The mod checks the outline across all frames and expands the canvas when needed. **Background** adds an opaque circle and is off by default.

**Icon**, **Background** and **Outline** accept `auto`, `cursor` (main pointer color), `cursorAccent` (pointer accent), `outline` (the normal pointer’s outline), `accent` (Windows accent), `highlight` (Windows selection color) and `#RRGGBB`. An empty or invalid value uses `auto`. If the pointer has no distinct outline, `outline` falls back to the default for that field.

With `auto`, the icon uses the pointer accent, then the Working in Background accent, the Windows accent and finally the selection color. The background uses the pointer’s main color or white. The outline uses the color sampled from the edge of the pointer. The `cursor` and `cursorAccent` presets use the same sources and fallbacks as the automatic background and icon colors, respectively.

The mod adjusts the background if its contrast with the icon falls below 3∶1. A circle keeps an explicit frame color. An automatic frame must contrast with the final background. Without a background, the outline must contrast with the icon even if a color was set explicitly. When an automatic outline is unavailable or contrast needs correction, the mod chooses the higher-contrast color from `#FFFFFF` and `#181818`. Saved values stay unchanged.

### Transparency

Enable **Transparency** to set separate levels for recognized system and application pointers **While active** and **While idle**. At 0% the pointer is fully visible. At 100% it is hidden. Use the same value for constant transparency. The delay and transition duration control the change after a pause. Mouse movement, clicks, and scrolling return the pointer to the active level over the restore duration.

**Pointer categories** selects which types use both levels. The **Move and resize** and **Autoscroll** switches are off by default. **Move and resize** also controls transparency during drag and drop, including copying and creating links. **Application exclusions** also applies to both levels, including when the pointer is over an excluded window. This feature is off by default.

Animated pointers can restart their animation as visibility changes. Transparency requires the mod in the process that owns the pointer and access to its window message queue.

### Verification

Run the lifecycle tests from this mod directory on Windows with PowerShell and the compiler bundled with Windhawk 1.7.3.

```powershell
pwsh -NoProfile -File .\Tests\Run-LifecycleTests.ps1
```

The tests cover reentrant callbacks, shared input queues, handle reuse, and safe unloading on x86 and x64. A separate probe loads and unloads a real DLL three times while its GUI owner thread stays alive, checking that the cursor remains valid. They use isolated processes and preserve the installed settings.

They also cover instance reuse, bounded scheme reads, notification-free updates, Chromium arguments, and the renamed selection setting. `Tests/Test-SettingsMigration.ps1` checks preference migration in disposable registry keys.

With Node.js and the installed Windhawk extension, `node Tests/Test-Settings.cjs` validates the metadata, settings schema, and translations in all six languages using Windhawk's parser.

The [Win32 preview source](Tests/cursor-scheme-extension-preview.cpp) displays all eleven system autoscroll states. Build it as `cursor-scheme-extension-preview.exe` and open it with the mod enabled. Wheel-click **Vertical**, **Horizontal**, or **Both axes**, then move away from the starting point and back. Try the four diagonals in **Both axes**. Press **F2** for the Windows Reader Mode path.

## Links

- [Change mouse settings in Windows](https://support.microsoft.com/en-us/windows/hardware/input-devices/change-mouse-settings)
