# DSN Windhawk Mods

[English](README.md) · **Русский**

DSN Windhawk Mods — набор модов Windhawk для Windows. Каждый мод можно установить отдельно.

## Компоненты

| Мод | ID Windhawk | Описание |
| --- | --- | --- |
| [Explorer Item Pins](Explorer_Item_Pins/README.ru.md) | `explorer-item-pins` | Закрепляет файлы и папки в Проводнике и диалоговых окнах |
| [Windows Border Switch](Windows_Border_Switch/README.ru.md) | `windows-border-switch` | Скрытие и изменение цвета рамок, настройка скругления углов окон и системных панелей |
| [Cursor Scheme Extension](Cursor_Scheme_Extension/README.ru.md) | `cursor-scheme-extension` | Дополняет схему Windows системными указателями и указателями приложений, добавляет индикаторы действий и позволяет настроить сглаживание и прозрачность |
| [Quick Link Menu](Quick_Link_Menu/README.ru.md) | `quick-link-menu` | Кастомизация и расширение возможностей меню Win+X (правый клик по кнопке «Пуск») |
| [Refined Quick Settings, Sound & Separate Tray Icons](Refined_Quick_Settings_and_Sound/README.ru.md) | `refined-quick-settings-and-sound` | Быстрые настройки и микшер громкости с отдельными кнопками звука, Bluetooth и сети в трее |
| [Modern Run Dialog UI](Modern_Run_Dialog_UI/README.ru.md) | `modern-run-dialog-ui` | Заменяет окно «Выполнить» (Win + R) и диалог запуска новой задачи в Диспетчере задач, добавляя темы, историю, подсказки и собственные команды |
| [Hyprland Windows](Hyprland_Windows/README.ru.md) | `hyprland-windows` | Перемещение и изменение размера окон жестами мыши, скрытие заголовков и переключение рабочих столов |

## Разработка

### Проверка

Для собственных модов DSN обновите английский README мода и все его переводы.
Команда `node Tools/catalog-readme.mjs` из корня репозитория обновляет описания
в исходниках для Windhawk. Параметр `--check` запускает проверку без записи файлов.
[Инструкция](Tools/TOOLS.md) описывает выбор отдельного мода, ссылки на иллюстрации и тесты.

## Авторы и лицензии

Основная [лицензия MIT](LICENSE) распространяется на собственные моды DSN.

- **GNU GPL v3** распространяется на Refined Quick Settings, Sound & Separate Tray Icons ([GPL-3.0-only](Refined_Quick_Settings_and_Sound/LICENSE)) и Hyprland Windows ([GPL-3.0](Hyprland_Windows/LICENSE)).
- Для Modern Run Dialog UI действует [лицензия MIT исходного проекта](Modern_Run_Dialog_UI/LICENSE).
