# Quick Link Menu tools

`package-mod.mjs` assembles the standalone Windhawk source from
`Mod/Source/QuickLinkMenu.cpp`, the headers in `Mod/Source/`,
`Mod/Source/Catalog.json`, and the English `README.md`. The packager omits
Installation, Development, and Branches from the embedded description, expands
collapsible details, and converts GitHub alerts to block quotes. When replacing
the preview, update its public commit in `package-mod.mjs` after publishing the image.

The catalog owns menu
order, action targets, display names for Windhawk, default visibility, and glyph
assignments.

The `settings:` references point to page titles in the Settings PRI.
The `app:` references use the registered app's localized shell display name.
For icons, match the glyphs in the installed Settings view model against
Segoe Fluent Icons. Main rows can reuse a glyph when Windows uses it for
the same concept. Within each submenu, the packager checks glyph uniqueness.
For two entries that intentionally share an icon, the later entry can declare
`sameGlyphAs` with the ID of the earlier entry that uses the same glyph.

Each main row has a labeled visibility switch. Related shortcuts are grouped
immediately below that switch. A single space as the group name keeps the
internal setting key out of the visual layout in Windhawk 1.7.3.

From the repository root, run `node Quick_Link_Menu/Tools/package-mod.mjs` after
editing an input. Add `--check` to verify that the standalone source matches
the inputs.

Run `node --test Quick_Link_Menu/Tests/menu-settings.test.mjs` to verify the
general and command settings, defaults, and localization in the packaged
source. Build `Tests/availability-tests.cpp`
with Windhawk clang++ for Windows x64 using `-static -ladvapi32 -liphlpapi` to test
availability, the background work queue, and power command matching.
Build `Tests/quick-keys-tests.cpp` with Windhawk clang++ using C++23 to test
submenu selection, cycling, and localized key annotations.

The optional `uid` is the stable ID shared by the three command selectors.
Keep existing IDs and visibility keys when renaming or moving items. The power
branch has no IDs. Each `commandOverrides` entry contains `item`, `name` and `icon`.
Each `placement` entry contains `item`, `custom`, `position`, `related.item`,
`related.custom` and `separator`. The `additional` list stores the identifier,
name, icon and three launch fields. Keep all three independent switches and
their lists in sync with the settings reader and tests.
`Icons.h` parses icon sources and selects automatic glyphs.
`Elevation.h` handles elevation requests, cancellation and fallback.
`Additional.h` contains target and name helpers. Test them with
`Tests/additional-tests.cpp`, C++23, `-static -lversion -lshlwapi`.
Build `Tests/command-settings-tests.cpp` with the same flags to verify sparse rows,
custom command placement, and the 64-row gap limit in `CommandSettings.h`.
Build `Tests/layout-tests.cpp` with Windhawk clang++ using C++23 to test
placement dependencies, conflicting rules, visibility and separators.
