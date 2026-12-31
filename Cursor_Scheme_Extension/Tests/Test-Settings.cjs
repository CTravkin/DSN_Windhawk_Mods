const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
process.on('uncaughtException', error => { console.error(error.message); process.exit(1); });
const root = path.resolve(__dirname, '../..');
const source = fs.readFileSync(path.join(root, 'Cursor_Scheme_Extension/Mod/cursor-scheme-extension.wh.cpp'), 'utf8');
const bundlePath = 'C:/Program Files/Windhawk/UI/resources/app/extensions/windhawk/dist/extension.js';
let bundle = fs.readFileSync(bundlePath, 'utf8');
const at = bundle.indexOf('extractInitialSettingsRaw(');
const className = /^class (\w+)/.exec(bundle.slice(bundle.lastIndexOf('class ', at)))[1];
const marker = 'Ap.viewType="windhawk.sidebar"';
assert(bundle.includes(marker), 'Installed Windhawk bundle changed');
bundle = bundle.replace(marker, `${marker};globalThis.parserClass=${className}`);
const stub = new Proxy(function () {}, {
  get(target, key) {
    if (key === Symbol.toPrimitive) return () => '';
    if (key === 'prototype') return target.prototype;
    return stub;
  },
  apply() { return stub; }
});
const hostProcess = Object.create(process);
hostProcess.dlopen = module => { module.exports = stub; };
const context = { module: { exports: {} }, exports: {}, process: hostProcess, Buffer, console, setTimeout, clearTimeout, setImmediate, clearImmediate,
  URL, URLSearchParams, TextEncoder, TextDecoder,
  __dirname: path.dirname(bundlePath),
  require(name) { return name === 'vscode' ? stub : require(name); } };
context.global = context;
try { vm.runInNewContext(bundle, context, { filename: bundlePath, timeout: 10000 }); }
catch (error) { console.error(error.message); process.exit(1); }
const parser = new context.parserClass('C:/ProgramData/Windhawk');
const locales = ['en', 'ru-ru', 'es-es', 'de-de', 'pt-br', 'zh-cn'];
const expectedTargets = ['windows', 'office', 'chromium', 'gecko', 'qt', 'vcl', 'other', 'excludedApplications'];
const expectedCursors = ['arrow', 'link', 'help', 'unavailable', 'input', 'movement', 'scroll'];
const expectedSmoothing = ['autoscrollOrigin', 'autoscrollArrows', 'selectionArrows'];
const expectedParameters = ['activePercent', 'idlePercent', 'idleDelaySeconds', 'idleTransitionMs', 'restoreDurationMs'];
const expectedPointerTypes = ['normal', 'inputAndSelection', 'linksAndButtons', 'moveAndResize', 'autoscroll', 'busyAndUnavailable'];
const expectedSystemSelectorNames = {
  en: ['Location Select', 'Person Select'],
  'ru-ru': ['«Выбор расположения»', '«Выбор человека»'],
  'es-es': ['«Seleccionar ubicación»', '«Seleccionar persona»'],
  'de-de': ['„Standortauswahl“', '„Personenauswahl“'],
  'pt-br': ['“Seleção de Localização”', '“Seleção de Pessoa”'],
  'zh-cn': ['“位置选择”', '“个人选择”'],
};
const extrasNotes = new Set();
for (const locale of locales) {
  const settings = parser.extractInitialSettings(source, locale);
  assert.equal(JSON.stringify(settings.map(x => x.key)),
    JSON.stringify(['targets', 'cursors', 'indicators', 'smoothing', 'transparencyEnabled', 'transparency', 'extras']));
  const [targets, , indicators, smoothing, master, transparency, extras] = settings;
  const vcl = targets.value.find(x => x.key === 'vcl');
  assert(vcl.value && vcl.description.includes('Total Commander') && vcl.description.includes('FL Studio'), locale);
  assert.equal(indicators.value.map(x => x.key).join(), 'move,copy,link,sheets,rotate,formatPainter,contextMenu,handHelp,handBlocked,anchor,disc,parameters');
  assert(indicators.value.slice(0, -1).every(x => x.value === true && x.description));
  const [backplate, color] = indicators.value.at(-1).value;
  assert.equal(backplate.key, 'backplate');
  assert.equal(backplate.value, false);
  assert(backplate.description);
  for (const field of color.value) {
    assert.equal(field.value, 'auto');
    const lines = field.description.split(/\r?\n/);
    assert.equal(lines.length, 2, locale + ' ' + field.key);
    assert.match(lines[0], /^auto — \S/);
    assert(lines[1].trim() && !/[.。]/.test(field.description), locale + ' ' + field.key);
  }
  assert.equal(new Set(color.value.map(x => x.description)).size, 3);
  assert.equal(color.value.map(x => x.key).join(), 'icon,background,outline');
  const legend = color.description.split(/\r?\n/);
  assert.equal(legend.map(line => line.split(' — ')[0]).join(),
    'cursor,cursorAccent,outline,accent,highlight,#RRGGBB', locale);
  assert(!color.description.includes('auto'));
  if (locale === 'ru-ru') {
    assert.equal(indicators.value.at(-1).description, 'Общие настройки внешнего вида индикаторов');
    assert.equal(color.value[2].name, 'Контур');
    assert.equal(legend[2], 'outline — цвет контура курсора');
    assert.equal(legend[4], 'highlight — цвет выделения Windows');
  }
  assert.equal(extras.value.length, 1);
  assert.equal(extras.value[0].key, 'fixLocationAndPerson');
  assert.equal(extras.value[0].value, true);
  for (const name of expectedSystemSelectorNames[locale]) assert(extras.value[0].name.includes(name), name);
  assert(extras.description);
  extrasNotes.add(extras.description);
  const groups = settings[1].value.slice(4);
  assert.deepEqual(groups.map(x => x.key).join(), 'input,movement,scroll');
  assert.equal(groups[0].value.map(x => x.key).join(), 'text,pen,precision,marginSelection,selectionArrows,cell');
  assert.equal(groups[1].value.map(x => x.key).join(), 'move,resize,splitters,pages,special');
  assert.equal(groups[2].value.map(x => x.key).join(), 'origin,direction');
  const types = [...settings[1].value.slice(0, 4), ...groups.flatMap(x => x.value)];
  assert.equal(types.length, 17);
  for (const field of types) {
    assert.equal(field.value, !['cell','special'].includes(field.key), field.key);
    assert(field.description);
  }
  assert.equal(master.value, false);
  assert(master.name && master.description);
  for (const [group, expected] of [[settings[0], expectedTargets], [settings[1], expectedCursors], [smoothing, expectedSmoothing],
    [transparency, [...expectedParameters, 'pointerTypes']], [transparency.value[5], expectedPointerTypes]]) {
    assert.equal(JSON.stringify(group.value.map(x => x.key)), JSON.stringify(expected));
  }
  assert(transparency.value.slice(0, 5).every(setting => typeof setting.value === 'number'));
  assert.equal(transparency.name, ' ');
  if (locale === 'en') {
    assert.equal(transparency.value[0].description, 'Cursor transparency during mouse movement, clicks, and scrolling (100% hides the cursor)');
    assert.equal(transparency.value[1].description, 'The transparency the cursor transitions to after the idle delay');
  }
  if (locale === 'ru-ru') {
    assert.equal(master.name, 'Прозрачность');
    assert.equal(master.description, 'При 0% указатель полностью виден, при 100% скрыт. Настройки не применяются к исключенным приложениям');
    assert.equal(transparency.value[0].name, 'При активности (%)');
    assert.equal(transparency.value[0].description, 'Прозрачность курсора при движении мыши, кликах и прокрутке (при 100% курсор скрыт)');
    assert.equal(transparency.value[1].name, 'При бездействии (%)');
    assert.equal(transparency.value[1].description, 'Прозрачность, к которой курсор переходит после паузы');
    assert.equal(transparency.value[2].description, 'Время без движения мыши, кликов и прокрутки до начала бездействия');
    assert.equal(transparency.value[3].description, 'Время изменения прозрачности после перехода к бездействию, 0 — мгновенно');
    assert.equal(transparency.value[4].description, 'Время возврата к значению «При активности», 0 — мгновенно');
    assert.equal(transparency.value[5].name, 'Типы указателей');
  }
  const metadata = parser.extractMetadata(source, locale);
  assert.match(metadata.version, /^\d+\.\d+\.\d+$/);
  assert(metadata.description && metadata.description.length < 250);
}
assert.equal(extrasNotes.size, locales.length);
const raw = parser.extractInitialSettingsRaw(source);
const suffixes = ['', ':ru-RU', ':es-ES', ':de-DE', ':pt-BR', ':zh-CN'];
let localizedItems = 0;
function check(items) {
  for (const item of items) {
    const key = Object.keys(item).find(x => !x.startsWith('$'));
    for (const field of ['$name', ...(Object.hasOwn(item, '$description') ? ['$description'] : [])]) {
      if (key === 'transparency' && field === '$name') {
        assert.equal(item[field], ' ');
      } else {
        for (const suffix of suffixes) assert.equal(typeof item[field + suffix], 'string', `${key} ${field}${suffix}`);
      }
    }
    localizedItems++;
    if (Array.isArray(item[key]) && typeof item[key][0] === 'object') check(item[key]);
  }
}
check(raw);
const engine = parser.extractInitialSettingsForEngine(source);
assert.equal(Object.keys(engine).length, 56);
assert.equal(engine['targets.other'], 1);
assert.equal(engine['targets.vcl'], 1);
assert.equal(engine['indicators.parameters.color.outline'], 'auto');
assert.equal(engine['cursors.unavailable'], 1);
assert.equal(engine['indicators.parameters.backplate'], 0);
assert.equal(engine['extras.fixLocationAndPerson'], 1);
assert(Object.hasOwn(engine, 'cursors.input.selectionArrows'));
assert(!Object.hasOwn(engine, 'cursors.downSelection'));
const transparencyDefaults = {
  activePercent: 0,
  idlePercent: 90,
  idleDelaySeconds: 15,
  idleTransitionMs: 1000,
  restoreDurationMs: 200,
  'pointerTypes.normal': 1,
  'pointerTypes.inputAndSelection': 1,
  'pointerTypes.linksAndButtons': 1,
  'pointerTypes.moveAndResize': 0,
  'pointerTypes.autoscroll': 0,
  'pointerTypes.busyAndUnavailable': 1,
};
assert.equal(engine.transparencyEnabled, 0);
for (const [key, value] of Object.entries(transparencyDefaults)) {
  assert.equal(engine[`transparency.${key}`], value, key);
}
for (const [key, value] of Object.entries(engine)) {
  if (key.startsWith('indicators.parameters.')) {
    assert.equal(value, key.endsWith('.backplate') ? 0 : 'auto');
    continue;
  }
  if (expectedParameters.some(parameter => key === `transparency.${parameter}`)) continue;
  assert(key.endsWith('[0]') ? typeof value === 'string' : value === 0 || value === 1, key);
}
console.log(JSON.stringify({ locales: locales.length, localizedItems, engineSettings: Object.keys(engine).length, result: 'PASS' }));
