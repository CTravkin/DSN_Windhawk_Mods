import { readFileSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

const localFile = (name) => fileURLToPath(new URL(name, import.meta.url));
// Keep the GitHub README authoritative. The catalog renders GitHub alerts
// and HTML literally and needs absolute URLs even for repository assets.
const repo = 'https://github.com/CTravkin/DSN_Windhawk_Mods/blob/main/Quick_Link_Menu';
const preview = 'https://raw.githubusercontent.com/CTravkin/DSN_Windhawk_Mods/d27a5e00773facd816fe6f4fdf230e6aef37e025/Quick_Link_Menu';
const readme = readFileSync(localFile('../README.md'), 'utf8').replace(/\r\n/g, '\n')
  .split(/(?=^## )/m)
  .filter(section => !/^## (Installation|Development|Branches)$/m.test(section))
  .join('')
  .replace(/^\*\*English\*\* · .*$/m, `**English** · [Русский](${repo}/README.ru.md) · [GitHub](${repo}/README.md)`)
  .replace('](Assets/Previews/Comparison.png)', `](${preview}/Assets/Previews/Comparison.png)`)
  .replace(/^<details>\n<summary>(.+)<\/summary>$/gm, '**$1**')
  .replace(/\n<\/details>\n/g, '')
  .replace(/^> \[!([A-Z]+)\]$/gm, (_, type) => '> **' + type[0] + type.slice(1).toLowerCase() + '**\n>')
  .trimEnd();
if (/<\/?\w|^> \[!|\[\^|\]\((?!https:\/\/)|\*\//m.test(readme)) {
  throw new Error('Unsupported markup or link in Windhawk README');
}

const blocks = JSON.parse(readFileSync(localFile('../Mod/Source/Catalog.json'), 'utf8'));
const source = readFileSync(localFile('../Mod/Source/QuickLinkMenu.cpp'), 'utf8').replace(/\r\n/g, '\n');
const availability = readFileSync(localFile('../Mod/Source/Availability.h'), 'utf8').replace(/\r\n/g, '\n').trimEnd();
const powerActions = readFileSync(localFile('../Mod/Source/PowerActions.h'), 'utf8').replace(/\r\n/g, '\n').trimEnd();
const workQueue = readFileSync(localFile('../Mod/Source/ModuleWorkQueue.h'), 'utf8').replace(/\r\n/g, '\n').trimEnd();
const quickKeys = readFileSync(localFile('../Mod/Source/QuickKeys.h'), 'utf8').replace(/\r\n/g, '\n').trimEnd();
const layout = readFileSync(localFile('../Mod/Source/Layout.h'), 'utf8').replace(/\r\n/g, '\n').trimEnd();
const elevation = readFileSync(localFile('../Mod/Source/Elevation.h'), 'utf8').replace(/\r\n/g, '\n').trimEnd();
const icons = readFileSync(localFile('../Mod/Source/Icons.h'), 'utf8').replace(/\r\n/g, '\n').trimEnd();
const commandSettings = readFileSync(localFile('../Mod/Source/CommandSettings.h'), 'utf8').replace(/\r\n/g, '\n').trimEnd();
const additional = readFileSync(localFile('../Mod/Source/Additional.h'), 'utf8').replace(/\r\n/g, '\n').trimEnd();
const startButton = ['StartGeometry.h', 'StartButton.h'].map(name =>
  readFileSync(localFile('../Mod/Source/' + name), 'utf8').replace(/\r\n/g, '\n').trimEnd()).join('\n\n');
const target = localFile('../Mod/quick-link-menu.wh.cpp');
const locales = ['', ':ru-RU', ':es-ES', ':de-DE', ':pt-BR', ':zh-CN'];
const wide = (value) => `L${JSON.stringify(value)}`;
const settings = [];
const definitions = [];
const keys = new Set();
const commands = [];
const reserved = new Set(['none', 'custom']);
const sectionKeys = blocks.map(({ id }) => `${id}Enabled`);

function labels(target, indent, key, names) {
  if (names.length !== locales.length || names.some((name) => !name)) {
    throw new Error(`Missing translation for ${key}: ${names.join(', ')}`);
  }
  locales.forEach((suffix, i) => {
    target.push(`${indent}${key}${suffix}: ${JSON.stringify(names[i])}`);
  });
}

function checkGlyphs(items, path, allowRepeats = false) {
  const used = new Map();
  for (const { glyph, id, sameGlyphAs } of items) {
    if (!/^(0|[a-f0-9]{4})$/.test(glyph)) throw new Error(`Invalid glyph at ${path}.${id}`);
    const original = used.get(glyph);
    if (sameGlyphAs !== undefined && (allowRepeats || glyph === '0' || original !== sameGlyphAs)) {
      throw new Error(`Invalid shared glyph at ${path}.${id}`);
    }
    if (allowRepeats || glyph === '0') continue;
    if (original && sameGlyphAs === undefined) throw new Error(`Repeated glyph ${glyph} in ${path}`);
    if (!original) used.set(glyph, id);
  }
}

function addSetting(entry, indent, id = entry.id) {
  settings.push(`${indent}- ${id}: ${entry.enabled !== false}`);
  labels(settings, `${indent}  `, '$name', entry.names);
}

function addDefinition(entry, group, key, parent) {
  if (keys.has(key)) throw new Error(`Repeated setting path ${key}`);
  keys.add(key);
  const index = definitions.length;
  const updates = entry.updateCaptions;
  const excluded = entry === power || power.children.includes(entry);
  if (!excluded) {
    if (!entry.uid || !/^[a-z][a-z0-9_]*$/.test(entry.uid) || reserved.has(entry.uid))
      throw new Error(`Invalid or repeated command ID at ${key}: ${entry.uid}`);
    reserved.add(entry.uid);
    commands.push({ entry, group, parent: parent < 0 ? null : blocks[group].rows.find(row => row.children.includes(entry)) });
  } else if (entry.uid) {
    throw new Error(`Power actions cannot be layout targets: ${key}`);
  }
  if (updates && (!['power:shutdown', 'power:restart'].includes(entry.action) ||
      updates.length !== 2 || updates.some((id) => !Number.isInteger(id) || id <= 0))) {
    throw new Error(`Invalid update caption resources at ${key}`);
  }
  definitions.push(
    `    {${wide(key)}, ${wide(entry.uid ?? '')}, ${group}, ${parent}, 0x${entry.glyph},`
      + ` ${wide(entry.action)}, ${wide(entry.resource)},\n`
      + `     {${entry.names.map(wide).join(', ')}${updates ? `}, {${updates.join(', ')}` : ''}}},`,
  );
  return index;
}

function addOption(id, initial, names, descriptions, options) {
  settings.push(`  - ${id}: ${initial}`);
  labels(settings, '    ', '$name', names);
  labels(settings, '    ', '$description', descriptions);
  if (options) {
    locales.forEach((suffix, i) => {
      settings.push(`    $options${suffix}:`);
      for (const [key, translations] of options) settings.push(`      - ${key}: ${JSON.stringify(translations[i])}`);
    });
  }
}

settings.push('- general:');
addOption('submenuHover', 'immediate',
  ['Open submenus', 'Раскрытие подменю', 'Apertura de submenús', 'Untermenüs öffnen', 'Abrir submenus', '打开子菜单'],
  ['Controls how to open additional commands from the main menu', 'Определяет, как открывается список дополнительных команд из основного меню', 'Determina cómo se abre la lista de comandos adicionales desde el menú principal', 'Legt fest, wie sich die Liste zusätzlicher Befehle aus dem Hauptmenü öffnen lässt', 'Define como a lista de comandos adicionais é aberta a partir do menu principal', '设置如何从主菜单打开附加命令列表'], [
    ['immediate', ['Immediately', 'Сразу', 'Inmediatamente', 'Sofort', 'Imediatamente', '立即打开']],
    ['delayed', ['With a delay', 'С задержкой', 'Con retardo', 'Mit Verzögerung', 'Com atraso', '延迟打开']],
    ['arrow', ['On arrow hover', 'При наведении на стрелку', 'Al pasar el puntero sobre la flecha', 'Beim Darüberfahren über den Pfeil', 'Ao passar o ponteiro sobre a seta', '悬停在箭头上时打开']],
    ['click', ['On arrow click', 'При нажатии на стрелку', 'Al hacer clic en la flecha', 'Beim Klicken auf den Pfeil', 'Ao clicar na seta', '单击箭头时打开']],
  ]);
addOption('quickLaunchKeys', 'none',
  ['Quick launch keys', 'Клавиши быстрого запуска', 'Teclas de acceso', 'Zugriffstasten', 'Teclas de acesso', '菜单访问键'],
  ['Use the underlined letters from the standard Win+X menu to run commands, focus items, or open submenus', 'Подчеркнутые буквы из штатного меню Win+X позволяют запускать команды, выделять пункты или открывать подменю', 'Las letras subrayadas del menú Win+X estándar permiten ejecutar comandos, poner el foco en elementos o abrir submenús', 'Mit den unterstrichenen Buchstaben aus dem Win+X-Standardmenü lassen sich Befehle ausführen, Einträge fokussieren oder Untermenüs öffnen', 'As letras sublinhadas do menu Win+X padrão permitem executar comandos, colocar o foco em itens ou abrir submenus', '使用标准 Win+X 菜单中带下划线的字母可运行命令、将焦点移到菜单项或打开子菜单'], [
    ['none', ['None', 'Нет', 'Ninguna', 'Keine', 'Nenhuma', '无']],
    ['visible', ['Visible only', 'Только видимые', 'Solo elementos visibles', 'Nur sichtbare Einträge', 'Somente itens visíveis', '仅可见项']],
    ['all', ['All commands', 'Все команды', 'Todos los comandos', 'Alle Befehle', 'Todos os comandos', '所有命令']],
  ]);
addOption('shiftAsAdmin', true,
  ['Run as administrator', 'Запуск от имени администратора', 'Ejecutar como administrador', 'Als Administrator ausführen', 'Executar como administrador', '以管理员身份运行'],
  ['Hold Shift to run a command as administrator', 'При удержании Shift команда запускается с правами администратора', 'Al mantener pulsada Mayús, el comando se ejecuta con derechos de administrador', 'Bei gedrückter Umschalttaste wird der Befehl mit Administratorrechten ausgeführt', 'Com Shift pressionado, o comando é executado como administrador', '按住 Shift 时以管理员身份运行命令']);
addOption('hideAdminCommands', false,
  ['Hide administrator commands', 'Скрытие команд администратора', 'Ocultar comandos de administrador', 'Administratorbefehle ausblenden', 'Ocultar comandos de administrador', '隐藏管理员命令'],
  ['A command is hidden if the current user lacks permission to run it or if elevation is blocked', 'Если выполнение команды запрещено текущему пользователю или повышение прав запрещено, она скрывается', 'Se oculta el comando si el usuario actual no tiene permiso para ejecutarlo o si se bloquea la elevación de privilegios', 'Ein Befehl wird ausgeblendet, wenn dem aktuellen Benutzer die Berechtigung zur Ausführung fehlt oder die Rechteerhöhung gesperrt ist', 'O comando é ocultado se o usuário atual não tiver permissão para executá-lo ou se a elevação de privilégios estiver bloqueada', '如果当前用户无权执行某条命令，或系统禁止提升权限，该命令将被隐藏']);
addOption('showHandCursor', true,
  ['Command indication', 'Индикация активных команд', 'Indicación de comandos activos', 'Aktive Befehle kennzeichnen', 'Indicação de comandos ativos', '指示可执行命令'],
  ['The pointer becomes a hand over an area where clicking runs a command', 'При наведении на область, нажатие в которой выполняет команду, указатель принимает форму руки', 'El puntero toma la forma de una mano al pasar por un área donde un clic ejecuta un comando', 'Der Mauszeiger wird zur Hand, sobald er sich über einem Bereich befindet, in dem ein Klick einen Befehl ausführt', 'O ponteiro assume a forma de uma mão ao passar sobre uma área em que um clique executa um comando', '将指针移到单击即可执行命令的区域时，指针会变成手形']);
labels(settings, '  ', '$name', ['General settings', 'Общие настройки', 'Configuración general', 'Allgemeine Einstellungen', 'Configurações gerais', '常规设置']);
labels(settings, '  ', '$description', ['Global settings for the menu and its commands', 'Глобальные параметры меню и команд', 'Opciones globales del menú y sus comandos', 'Globale Einstellungen für das Menü und seine Befehle', 'Configurações globais do menu e de seus comandos', '菜单及其命令的全局设置']);

settings.push('- startButton:');
addOption('leftClick', false,
  ['Open Win+X with a left click', 'Меню Win+X по левому клику', 'Abrir Win+X con un clic izquierdo', 'Win+X mit Linksklick öffnen', 'Abrir Win+X com um clique esquerdo', '左键单击打开 Win+X 菜单'],
  ['Open the Quick Link menu with the left mouse button and the Start menu with the right mouse button',
    'Открытие меню быстрых ссылок нажатием левой кнопки мыши, а меню «Пуск» — правой',
    'El botón izquierdo abre el menú de vínculos rápidos y el derecho, el menú Inicio',
    'Die linke Maustaste öffnet das Schnellzugriffsmenü, die rechte das Startmenü',
    'O botão esquerdo abre o menu de links rápidos e o direito abre o menu Iniciar',
    '单击鼠标左键打开快速链接菜单，单击右键打开“开始”菜单']);
addOption('icon', 'default',
  ['Start button icon', 'Значок кнопки «Пуск»', 'Icono del botón Inicio', 'Symbol der Startschaltfläche', 'Ícone do botão Iniciar', '“开始”按钮图标'],
  ['Style the Windows logo to resemble the letter X', 'Стилизация логотипа Windows под букву X',
    'Dar al logotipo de Windows la forma de la letra X', 'Das Windows-Logo in Form des Buchstabens X gestalten',
    'Estilizar o logotipo do Windows no formato da letra X', '将 Windows 徽标设计为字母 X 的形状'], [
    ['default', ['Default', 'По умолчанию', 'Predeterminado', 'Standard', 'Padrão', '默认']],
    ['cutouts', ['Cutouts', 'Вырезы', 'Recortes', 'Aussparungen', 'Recortes', '切角']],
    ['rotation', ['Rotation', 'Поворот', 'Rotación', 'Drehung', 'Rotação', '旋转']],
  ]);
labels(settings, '  ', '$name', ['Start button', 'Кнопка «Пуск»', 'Botón Inicio', 'Startschaltfläche', 'Botão Iniciar', '“开始”按钮']);
labels(settings, '  ', '$description', ['Mouse button actions and taskbar icon appearance', 'Действия кнопок мыши и внешний вид значка на панели задач',
  'Acciones de los botones del ratón y aspecto del icono de la barra de tareas', 'Maustastenaktionen und Aussehen des Symbols auf der Taskleiste',
  'Ações dos botões do mouse e aparência do ícone na barra de tarefas', '鼠标按键操作和任务栏图标外观']);

settings.push('- commandOptions:');
addOption('terminalAsAdmin', false,
  ['Terminal as administrator', 'Терминал от имени администратора', 'Terminal como administrador', 'Terminal als Administrator', 'Terminal como administrador', '以管理员身份运行终端'],
  ['Swap the positions of Terminal and Terminal (Administrator)', 'Изменение взаимного расположения команд «Терминал» и «Терминал (Администратор)»', 'Intercambia las posiciones de Terminal y Terminal (administrador)', 'Vertauscht die Positionen von Terminal und Terminal (Administrator)', 'Troca as posições de Terminal e Terminal (administrador)', '交换终端和终端（管理员）的位置']);
const power = blocks.find((group) => group.id === 'commands').rows.find((row) => row.action === 'power:menu');
addOption('primaryPowerAction', 'shutdown',
  ['Power action', 'Завершение работы', 'Acción de apagado', 'Aktion beim Herunterfahren', 'Ação de energia', '电源操作'],
  ['Clicking the power menu item runs the selected action', 'Нажатие на список способов завершения работы выполняет выбранное действие', 'Al hacer clic en la opción de apagado del menú, se ejecuta la acción seleccionada', 'Ein Klick auf den Eintrag für Energieoptionen führt die ausgewählte Aktion aus', 'Um clique no item de energia do menu executa a ação selecionada', '单击电源菜单项即可执行所选操作'],
  [['none', ['None', 'Нет', 'Ninguna', 'Keine', 'Nenhuma', '无']], ...power.children.map(({ id, names }) => [id, names])]);
labels(settings, '  ', '$name', ['Special settings', 'Особые настройки', 'Ajustes especiales', 'Spezielle Einstellungen', 'Configurações especiais', '特殊设置']);
labels(settings, '  ', '$description', ['Additional settings for individual commands', 'Дополнительные параметры конкретных команд', 'Opciones adicionales para comandos específicos', 'Zusätzliche Einstellungen für einzelne Befehle', 'Configurações adicionais para comandos específicos', '特定命令的附加设置']);

checkGlyphs(blocks.flatMap((block) => block.rows), 'main menu', true);
blocks.forEach((block, group) => {
  settings.push(`- ${sectionKeys[group]}: true`);
  labels(settings, '  ', '$name', block.names);
  labels(settings, '  ', '$description', block.descriptions);
  settings.push(`- ${block.id}:`);
  for (const row of block.rows) {
    const hasChildren = row.children.length > 0;
    const rowKey = `${block.id}.${row.id}`;
    const switchId = hasChildren ? `${row.id}Visible` : row.id;
    addSetting(row, '  ', switchId);
    const parent = addDefinition(row, group, `${block.id}.${switchId}`, -1);

    if (!hasChildren) continue;
    settings.push(`  - ${row.id}:`);
    checkGlyphs(row.children, rowKey);
    for (const child of row.children) {
      addSetting(child, '    ');
      addDefinition(child, group, `${rowKey}.${child.id}`, parent);
    }
    // Windhawk renders the internal key when the group name is empty or missing.
    settings.push('    $name: " "');
  }
  // The switch above already carries the section title and description.
  settings.push('  $name: " "');
});

// Keep stable command IDs separate from the legacy visibility keys. Only
// ambiguous root captions need a section suffix, independently per language.
const choices = commands.map(({ entry, group, parent }) => [
  entry.uid, entry.names.map((name, i) => {
    if (parent) return `${parent.names[i]} / ${name}`;
    const duplicate = commands.some(other => !other.parent && other.entry !== entry && other.entry.names[i] === name);
    return duplicate ? `${name} (${blocks[group].names[i]})` : name;
  }),
]);
choices.unshift(['none', ['None', 'Нет', 'Ninguno', 'Keiner', 'Nenhum', '无']]);
settings.push('- commandOverridesEnabled: true');
labels(settings, '  ', '$name', ['Customize commands', 'Настройка команд', 'Personalizar comandos', 'Befehle anpassen', 'Personalizar comandos', '自定义命令']);
labels(settings, '  ', '$description', [
  'Change the settings of built-in menu items',
  'Изменение параметров предустановленных пунктов меню',
  'Cambiar la configuración de los elementos de menú predefinidos',
  'Einstellungen der vordefinierten Menüeinträge ändern',
  'Alterar as configurações dos itens de menu predefinidos',
  '更改内置菜单项的设置',
]);
settings.push('- commandOverrides:');

function ruleField(id, initial, names, options, hints, nested = false) {
  const prefix = nested ? '      ' : (id === 'item' || id === 'id') ? '  - ' : '    ';
  const indent = nested ? '        ' : '      ';
  settings.push(`${prefix}- ${id}: ${initial}`);
  labels(settings, indent, '$name', names);
  if (hints) labels(settings, indent, '$description', hints);
  if (!options) return;
  locales.forEach((suffix, i) => {
    settings.push(`${indent}$options${suffix}:`);
    const used = new Set();
    for (const [key, translations] of options) {
      const value = translations[i];
      if (!value || used.has(value)) throw new Error(`Invalid or repeated label in ${id}${suffix}: ${value}`);
      used.add(value);
      settings.push(`${indent}  - ${key}: ${JSON.stringify(value)}`);
    }
  });
}

ruleField('item', 'none', ['Command', 'Команда', 'Comando', 'Befehl', 'Comando', '命令'], choices);
function displayNameField() {
  ruleField('name', '""', ['Display name', 'Видимое имя', 'Nombre visible', 'Anzeigename', 'Nome de exibição', '显示名称'], null, [
    'The first & before a letter or digit assigns the quick launch key',
    'Первый знак & перед буквой или цифрой назначает клавишу быстрого запуска',
    'El primer signo & antes de una letra o un dígito asigna la tecla de acceso',
    'Das erste & vor einem Buchstaben oder einer Ziffer legt die Zugriffstaste fest',
    'O primeiro & antes de uma letra ou de um dígito define a tecla de acesso',
    '第一个位于字母或数字前的 & 用于指定访问键',
  ]);
}
function iconField(initial) {
  ruleField('icon', initial, ['Icon', 'Значок', 'Icono', 'Symbol', 'Ícone', '图标'], null, [
    "System names, codes and file paths are supported\nauto — use the command type\nexplorer — icon from File Explorer\nnone — hide the icon",
    "Поддерживаются системные имена, коды и пути к файлам\nauto — назначение по типу команды\nexplorer — иконка из Проводника\nnone — отображение без значка",
    "Se admiten nombres del sistema, códigos y rutas de archivos\nauto — según el tipo de comando\nexplorer — icono del Explorador de archivos\nnone — sin icono",
    "Systemnamen, Codes und Dateipfade werden unterstützt\nauto — nach Befehlstyp\nexplorer — Symbol aus dem Explorer\nnone — ohne Symbol",
    "Aceita nomes do sistema, códigos e caminhos de arquivos\nauto — pelo tipo de comando\nexplorer — ícone do Explorador de Arquivos\nnone — sem ícone",
    "支持系统名称、代码和文件路径\nauto — 根据命令类型选择\nexplorer — 使用文件资源管理器图标\nnone — 不显示图标",
  ]);
}
displayNameField();
iconField('""');
settings.push('  $name: " "');

settings.push('- additionalEnabled: true');
labels(settings, '  ', '$name', ['Additional commands', 'Дополнительные команды', 'Comandos adicionales', 'Zusätzliche Befehle', 'Comandos adicionais', '附加命令']);
labels(settings, '  ', '$description', [
  'Custom menu items, programs, links and documents',
  'Пользовательские пункты меню, программы, ссылки и документы',
  'Elementos de menú personalizados, programas, enlaces y documentos',
  'Eigene Menüeinträge, Programme, Links und Dokumente',
  'Itens de menu personalizados, programas, links e documentos',
  '自定义菜单项、程序、链接和文档',
]);
settings.push('- additional:');
ruleField('id', '""', ['Identifier', 'Идентификатор', 'Identificador', 'Kennung', 'Identificador', '标识符'], null, [
  'Unique command name for use in settings',
  'Уникальное имя команды для использования в настройках',
  'Nombre único del comando para usar en la configuración',
  'Eindeutiger Befehlsname zur Verwendung in den Einstellungen',
  'Nome exclusivo do comando para uso nas configurações',
  '在设置中使用的唯一命令名称',
]);
displayNameField();
iconField('auto');
settings.push('    - command:');
ruleField('path', '""', ['Path', 'Путь', 'Ruta', 'Pfad', 'Caminho', '路径'], null, null, true);
ruleField('arguments', '""', ['Arguments', 'Аргументы', 'Argumentos', 'Argumente', 'Argumentos', '参数'], null, null, true);
ruleField('directory', '""', ['Working directory', 'Рабочая папка', 'Carpeta de trabajo', 'Arbeitsordner', 'Pasta de trabalho', '工作目录'], null, null, true);
labels(settings, '      ', '$name', ['Command', 'Команда', 'Comando', 'Befehl', 'Comando', '命令']);
settings.push('  $name: " "');

settings.push('- placementEnabled: true');
labels(settings, '  ', '$name', ['Placement', 'Расположение', 'Ubicación', 'Anordnung', 'Posição', '位置']);
labels(settings, '  ', '$description', [
  'Change the default position of built-in and additional commands',
  'Изменение предустановленного положения основных и дополнительных команд',
  'Cambiar la posición predeterminada de los comandos predefinidos y adicionales',
  'Standardposition der integrierten und zusätzlichen Befehle ändern',
  'Alterar a posição padrão dos comandos predefinidos e adicionais',
  '更改内置命令和附加命令的默认位置',
]);
settings.push('- placement:');
const builtInLabels = ['Built-in command', 'Предустановленная команда', 'Comando predefinido', 'Integrierter Befehl', 'Comando predefinido', '内置命令'];
const customLabels = ['Additional command', 'Дополнительная команда', 'Comando adicional', 'Zusätzlicher Befehl', 'Comando adicional', '附加命令'];
ruleField('item', 'none', builtInLabels, choices, [
  'The selection is ignored if an additional command identifier is specified',
  'Выбранный пункт игнорируется, если указан идентификатор дополнительной команды',
  'La selección se ignora si se indica el identificador de un comando adicional',
  'Bei Angabe einer Kennung für einen zusätzlichen Befehl wird die Auswahl ignoriert',
  'A seleção é ignorada quando há um identificador de comando adicional',
  '指定附加命令标识符后，将忽略所选项',
]);
ruleField('custom', '""', customLabels);
ruleField('position', 'default', ['Position', 'Положение', 'Posición', 'Position', 'Posição', '相对位置'], [
  ['default', ['Default', 'По умолчанию', 'Predeterminada', 'Standard', 'Padrão', '默认']],
  ['before', ['Before item', 'Перед пунктом', 'Antes del elemento', 'Vor dem Eintrag', 'Antes do item', '在该项之前']],
  ['after', ['After item', 'После пункта', 'Después del elemento', 'Nach dem Eintrag', 'Depois do item', '在该项之后']],
  ['first', ['Start of submenu', 'В начало подменю', 'Al principio del submenú', 'Am Anfang des Untermenüs', 'No início do submenu', '子菜单开头']],
  ['last', ['End of submenu', 'В конец подменю', 'Al final del submenú', 'Am Ende des Untermenüs', 'No final do submenu', '子菜单末尾']],
]);
settings.push('    - related:');
ruleField('item', 'none', builtInLabels, choices, null, true);
ruleField('custom', '""', customLabels, null, null, true);
labels(settings, '      ', '$name', ['Related item', 'Связанный пункт', 'Elemento relacionado', 'Bezugseintrag', 'Item relacionado', '关联项']);
ruleField('separator', false, ['Separator', 'Разделитель', 'Separador', 'Trennlinie', 'Separador', '分隔线'], null, [
  'Adds a separator before the command if there isn’t one already',
  'Устанавливается перед командой, если в этом месте нет разделителя',
  'Se añade antes del comando si no hay otro separador',
  'Wird vor dem Befehl eingefügt, wenn dort noch keine Trennlinie vorhanden ist',
  'Adiciona um separador antes do comando se ainda não houver um',
  '如果命令前没有分隔线，则添加一条',
]);
settings.push('  $name: " "');

for (const token of ['// GENERATED_README', '// GENERATED_SETTINGS', '// GENERATED_START_BUTTON', '// GENERATED_CATALOG', '// GENERATED_AVAILABILITY',
  '// GENERATED_POWER_ACTIONS', '// GENERATED_WORK_QUEUE', '// GENERATED_QUICK_KEYS', '// GENERATED_LAYOUT', '// GENERATED_ADDITIONAL', '// GENERATED_ICONS', '// GENERATED_ELEVATION']) {
  if (source.split(token).length !== 2) throw new Error(`Missing or repeated ${token}`);
}
const packed = source
  .replace('// GENERATED_README', () => readme)
  .replace('// GENERATED_START_BUTTON', () => startButton)
  .replace('// GENERATED_SETTINGS', () => `// ==WindhawkModSettings==\n/*\n${settings.join('\n')}\n*/\n// ==/WindhawkModSettings==`)
  .replace('// GENERATED_CATALOG', () => {
    const sectionDefinitions = sectionKeys.map((key) => `    ${wide(key)},`);
    return `constexpr PCWSTR sectionEnabledKeys[] = {\n${sectionDefinitions.join('\n')}\n};\n\nconstexpr CatalogItem catalog[] = {\n${definitions.join('\n')}\n};`;
  })
  .replace('// GENERATED_AVAILABILITY', () => availability)
  .replace('// GENERATED_POWER_ACTIONS', () => powerActions)
  .replace('// GENERATED_WORK_QUEUE', () => workQueue)
  .replace('// GENERATED_COMMAND_SETTINGS', () => commandSettings)
  .replace('// GENERATED_LAYOUT', () => layout)
  .replace('// GENERATED_ADDITIONAL', () => additional)
  .replace('// GENERATED_ICONS', () => icons)
  .replace('// GENERATED_ELEVATION', () => elevation)
  .replace('// GENERATED_QUICK_KEYS', () => quickKeys);

if (process.argv.includes('--check')) {
  if (readFileSync(target, 'utf8').replace(/\r\n/g, '\n') !== packed) {
    throw new Error('Quick Link Menu standalone source needs regeneration');
  }
} else {
  writeFileSync(target, packed);
}
console.log(`Quick Link Menu: ${blocks.length} command groups, ${definitions.length} item switches, ${locales.length} languages`);
