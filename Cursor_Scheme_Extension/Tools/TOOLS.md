# Cursor Scheme Extension tools

| Tool | Purpose |
| --- | --- |
| `Extract-Comparison.cpp` | Load Windows and Office resources and render their replacements with the mod’s own mapping and drawing functions. |
| `New-Comparison.ps1` | Build [the comparison](../Assets/Previews/Comparison.png) from 32 original pointers and their Aero and Poise replacements. |
| `Migrate-Settings.ps1` | Initialize missing local preferences after verifying a registry backup. Existing values are preserved. |

## Comparison

Run `pwsh -NoProfile -File .\Tools\New-Comparison.ps1` from the mod directory on Windows x64 with the Windhawk compiler, desktop Word and Excel, and [Poise](https://github.com/CTravkin/Poise_Cursor) installed. Use `-PoiseDirectory` and `-OfficeDirectory` to override the input folders. Use `-OutputDirectory` to preview the result elsewhere.

The renderer reads resources without starting Office or switching the Windows scheme. All illustrated pointer types are enabled, including cell selection. Aero and Poise use automatic indicator colors. The renderer disables the circular background for Aero and enables it for Poise. Autoscroll and selection arrow smoothing are on. Static frames use a common nominal size of 112 px. The renderer reserves at least 20 px between rows for separation, including cursors with indicators. The generator checks each caption against the mod’s classification and stops if a resource no longer matches.

Each card fits its actions. The two columns of cards start with everyday pointers and end with specialized actions. Every row compares Default (mod off), Aero and Poise at the same scale. The gaps between cards are transparent.

Labels use GitHub’s Windows system font (Segoe UI, regular and semibold) and Primer light colors. The label column uses `bgColor-muted`, the pointers sit on `bgColor-default` and the frame uses `borderColor-default`. Text uses `fgColor-default` for actions and group names and `fgColor-muted` for the three column headings.

The log and individual sprites are under `Builds/Cursor_Scheme_Extension/Comparison` in the repository root.
