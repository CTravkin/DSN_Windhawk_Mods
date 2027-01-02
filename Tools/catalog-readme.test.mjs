import assert from 'node:assert/strict';
import { existsSync, readFileSync, readdirSync, mkdtempSync, mkdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, sep } from 'node:path';
import { test } from 'node:test';
import { pathToFileURL } from 'node:url';
import { catalogReadme, renderCatalog, replaceCatalog, syncCatalog } from './catalog-readme.mjs';

const root = new URL('../', import.meta.url);
const read = path => readFileSync(new URL(path, root), 'utf8').replace(/\r\n/g, '\n');
const modSource = (dir, id) => read(dir + '/Mod/' + id + '.wh.cpp');
const begin = '// ==WindhawkModReadme==\n/*\n';
const end = '\n*/\n// ==/WindhawkModReadme==';

for (const entry of readdirSync(root, { withFileTypes: true })) {
  if (!entry.isDirectory() || !/^[A-Z]/.test(entry.name)) continue;
  const dir = entry.name;
  const id = dir.toLowerCase().replaceAll('_', '-');
  const path = dir + '/Mod/' + id + '.wh.cpp';
  if (!existsSync(new URL(path, root))) continue;
  const source = read(path);
  if (!/^\/\/ @author\s+CTravkin$/m.test(source)) {
    test(id + ': preserve upstream ownership', () => {
      assert.throws(() => syncCatalog(['--check', id]), /Unknown DSN mod/);
    });
    continue;
  }
  test(id + ': generated text matches the standalone file and includes both catalog links', () => {
    const name = source.match(/^\/\/ @name\s+(.+)$/m)[1];
    const text = source.split(begin)[1].split(end)[0];
    assert.equal(text, catalogReadme(id));
    assert.equal(text.split('\n')[0], '# ' + name);
    const nav = text.split('\n')[2];
    const original = read(dir + '/README.md').split('\n')[2].split(' · ').slice(0, -1);
    assert.deepEqual(nav.replace(/https:\/\/github\.com\/CTravkin\/DSN_Windhawk_Mods\/blob\/(?:main|[a-f0-9]{40})\/[^/]+\//g, '').split(' · '), original);
    assert.deepEqual([...nav.matchAll(/\]\(([^)]+)\)/g)].map(m => m[1].split('/').slice(-2).join('/')),
      original.slice(1).map(link => dir + '/' + link.split('](')[1].slice(0, -1)));
    assert.doesNotMatch(text, /^## (Installation|Development|Branches)$|<details|<summary|^> \[!|\]\((?!https:)/m);
    assert.equal(text.match(/^## Links$/gm)?.length, 1);
    const footer = text.split('## Links\n')[1];
    assert.ok(footer.includes('[' + name + ' on GitHub](https://github.com/CTravkin/DSN_Windhawk_Mods/'));
    assert.ok(footer.includes('/' + dir));
    assert.ok(footer.includes('[DSN Windhawk Mods](https://github.com/CTravkin/DSN_Windhawk_Mods/blob/main/README.md)'));
    assert.equal(text.match(/!\[.+?\]\(https:\/\/raw\.githubusercontent\.com\/CTravkin\/DSN_Windhawk_Mods\/[a-f0-9]{40}\//g)?.length, 1);
    const guide = read(dir + '/README.md');
    const headings = guide.match(/^## .+$/gm).filter(h => !['## Installation', '## Development', '## Branches', '## Links'].includes(h));
    headings.push('## Links');
    assert.deepEqual(text.match(/^## .+$/gm), headings);
  });
}

const id = 'explorer-item-pins';
const dir = 'Explorer_Item_Pins';
const guide = read(dir + '/README.md');
const source = modSource(dir, id);

test('keep all translations in source order and support regional language tags', () => {
  const nav = '[Tiếng Việt](README.vi.md) · [Русский](README.ru.md) · [Português](README.pt-BR.md)';
  const input = guide.replace('[Русский](README.ru.md)', nav);
  const files = ['README.vi.md', 'README.ru.md', 'README.pt-BR.md'];
  const target = 'https://github.com/CTravkin/DSN_Windhawk_Mods/blob/main/' + dir + '/';
  assert.equal(renderCatalog(id, input, files).split('\n')[2], '**English** · ' + nav.replaceAll('](', '](' + target));
  assert.throws(() => renderCatalog(id, input, files.slice(1)), /missing/);
  for (const bad of ['README.ru.md', '../README.vi.md', 'https://example.org/README.vi.md'])
    assert.throws(() => renderCatalog(id, input.replace('README.vi.md', bad), files), /translation/);
});

test('project-specific details survive conversion', () => {
  const pins = catalogReadme(id);
  assert.ok(pins.includes('`pins-<SID>.json`'));
  assert.doesNotMatch(pins, /\[!\[/);
  const cursor = catalogReadme('cursor-scheme-extension');
  assert.match(cursor, /> \*\*Important\*\*\n>\n> Enable both the source/);
  assert.match(cursor, /\*\*How automatic colors and contrast work\*\*/);
  assert.match(cursor, /prohibition symbol is always red/);
  assert.match(catalogReadme('windows-border-switch'), /\*\*Mods that control the same properties\*\*[\s\S]+Windows 11 Taskbar Styler/);
  assert.match(catalogReadme('quick-link-menu'), /ARM64 checks cover native builds[\s\S]+Automatic icon selection/);
});

test('exclude complete sections but keep later headings, fenced examples, existing links and warnings', () => {
  const extra = [
    '## Branches', '', '### Local', 'omit me', '~~~', '## Data', '~~~', '',
    '## Links', '', '[Guide](https://example.org/guide)', '',
    '<details open>', '<summary>More</summary>', '', '> [!WARNING]', '> Keep this.', '', '</details>', '',
    '```md', '## Development', '```', '', '## Credits and licenses', 'Credit.',
  ].join('\n');
  const text = renderCatalog(id, guide + '\n' + extra);
  assert.doesNotMatch(text, /omit me|### Local|<details>/);
  assert.equal(text.match(/^## Links$/gm).length, 1);
  assert.match(text, /## Credits and licenses\nCredit\.\n\n## Links\n\n\[Guide\]\(https:\/\/example.org\/guide\)/);
  assert.match(text, /\*\*More\*\*\n\n> \*\*Warning\*\*\n>\n> Keep this\./);
  assert.ok(text.includes('```md\n## Development\n```\n\n- [Explorer Item Pins on GitHub]'));
  assert.ok(text.endsWith('- [DSN Windhawk Mods](https://github.com/CTravkin/DSN_Windhawk_Mods/blob/main/README.md)'));
});

test('reject damaged or unsupported source instead of emitting broken markup', () => {
  for (const value of ['*/', '<div>', '[bad](local.png)', '![extra](https://example.org/img)', '> [!TYPO]', '<details>', '~~~']) {
    assert.throws(() => renderCatalog(id, guide + '\n## Data\n' + value));
  }
  const text = catalogReadme(id);
  for (const broken of [source + begin, source.replace(end, ''), source.replace('@author', '@other'),
    source.replace(begin, begin + '*/\nint x;\n/*'), source.replace('@id', '@other')]) {
    assert.throws(() => replaceCatalog(id, broken, text));
  }
});

test('check is read-only, validation precedes writes, sync is idempotent and byte-local', t => {
  const folder = mkdtempSync(join(tmpdir(), 'dsn-catalog-'));
  t.after(() => rmSync(folder, { recursive: true, force: true }));
  const base = pathToFileURL(folder + sep);
  const put = (path, data) => writeFileSync(new URL(dir + '/' + path, base), data);
  mkdirSync(join(folder, dir, 'Mod'), { recursive: true });
  mkdirSync(join(folder, dir, 'Assets', 'Screenshots'), { recursive: true });
  const image = 'Assets/Screenshots/Overview.png';
  put(image, readFileSync(new URL(dir + '/' + image, root)));
  put('README.ru.md', 'Russian guide');
  put('README.md', guide.replace('## Usage', '## Usage\n\nNew guide text.'));
  const target = 'Mod/' + id + '.wh.cpp';
  const get = () => readFileSync(new URL(dir + '/' + target, base), 'utf8');
  const original = '\uFEFF' + source.replaceAll('\n', '\r\n');
  put(target, original);
  assert.throws(() => syncCatalog([id, '--check'], base), /Outdated/);
  assert.throws(() => syncCatalog([id, 'unknown'], base), /Unknown/);
  assert.equal(get(), original);
  assert.deepEqual(syncCatalog([id], base), [id]);
  const expected = original.replace('## Usage\r\n', '## Usage\r\n\r\nNew guide text.\r\n');
  assert.equal(get(), expected);
  assert.deepEqual(syncCatalog([id, '--check'], base), []);
  assert.deepEqual(syncCatalog([id], base), []);
  assert.deepEqual(readdirSync(join(folder, dir, 'Mod')), [id + '.wh.cpp']);
  const damaged = Buffer.concat([Buffer.from(original), Buffer.from([0xff])]);
  put(target, damaged);
  assert.throws(() => syncCatalog([id], base), /utf-8/i);
  assert.deepEqual(readFileSync(new URL(dir + '/' + target, base)), damaged);
  put(target, expected);
  put(image, 'unexpected image');
  assert.throws(() => syncCatalog([id], base), /preview/);
  assert.equal(get(), expected);
});
