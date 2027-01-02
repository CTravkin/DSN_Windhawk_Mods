# Cursor Scheme Extension

**English** · [Русский](README.ru.md) · [DSN Windhawk Mods](../README.md)

Cursor Scheme Extension applies the style of your Windows cursor scheme to system and application pointers the scheme doesn’t cover. The mod replaces legacy pointers with action indicators next to the cursor. You can also adjust pointer smoothing and transparency.

![32 actions with the mod off and with Aero and Poise, including hovering over a link, resizing a pane, dragging and autoscrolling](Assets/Previews/Comparison.png)

**Default** shows Microsoft’s original pointers with the mod off. Action indicators appear without a background in the **Aero** column and on a circular background in the **[Poise](https://github.com/CTravkin/Poise_Cursor)** column. Both examples use automatic colors and include all the illustrated replacements.

## Features

| Task | What changes |
| --- | --- |
| Navigate | The scheme supplies the arrow, pointing hand, help and unavailable pointers. |
| Move and resize | The scheme applies when moving objects, cells, ranges and guides, resizing objects and dragging pane, row and column dividers. |
| Drag and drop | A right arrow means move, a plus means copy and a diagonal arrow means create a link. If the application doesn’t specify an action, the mod shows the move indicator. |
| Autoscroll | After a middle click, the pointer shows the available axes. Moving away from the starting point shows one of eight direction arrows. |
| Write and select | The mod adapts the pen, crosshairs and upright or slanted cursors for horizontal and vertical text. It also replaces the mirrored margin arrow and the arrows for selecting rows, columns and tables. |
| Use Windows controls | A small icon marks the context menu or a disc. The pointing hand can show a question mark or a prohibition sign. |
| Adjust visibility | Set separate transparency levels for active use and idle time. Choose which pointer categories fade and how quickly they reappear. |

Under **Extras**, the mod can restore the scheme’s **Location Select** and **Person Select** pointers across the session if Windows substitutes Aero.

The mod rotates the scheme’s **Alternate Select** (`Up`) pointer for scrolling and selection arrows. It preserves the pointer hotspot and animation timing. Drag indicators stay in place relative to the click point when the action or animation frame changes. Thanks to [alkali210](https://github.com/alkali210) for the idea of replacing legacy OLE drag pointers.

## System requirements

Windows 11 and [Windhawk](https://windhawk.net/). Microsoft 365 and Qt WebEngine remain unverified. The interface is available in English, Russian, Spanish, German, Brazilian Portuguese and Simplified Chinese.

### Compatibility

| Pointer source | Examples |
| --- | --- |
| Windows | System pointers, standard controls and Windows Forms |
| Office | Desktop Word, Excel, PowerPoint, classic Outlook and Visio |
| Chromium | Chrome, Edge, Electron apps and embedded browsers |
| Gecko | Firefox and other Gecko applications |
| Qt | Pane dividers in applications such as VLC and VirtualBox |
| VCL | VCL and compatible controls in applications such as Total Commander and FL Studio |
| Other sources | Recognized pointers outside these groups |

Drag indicators cover OLE, common controls, Chromium, Gecko, MSHTML, EdgeHTML, VCL and selected Office pointers. In Chromium and Gecko, the mod replaces the closed hand during a drag with the move indicator. The open hand stays unchanged.

If [Chromium Cursor Remap](https://windhawk.net/mods/chromium-cursor-remap) or [Cursor Override](https://windhawk.net/mods/cursor-override) replaces the same pointer, the result can depend on which mod acts last. Turn off **Transparency** when using [Cursor Idle Fade](https://windhawk.net/mods/cursor-idle-fade) or [Cursor auto-hide on idle](https://windhawk.net/mods/cursor-auto-hide).

### Limitations

- The mod recognizes pointers displayed through Windows cursor APIs. Applications control scrolling behavior and keep their own drag graphics and crop handles. Some applications, including Firefox and Excel, draw stationary autoscroll markers separately.
- Monochrome pointers that invert the background keep sharp edges, including on indicators. They stay visible below 50% transparency and disappear at 50% or higher. Changing transparency can restart an animation.
- Repairing Location Select and Person Select requires files on a local fixed drive. If Explorer exits before restoring a pointer, the repair can persist until Windows reloads the scheme.
- If the mod reaches a per-process limit, it shows the original pointer when it cannot create a replacement and skips added transparency when it cannot create a variant. Disabling the mod restores the application’s pointer on its next cursor update, usually when the mouse moves.

<details>
<summary>Per-process limits and cursor lifetime</summary>

Each load of the mod allows up to 128 replacements and 256 transparency variants per process. Each pool has a separate limit of 4,194,304 pixels. They share 512 animation frames beyond the first frame of each pointer.

The mod reuses matching replacements when you return to a scheme or smoothing setting. As the cache fills, wide transitions use fewer intermediate levels for new pointers. The mod never rounds the active or idle level to an intermediate step. Existing variants remain usable. Handles already handed to Windows remain valid until the process exits.

</details>

## Installation

In Windhawk, open **Explore**, find [Cursor Scheme Extension](https://windhawk.net/mods/cursor-scheme-extension) and select **Install**.

<details>
<summary>Install or update a local copy from source</summary>

1. Select **Create a New Mod** in Windhawk or open an existing local copy in the [editor](https://github.com/ramensoftware/windhawk/wiki/Editing-mode-guidelines).
2. Replace the contents of `mod.wh.cpp` with the complete [mod source](Mod/cursor-scheme-extension.wh.cpp).
3. Select **Compile Mod**, exit the editor and check that **Cursor Scheme Extension** is enabled on the home page.

</details>

## Usage

### Setup

Choose a [pointer scheme in Windows](https://support.microsoft.com/en-us/windows/hardware/input-devices/change-mouse-settings) and open the mod’s **Settings** in Windhawk. Pointers update automatically when you switch schemes. **Applications and processes** selects the sources. One application can use several sources. **Pointer types** and **Action indicators** control individual replacements.

> [!IMPORTANT]
> Enable both the source and the corresponding pointer type or action. **Office** and **Gecko** are off by default.

- Turn off an action to restore its original pointer. The **Special pointers** option uses the scheme’s move and resize arrows without extra markings. It is off by default.
- **Smoothing** has separate switches for autoscroll activation, all eight autoscroll arrows and selection arrows.
- Use **Application exclusions** to disable replacements and transparency, including over excluded windows. Enter one executable name or full path per row. A name covers all installations, a path covers one location. Source switches alone affect only replacements.

<details>
<summary>Selection, page margins and action indicators in Office</summary>

- To replace the Excel crosshair, enable **Office** and **Pointer types → Input and selection → Cell selection**. Cell selection is off by default.
- **Page margins** works independently of resizing and selection in Word and Excel. Inward arrows hide margins and outward arrows show them.
- **Drag sheets** covers moving and copying sheets in Excel. One diamond means a single sheet, two mean a group and a plus marks a copy.
- Indicators show object rotation and anchors. Format Painter adds a brush to the arrow, text cursor or crosshair. With cell selection off, it uses Excel’s own crosshair when available.

</details>

### Action indicators

Under **Parameters**, enable **Background** to add an opaque circle. It is off by default. The mod checks every frame and expands the canvas when needed.

**Icon**, **Background** and **Outline** accept `auto`, `cursor` (main color), `cursorAccent` (pointer accent), `outline` (pointer edge), `accent` (Windows accent), `highlight` (selection color) or `#RRGGBB`. Empty and invalid entries use `auto`.

In auto mode, the prohibition symbol is always red. An explicit icon color takes precedence.

<details>
<summary>How automatic colors and contrast work</summary>

The icon uses the pointer accent, then the Working in Background accent, Windows accent or selection color, in that order. The background uses the main pointer color or white. The `cursorAccent` and `cursor` presets follow those same rules. If the edge color is unavailable, `outline` falls back to the field’s default.

Below 3∶1 contrast with the icon, the background changes automatically. A circle keeps an explicit border color. An automatic border contrasts with the final background. Without a circle, the outline must contrast with the icon even when set explicitly. If the edge color is missing or needs correction, the mod picks whichever of `#FFFFFF` and `#181818` gives more contrast. Saved settings stay unchanged.

</details>

### Transparency

Enable **Transparency** to adjust recognized system and application pointers, including replacements. It is off by default. The mod must run in the process that owns the pointer and have access to its window message queue.

- **While active** and **While idle** range from 0% (fully visible) to 100% (hidden). Set both to the same value for constant transparency.
- **Delay** and **Transition duration** control fading after a pause. Moving the mouse, clicking or scrolling returns the pointer to the active level over the **Restore duration**.
- Select the groups for both levels under **Pointer categories**. **Move and resize** and **Autoscroll** are off by default. The former also covers dragging, copying and creating links.

## Development

### Verification

Runtime checks cover x86 and x64 processes on Windows 11 with Windhawk 1.7.3. Only compilation has been checked for ARM64.

<details>
<summary>Run automated checks and preview autoscroll</summary>

Run these commands in the mod directory. They require PowerShell, the Windhawk compiler, Node.js and the installed Windhawk extension.

```powershell
pwsh -NoProfile -File .\Tests\Run-LifecycleTests.ps1
node .\Tests\Test-Settings.cjs
```

The isolated lifecycle tests cover reentrant callbacks, shared input queues, handle and instance reuse, scheme reads, updates without notifications, Chromium arguments and safe unloading in x86 and x64 processes. A probe loads and unloads a DLL three times while the GUI thread remains alive and checks that the cursor stays valid. The tests preserve installed settings. The settings test uses Windhawk’s parser to check metadata, the schema and all six locales.

Build the [Win32 preview](Tests/cursor-scheme-extension-preview.cpp) as `cursor-scheme-extension-preview.exe`. With the mod enabled, middle-click **Vertical**, **Horizontal** or **Both axes**, move away and return. Include all four diagonals in **Both axes** to cover all eleven states. Press **F2** to test Windows Reader Mode.

The [comparison tools](Tools/TOOLS.md) reproduce the illustration without switching the active scheme.

</details>
