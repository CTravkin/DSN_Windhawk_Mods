# Cursor Scheme Extension tools

| Tool | Purpose |
| --- | --- |
| `Extract-Comparison.cpp` | Load Windows and Office resources and render their replacements with the mod’s own mapping and drawing functions. |
| `New-Comparison.ps1` | Build [the comparison](../Assets/Previews/Comparison.png) from 32 original pointers and their Aero and Poise replacements. |
| `Migrate-Settings.ps1` | Initialize missing local preferences after verifying a registry backup. Existing values are preserved. |

## Comparison

Run `pwsh -NoProfile -File .\Tools\New-Comparison.ps1` from the mod directory on Windows x64 with the Windhawk compiler, desktop Word and Excel, and [Poise](https://github.com/CTravkin/Poise_Cursor) installed. Use `-PoiseDirectory` and `-OfficeDirectory` to override the input folders. Use `-OutputDirectory` to preview the result elsewhere.

The renderer reads resources without starting Office or switching the Windows scheme. All illustrated pointer types are enabled, including cell selection. Aero and Poise use automatic indicator colors. The renderer disables the circular background for Aero and enables it for Poise. Autoscroll and selection arrow smoothing are on. The comparison groups four actions per card, with everyday pointers first and specialized actions last. The three columns show Default (mod off), Aero and Poise on the same white surface. Colored dots identify the columns. The gaps between cards are transparent. Static frames are cropped and scaled to a common nominal size. The generator checks each caption against the mod’s classification and stops if a resource no longer matches.

The log and individual sprites are under `Builds/Cursor_Scheme_Extension/Comparison` in the repository root.
