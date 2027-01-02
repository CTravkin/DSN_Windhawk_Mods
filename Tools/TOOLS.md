# Windhawk catalog tools

[Catalog README generator](catalog-readme.mjs) · [Tests](catalog-readme.test.mjs)

Explorer Item Pins, Windows Border Switch, Cursor Scheme Extension and Quick Link Menu
share one generator. Their English READMEs own the user-facing content. Keep all
translations in sync. Upstream authors maintain the three other descriptions.

## Usage

Run with Node.js 22 or later from the repository root. No package installation is required.

| Command | Result |
| --- | --- |
| `node Tools/catalog-readme.mjs` | Update all four embedded descriptions |
| `node Tools/catalog-readme.mjs explorer-item-pins` | Update one mod by its Windhawk ID |
| `node Tools/catalog-readme.mjs --check` | Report stale descriptions without writing files |
| `node --test Tools/catalog-readme.test.mjs` | Check exports, transformations and write safety |

The tool changes only the `WindhawkModReadme` comment in each standalone source.
The [Quick Link Menu packager](../Quick_Link_Menu/Tools/TOOLS.md) uses the same generator
when rebuilding the entire mod. Use its own `--check` to verify the rest of that export.

## Catalog format

Keep the README title, language switch and local preview path consistent with the other
DSN mods. Installation, Development and Branches stay on GitHub. The catalog expands
details, retains GitHub alerts as labeled quotes, preserves the language links at the top
and ends with links to the mod and the collection. Existing Links content moves
with the section and precedes these two links. A linked preview becomes
a single image. Use absolute HTTPS links for other shared references.

Add each translation to the English README navigation in display order, before the
collection link. Use the native language name and a local file such as `README.vi.md`
or `README.pt-BR.md`. The generator checks the filenames and builds absolute links.

The mod entries in the generator record each public preview commit and its Git blob.
When changing an illustration, publish the image first and verify the public URL.
Set `revision` to that commit and `blob` to the result of
`git rev-parse <commit>:<path-from-repository-root>`. The generator compares the
local file to this blob offline. For versioned guide links, also update `guides`
to the public commit containing all translations. Check the rendered text
and public links before submitting the standalone source.
