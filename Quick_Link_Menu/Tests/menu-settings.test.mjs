import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import test from 'node:test';

const source = readFileSync(new URL('../Mod/quick-link-menu.wh.cpp', import.meta.url), 'utf8');
const catalog = JSON.parse(readFileSync(new URL('../Mod/Source/Catalog.json', import.meta.url), 'utf8'));
const lines = source.split('// ==WindhawkModSettings==')[1].split('// ==/WindhawkModSettings==')[0].split(/\r?\n/);
const locales = ['', ':ru-RU', ':es-ES', ':de-DE', ':pt-BR', ':zh-CN'];

test('catalog keeps shared README sections and the visible power warning', () => {
  const text = source.split('// ==WindhawkModReadme==')[1].split('// ==/WindhawkModReadme==')[0];
  assert.deepEqual(text.match(/^## .+$/gm), ['## Features', '## System requirements', '## Usage', '## Links']);
  assert.match(text, /^> \*\*Warning\*\*\r?\n>\r?\n> .*shuts down Windows/m);
  assert.match(text, /^\*\*Automatic icon selection\*\*$/m);
  assert.match(text, /touch, and pen input/);
  assert.match(text, /\/[a-f0-9]{40}\/Quick_Link_Menu\/Assets\/Previews\/Comparison\.png/);
  assert.doesNotMatch(text, /<details|<summary|\[!|\[\^|\]\((?!https:\/\/)/);
});

function setting(group, key, value) {
  const groupLine = lines.indexOf(`- ${group}:`);
  assert.ok(groupLine >= 0, `Missing ${group}`);
  const end = lines.findIndex((line, index) => index > groupLine && line.startsWith('- '));
  const block = lines.slice(groupLine + 1, end >= 0 ? end : undefined);
  if (!key) return block.filter((line) => /^  \$/.test(line));
  const start = block.indexOf(`  - ${key}: ${value}`);
  assert.ok(start >= 0, `Missing ${group}.${key} with default ${value}`);
  const next = block.findIndex((line, index) => index > start && !line.startsWith('    '));
  return block.slice(start + 1, next >= 0 ? next : undefined);
}

for (const [group, key, value, title, hint] of [
  ['general', null, null, 'Общие настройки', 'Глобальные параметры меню и команд'],
  ['general', 'submenuHover', 'immediate', 'Раскрытие подменю', 'Определяет, как открывается список дополнительных команд из основного меню'],
  ['general', 'quickLaunchKeys', 'none', 'Клавиши быстрого запуска', 'Подчеркнутые буквы из штатного меню Win+X позволяют запускать команды, выделять пункты или открывать подменю'],
  ['general', 'shiftAsAdmin', true, 'Запуск от имени администратора', 'При удержании Shift команда запускается с правами администратора'],
  ['general', 'hideAdminCommands', false, 'Скрытие команд администратора', 'Если выполнение команды запрещено текущему пользователю или повышение прав запрещено, она скрывается'],
  ['general', 'showHandCursor', true, 'Индикация активных команд', 'При наведении на область, нажатие в которой выполняет команду, указатель принимает форму руки'],
  ['startButton', null, null, 'Кнопка «Пуск»', 'Действия кнопок мыши и внешний вид значка на панели задач'],
  ['startButton', 'leftClick', false, 'Меню Win+X по левому клику', 'Открытие меню быстрых ссылок нажатием левой кнопки мыши, а меню «Пуск» — правой'],
  ['startButton', 'icon', 'default', 'Значок кнопки «Пуск»', 'Стилизация логотипа Windows под букву X'],
  ['commandOptions', null, null, 'Особые настройки', 'Дополнительные параметры конкретных команд'],
  ['commandOptions', 'terminalAsAdmin', false, 'Терминал от имени администратора', 'Изменение взаимного расположения команд «Терминал» и «Терминал (Администратор)»'],
  ['commandOptions', 'primaryPowerAction', 'shutdown', 'Завершение работы', 'Нажатие на список способов завершения работы выполняет выбранное действие'],
]) {
  test(`${[group, key].filter(Boolean).join('.')} has a label and hint in six languages`, () => {
    const block = setting(group, key, value);
    for (const annotation of ['$name', '$description']) {
      for (const locale of locales) {
        const prefix = `${' '.repeat(key ? 4 : 2)}${annotation}${locale}: `;
        const entry = block.find((line) => line.startsWith(prefix));
        assert.ok(entry, `Missing ${annotation}${locale}`);
        const text = JSON.parse(entry.slice(prefix.length));
        assert.ok(text.trim());
        if (locale === ':ru-RU') assert.equal(text, annotation === '$name' ? title : hint);
      }
    }
  });
}

test('Start button settings keep the agreed order and Russian option names', () => {
  const first = lines.indexOf('- startButton:');
  assert.ok(first > lines.indexOf('- general:') && first < lines.indexOf('- commandOptions:'));
  const group = lines.slice(first, lines.indexOf('- commandOptions:'));
  assert.deepEqual(group.filter(line => line.startsWith('  - ')), ['  - leftClick: false', '  - icon: default']);
  const start = group.indexOf('    $options:ru-RU:');
  assert.deepEqual(group.slice(start + 1, start + 4), [
    '      - default: "По умолчанию"', '      - cutouts: "Вырезы"', '      - rotation: "Поворот"',
  ]);
});

test('Terminal defaults to a normal launch with Shift available and the admin row hidden', () => {
  setting('general', 'shiftAsAdmin', true);
  setting('commandOptions', 'terminalAsAdmin', false);
  setting('administration', 'terminalVisible', true);
  const start = lines.indexOf('  - terminal:');
  assert.ok(start > lines.indexOf('- administration:'));
  const terminal = lines.slice(start + 1, lines.findIndex((line, index) => index > start && !line.startsWith('    ')));
  assert.ok(terminal.includes('    - terminalAdmin: false'));
  assert.ok(terminal.includes('    - powershell: true'));
});

test('the section title and description belong to the top-level switch', () => {
  for (const group of ['windowsSettings', 'controlPanel', 'administration', 'commands', 'commandOverrides', 'additional', 'placement']) {
    const start = lines.indexOf(`- ${group}Enabled: true`);
    assert.ok(start >= 0, `${group} needs a top-level switch enabled by default`);
    const end = lines.indexOf(`- ${group}:`);
    assert.equal(end, lines.findIndex((line, index) => index > start && line.startsWith('- ')));
    const block = lines.slice(start + 1, end);
    for (const annotation of ['$name', '$description']) {
      for (const locale of locales) {
        const prefix = `  ${annotation}${locale}: `;
        const line = block.find((entry) => entry.startsWith(prefix));
        assert.ok(line && JSON.parse(line.slice(prefix.length)).trim(), `${group} ${prefix}`);
      }
    }
    assert.deepEqual(setting(group, null), ['  $name: " "']);
  }
});

test('the mod description is present in six languages and uses the approved Russian text', () => {
  const metadata = source.split('// ==/WindhawkMod==')[0].split(/\r?\n/);
  for (const locale of locales) {
    const prefix = `// @description${locale} `;
    const entry = metadata.find((line) => line.startsWith(prefix));
    assert.ok(entry?.slice(prefix.length).trim());
    if (locale === ':ru-RU') {
      assert.equal(entry.slice(prefix.length).trim(), 'Кастомизация и расширение возможностей меню Win+X (правый клик по кнопке «Пуск»)');
    }
  }
});

test('command settings omit the removed task dialog', () => {
  assert.ok(!lines.some((line) => /^\s*- createTask:/.test(line)));
});

for (const [group, key, value, options] of [
  ['general', 'submenuHover', 'immediate', ['immediate', 'delayed', 'arrow', 'click']],
  ['general', 'quickLaunchKeys', 'none', ['none', 'visible', 'all']],
  ['startButton', 'icon', 'default', ['default', 'cutouts', 'rotation']],
  ['commandOptions', 'primaryPowerAction', 'shutdown', ['none', 'lock', 'signOut', 'sleep', 'hibernate', 'shutdown', 'restart']],
]) {
  test(`${group}.${key} exposes every option in every language`, () => {
    const block = setting(group, key, value);
    for (const locale of locales) {
      const start = block.indexOf(`    $options${locale}:`);
      assert.ok(start >= 0);
      const entries = block.slice(start + 1, start + 1 + options.length);
      assert.deepEqual(entries.map((line) => line.trim().split(': ')[0]), options.map((option) => `- ${option}`));
      assert.ok(entries.every((line) => JSON.parse(line.trim().split(': ')[1]).trim()));
    }
  });
}

test('Russian section descriptions use the approved wording', () => {
  for (const value of [
    'Программы для управления системой, диагностика и терминалы',
    'Разделы и страницы стандартного приложения «Параметры»',
    'Категории и окна классической панели управления',
  ]) assert.ok(lines.includes(`  $description:ru-RU: ${JSON.stringify(value)}`));
});

test('update power commands share their regular command settings', () => {
  const power = catalog.find((group) => group.id === 'commands').rows.find((row) => row.id === 'power');
  assert.deepEqual(power.children.filter((entry) => entry.updateCaptions).map((entry) =>
    [entry.id, entry.updateCaptions]), [
    ['shutdown', [3026, 3150]],
    ['restart', [3030, 3152]],
  ]);
  const options = setting('commandOptions', 'primaryPowerAction', 'shutdown');
  assert.ok(options.includes('      - none: "None"'));
  assert.ok(!lines.some((line) => /- (updateShutdown|updateRestart):/.test(line)));
});

test('File Explorer and its options both use the outline glyph', () => {
  const items = catalog.flatMap(section => section.rows.flatMap(row => [row, ...row.children]));
  for (const id of ['explorer', 'explorer_options']) {
    assert.equal(items.find(item => item.uid === id)?.glyph, 'ec50');
  }
});

test('additional commands use independent empty fields and a localized launch group', () => {
  const block = lines.slice(lines.indexOf('- additional:') + 1, lines.indexOf('- placementEnabled: true'));
  assert.deepEqual(block.filter(line => /^  (?:- |  |    )- /.test(line)),
    ['  - - id: ""', '    - name: ""', '    - icon: auto', '    - command:', '      - path: ""',
      '      - arguments: ""', '      - directory: ""']);
  for (const field of ['id','name','icon','command.path','command.arguments','command.directory'])
    assert.ok(source.includes('L"additional[%d].' + field + '"'));
  for (const suffix of locales) {
    const names = block.filter(line => line.trimStart().startsWith('$name' + suffix + ': "'))
      .map(line => JSON.parse(line.slice(line.indexOf('"')))).filter(name => name.trim());
    assert.equal(names.length, 7);
    if (suffix === ':ru-RU') assert.deepEqual(names,
      ['Идентификатор', 'Видимое имя', 'Значок', 'Путь', 'Аргументы', 'Рабочая папка', 'Команда']);
  }
});

test('layout rules use the same unambiguous catalog order in every locale', () => {
  const choices = catalog.flatMap(group => group.rows.filter(row => row.action !== 'power:menu')
    .flatMap(row => [row, ...row.children].map(entry => ({ group, row, entry }))));
  assert.equal(choices.length, 113);
  const ids = choices.map(({entry}) => entry.uid);
  assert.equal(new Set(ids).size, 113);
  assert.ok(ids.every(id => /^[a-z][a-z0-9_]*$/.test(id)));
  const start = lines.indexOf('- commandOverrides:');
  const placement = lines.indexOf('- placement:');
  assert.ok(start > lines.indexOf('- commands:') && placement > start);
  const end = lines.indexOf('- additionalEnabled: true');
  const layout = [...lines.slice(start + 1, end), ...lines.slice(lines.indexOf('- placementEnabled: true'))];
  const fields = block => block.filter(line => /^  (?:- |  |    )- /.test(line));
  assert.deepEqual(fields(lines.slice(start + 1, end)), ['  - - item: none', '    - name: ""', '    - icon: ""']);
  assert.deepEqual(fields(lines.slice(placement + 1)), ['  - - item: none', '    - custom: ""', '    - position: default',
    '    - related:', '      - item: none', '      - custom: ""', '    - separator: false']);
  assert.doesNotMatch(source, /L"layout(?:Enabled|\[)|^- layout(?:Enabled)?:/m);
  for (const key of ['commandOverridesEnabled', 'commandOverrides[%d].item', 'commandOverrides[%d].name',
    'placementEnabled', 'placement[%d].item', 'placement[%d].position', 'placement[%d].related.item', 'placement[%d].custom', 'placement[%d].related.custom',
    'placement[%d].separator']) assert.ok(source.includes('L"' + key + '"'), key);
  for (const [i, suffix] of locales.entries()) {
    const labels = key => layout.filter(line => line.trimStart().startsWith(key + suffix + ': "'))
      .map(line => JSON.parse(line.slice(line.indexOf('"')))).filter(name => name.trim());
    const names = labels('$name');
    const hints = labels('$description');
    assert.equal(names.length, 11);
    assert.equal(hints.length, 5);
    if (suffix === ':ru-RU') {
      assert.ok(lines.includes('  $name:ru-RU: "Настройка команд"'));
      assert.ok(lines.includes('  $description:ru-RU: "Изменение параметров предустановленных пунктов меню"'));
      assert.deepEqual(names, ['Команда', 'Видимое имя', 'Значок', 'Расположение', 'Предустановленная команда',
        'Дополнительная команда', 'Положение', 'Предустановленная команда', 'Дополнительная команда', 'Связанный пункт', 'Разделитель']);
      assert.deepEqual(hints, [
        'Первый знак & перед буквой или цифрой назначает клавишу быстрого запуска',
        "Поддерживаются системные имена, коды и пути к файлам\nauto — назначение по типу команды\nexplorer — иконка из Проводника\nnone — отображение без значка",
        'Изменение предустановленного положения основных и дополнительных команд',
        'Выбранный пункт игнорируется, если указан идентификатор дополнительной команды',
        'Устанавливается перед командой, если в этом месте нет разделителя',
      ]);
    }
    const lists = layout.flatMap((line, index) => {
      if (line.trimStart() !== `$options${suffix}:`) return [];
      const entries = [];
      for (const option of layout.slice(index + 1)) {
        const match = option.match(/^ {8,10}- (\w+): (.*)$/);
        if (!match) break;
        const [, id, value] = match;
        entries.push([id, JSON.parse(value)]);
      }
      return [entries];
    });
    assert.equal(lists.length, 4);
    assert.deepEqual(lists[0], lists[1]);
    assert.deepEqual(lists[0], lists[3]);
    assert.deepEqual(lists[2].map(([id]) => id), ['default', 'before', 'after', 'first', 'last']);
    if (suffix === ':ru-RU') assert.deepEqual(lists[2].map(([, name]) => name),
      ['По умолчанию', 'Перед пунктом', 'После пункта', 'В начало подменю', 'В конец подменю']);
    assert.deepEqual(lists[0].map(([id]) => id), ['none', ...ids]);
    assert.equal(new Set(lists[0].map(([, name]) => name)).size, 114);
    for (const [n, { group, row, entry }] of choices.entries()) {
      const name = entry.names[i];
      const repeated = choices.filter(x => x.row === x.entry && x.entry.names[i] === name).length > 1;
      assert.equal(lists[0][n+1][1], entry !== row ? row.names[i] + ' / ' + name :
        repeated ? name + ' (' + group.names[i] + ')' : name);
    }
  }
});
