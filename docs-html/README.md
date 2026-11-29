# docs-html — ручная документация Rinegine (wip)

HTML-документация в стиле сниппета мейнтейнера: папки вместо единого файла,
простая временная навигация (заменяется своей).

## Структура

```
docs-html/
├── index.html            — главная
├── assets/
│   ├── style.css         — тема (классы .center-content.document,
│   │                       .clickable-code, .click-tooltip — как в сниппете)
│   └── nav.js            — временная навигация + copyClickableText()
├── basics/               — «Основное»
│   ├── setup.html        — Подключение
│   ├── essentials.html   — что нужно знать разработчику
│   └── entry.html        — точка входа и сборка
└── modules/              — «Модули»
    ├── index.html        — обзор модулей
    ├── kernel/           — Kernel: index + по странице на инструмент
    │   ├── array.html, string.html, list.html, vec.html, matrix.html,
    │   ├── buffer.html, allocator.html, stream.html, iostream.html,
    │   ├── fstream.html, files.html, convert.html, decode.html,
    │   ├── debug.html, logpost.html, console.html, systime.html,
    │   └── util.html, char_traits.html, services.html
    ├── graphics/ audio/ net/ neural/ tokenize/ webcore/
```

## Просмотр

Открыть `index.html` в браузере (или поднять любой статический сервер из
этой папки). Навигация слева и хлебные крошки строятся из `assets/nav.js` —
для замены своей системой удалите `#rg-nav`/`#rg-crumbs` и подключите свою.

## Doxygen-справочник

API-справочник по всем файлам фреймворка генерируется из doxygen-комментариев
(`@file` есть в каждом файле `modules-wip/` и `Rinegine/`):

```bash
# из корня фреймворка (Arch: sudo pacman -S doxygen; graphviz — опционально)
doxygen Doxyfile        # → docs/html/index.html (docs/ в .gitignore)
```

Конфигурация: `Doxyfile` (INPUT: groups.dox → modules-wip → Rinegine → README;
группы определены в `groups.dox`; входы без расширения парсятся как C++).
Мёртвый legacy-файл `src/defined-old.hpp` исключён из генерации.
