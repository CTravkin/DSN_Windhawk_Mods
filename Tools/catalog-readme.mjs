// Build the catalog comment for original DSN mods. Third-party descriptions
// belong to their authors, even when the fork has its own English README.
import { createHash, randomUUID } from 'node:crypto';
import { closeSync, openSync, readdirSync, readFileSync, renameSync, unlinkSync, writeFileSync } from 'node:fs';
import { fileURLToPath, pathToFileURL } from 'node:url';

const root = new URL('../', import.meta.url);
const repo = 'https://github.com/CTravkin/DSN_Windhawk_Mods';
const raw = 'https://raw.githubusercontent.com/CTravkin/DSN_Windhawk_Mods';
const mods = {
  'explorer-item-pins': {
    dir: 'Explorer_Item_Pins', image: 'Assets/Screenshots/Overview.png',
    revision: 'a4b7884a9c9e0be1694adcc9f3e7d2ec18b2d564', blob: 'a527b89918b9403226451eca0001458337da1e4c',
  },
  'windows-border-switch': {
    dir: 'Windows_Border_Switch', image: 'Assets/Screenshots/Border_Comparison.png',
    revision: '4e0510c571d3dc00c3d51a865178549b955f5c15', blob: 'd980778bbd8b3080e7173fa4a9d551046c06c15a',
  },
  'cursor-scheme-extension': {
    dir: 'Cursor_Scheme_Extension', image: 'Assets/Previews/Comparison.png',
    revision: '54643ae2951a3c61d5214d6f82bfd921ba6e2f2d', blob: '776a7c4f688846aae930a016e9c0d3c828945e9c',
    // Both guides in the published cursor release are versioned too.
    guides: '54643ae2951a3c61d5214d6f82bfd921ba6e2f2d',
  },
  'quick-link-menu': {
    dir: 'Quick_Link_Menu', image: 'Assets/Previews/Comparison.png',
    revision: 'd27a5e00773facd816fe6f4fdf230e6aef37e025', blob: 'e2c1fb796bd685f1cbb71f79530610309f169a2c',
  },
};

function settings(id) {
  if (!Object.hasOwn(mods, id)) throw new Error('Unknown DSN mod: ' + id);
  return mods[id];
}

const omit = new Set(['Installation', 'Development', 'Branches']);

function languageLinks(id, nav, guide, translations) {
  const parts = (nav ?? '').split(' · ');
  if (parts.shift() !== '**English**' || parts.pop() !== '[DSN Windhawk Mods](../README.md)')
    throw new Error(id + ': check the language navigation');
  const seen = new Set();
  const links = parts.map(part => {
    const match = part.match(/^\[([^\[\]<>]+)\]\((README\.[a-z]{2,3}(?:-[a-zA-Z0-9]{2,8})*\.md)\)$/);
    if (!match || seen.has(match[2].toLowerCase()) || (translations && !translations.includes(match[2])))
      throw new Error(id + ': invalid, missing or duplicate translation: ' + part);
    seen.add(match[2].toLowerCase());
    return '[' + match[1] + '](' + guide + '/' + match[2] + ')';
  });
  return ['**English**', ...links].join(' · ');
}

// Only the project README dialect is supported. Reject unexpected markup
// instead of publishing raw HTML, dangling paths or a broken C++ comment.
export function renderCatalog(id, markdown, translations) {
  const { dir, image, revision, guides } = settings(id);
  const [title, space, nav, ...lines] = markdown.replace(/\r\n/g, '\n').split('\n');
  if (!title.startsWith('# ') || space) throw new Error(id + ': check the title');
  const preview = raw + '/' + revision + '/' + dir + '/' + image;
  const guide = repo + '/blob/' + (guides ?? 'main') + '/' + dir;
  const modLink = guides ? guide + '/README.md' : repo + '/tree/main/' + dir;
  const body = [title, '', languageLinks(id, nav, guide, translations)];
  const links = [
    '- [' + title.slice(2) + ' on GitHub](' + modLink + ')',
    '- [DSN Windhawk Mods](' + repo + '/blob/main/README.md)',
  ];
  const existingLinks = [];
  let output = body;
  let skip = false, fence = '', details = false, images = 0, hasLinks = false;
  for (let line of lines) {
    const marker = line.match(/^ {0,3}(```+|~~~+)/)?.[1];
    if (fence || marker) {
      if (!fence) fence = marker;
      else if (marker?.startsWith(fence) && line.trim() === marker) fence = '';
      if (!skip) output.push(line);
      continue;
    }
    const heading = line.match(/^## +(.+?)\s*$/)?.[1];
    if (heading) {
      if (details) throw new Error(id + ': section inside details');
      skip = omit.has(heading);
      output = body;
      if (heading === 'Links') {
        if (hasLinks) throw new Error(id + ': duplicate Links');
        hasLinks = true;
        output = existingLinks;
        continue;
      }
    }
    if (skip) continue;
    if (/^<details(?: open)?>$/.test(line) && !details) {
      details = true;
      continue;
    }
    if (line === '</details>' && details) {
      details = false;
      if (output.at(-1) === '') output.pop();
      continue;
    }
    if (details) line = line.replace(/^<summary>(.+)<\/summary>$/, '**$1**');
    const alert = line.match(/^> \[!(NOTE|TIP|IMPORTANT|WARNING|CAUTION)\]$/);
    if (alert) {
      const type = alert[1];
      output.push('> **' + type[0] + type.slice(1).toLowerCase() + '**', '>');
      continue;
    }
    // Explorer's GitHub screenshot links to itself. Windhawk needs just the image.
    const linked = line.match(/^\[(!\[.*?\]\(([^)]+)\))\]\(\2\)$/);
    if (linked) line = linked[1];
    if (line.startsWith('![') && line.endsWith('](' + image + ')')) {
      line = line.replace('](' + image + ')', '](' + preview + ')');
      images++;
    }
    const prose = line.replace(/`[^`]*`/g, '');
    if (/<\/?[a-z!]|^> \[!|\[\^|\]\((?!https:\/\/)|^\s*\[[^\]]+\]:/i.test(prose) ||
        (prose.includes('![') && !prose.endsWith('](' + preview + ')')))
      throw new Error(id + ': unsupported catalog markup: ' + line);
    output.push(line);
  }
  if (fence || details || images !== 1) throw new Error(id + ': check code fences, details and preview');
  const extra = existingLinks.join('\n').trim();
  const result = [body.join('\n').trimEnd(), '## Links', extra, links.join('\n')]
    .filter(Boolean).join('\n\n');
  if (result.includes('*/') || result.includes('==WindhawkMod') || result.includes('==/WindhawkMod'))
    throw new Error(id + ': unsafe comment delimiter');
  return result;
}

const utf8 = new TextDecoder('utf-8', { fatal: true, ignoreBOM: true });
const readText = file => utf8.decode(readFileSync(file));

export function catalogReadme(id, base = root) {
  const { dir, image, blob } = settings(id);
  const bytes = readFileSync(new URL(dir + '/' + image, base));
  const actual = createHash('sha1').update('blob ' + bytes.length + '\0').update(bytes).digest('hex');
  if (actual !== blob) throw new Error(id + ': publish the new preview and update its revision and blob');
  const folder = new URL(dir + '/', base);
  const files = readdirSync(folder, { withFileTypes: true }).filter(f => f.isFile()).map(f => f.name);
  return renderCatalog(id, readText(new URL('README.md', folder)), files);
}

// Preserve every byte outside the description, including a BOM and line endings.
export function replaceCatalog(id, source, readme) {
  const begin = '// ==WindhawkModReadme==';
  const end = '// ==/WindhawkModReadme==';
  const start = source.indexOf(begin);
  const stop = source.indexOf(end);
  if (start < 0 || stop < start || start !== source.lastIndexOf(begin) || stop !== source.lastIndexOf(end))
    throw new Error(id + ': expected one README block');
  const header = source.slice(0, start);
  if (header.match(/^\/\/ @id\s+(\S+)/m)?.[1] !== id ||
      header.match(/^\/\/ @author\s+(.+)$/m)?.[1] !== 'CTravkin' ||
      readme.split('\n')[0] !== '# ' + header.match(/^\/\/ @name\s+(.+)$/m)?.[1])
    throw new Error(id + ': mod metadata does not match README');
  const block = source.slice(start + begin.length, stop);
  const eol = block.startsWith('\r\n') ? '\r\n' : '\n';
  if (!block.startsWith(eol + '/*' + eol) || !block.endsWith(eol + '*/' + eol) ||
      block.indexOf('*/') !== block.length - eol.length - 2)
    throw new Error(id + ': malformed README comment');
  return header + begin + eol + '/*' + eol + readme.replaceAll('\n', eol) + eol + '*/' + eol + source.slice(stop);
}

// A failed write or rename leaves the original standalone source intact.
function replaceFile(file, text) {
  const temp = fileURLToPath(file) + '.' + randomUUID() + '.tmp';
  const fd = openSync(temp, 'wx');
  try {
    try {
      writeFileSync(fd, text);
    } finally {
      closeSync(fd);
    }
    renameSync(temp, file);
  } catch (error) {
    unlinkSync(temp);
    throw error;
  }
}

export function syncCatalog(args, base = root) {
  const check = args.includes('--check');
  const ids = args.filter(arg => arg !== '--check');
  // Validate the entire selection before changing any of the standalone files.
  const changes = (ids.length ? [...new Set(ids)] : Object.keys(mods)).map(id => {
    const file = new URL(settings(id).dir + '/Mod/' + id + '.wh.cpp', base);
    const before = readText(file);
    return { id, file, before, after: replaceCatalog(id, before, catalogReadme(id, base)) };
  }).filter(entry => entry.before !== entry.after);
  if (check && changes.length) throw new Error('Outdated catalog text: ' + changes.map(c => c.id).join(', '));
  for (const { file, after } of changes) replaceFile(file, after);
  return changes.map(c => c.id);
}

if (process.argv[1] && pathToFileURL(process.argv[1]).href === import.meta.url) {
  const updated = syncCatalog(process.argv.slice(2));
  console.log(updated.length ? 'Updated: ' + updated.join(', ') : 'Catalog descriptions are current');
}
