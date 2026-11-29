# CHANGELOG — AI (qwen4-max)

Изменения, внесённые автономным агентом в ветку `wip` форка
`maxsimilian560-bots/Rinegine`. Формат — как в `CHANGELOG.md`.
Ветка `main` и релизные теги не трогаются. Хеши — после чистки истории
(старые хеши до 2026-11-28 недействительны).

# [0.3.0/docs] — 2026-11-29

## ADD

> Документация

- Doxygen-комментарии `@file` добавлены во все файлы `modules-wip/` и `Rinegine/` (39 файлов ранее без документации); входные заголовки описаны (диспетчеризация stable/WIP, алиасы).
- `Doxyfile` починен: INPUT `modules-wip` + `Rinegine` + README (был несуществующий `modules/src`), `EXTENSION_MAPPING no_extension=C++` для входов без расширения, `FILE_PATTERNS *`, EXCLUDE_PATTERNS бинарников, OUTPUT_LANGUAGE Russian, GENERATE_LATEX NO, MACRO_EXPANSION + PREDEFINED `RG_WIP/RG_DEBUG`, исключён мёртвый `src/defined-old.hpp`.
- `groups.dox` — определения групп (MODULE, TODO1, Kernel, loops, logging, config, debug, unicode, platform), первым в INPUT; дубликат `@defgroup Kernel` в `other-include.hpp` заменён на `@addtogroup`.
- Генерация проверена (doxygen 1.18.0): `doxygen Doxyfile` → `docs/html/` (~1000 страниц, 0 ошибок; остаточные предупреждения — неточности legacy-комментариев). `docs/` в .gitignore.
- `docs-html/` — ручная HTML-документация в стиле сниппета мейнтейнера (`.center-content.document`, `.clickable-code` с копированием): «Основное» (подключение, что нужно знать, точка входа) и «Модули» (Kernel — 20 страниц по инструментам в стиле docs.gl: сигнатуры, параметры, перегрузки, примеры; Graphics/Tokenize — обзоры; Audio/Net/Neural/WebCore — заготовки). Временная навигация `assets/nav.js` + `style.css`, 0 битых ссылок.

# [0.3.0/logpost] — 2026-11-29 (`35606b1`, `5382943`)

## ADD

> Kernel

- Добавлен файл `include/char_traits.hpp`: фундаментальные алиасы типов ядра без std (`size_t`, `streamoff`, `streampos`, `uint8_t`…`uint64_t`), `MbState`/`mbstate`, `CharTraits<CharT>` — аналог `std::char_traits` со специализациями `char`/`wchar_t`/`char16_t`/`char32_t` (constexpr-пути + `__builtin_*`), `SourceLocation` на `__builtin_FILE/FUNCTION/LINE/COLUMN`.
- Добавлен файл `include/logpost.hpp`: `Rinegine::Kernel::LogPost` — пер-классовый лог-пост с сырым NUL-терминированным буфером (`data()/c_str()/size()/capacity()/empty()/clear()`); формат `[TAG / label] text`, авто-лейбл `file:line:col [function]` из `SourceLocation`, фильтрация по `Debug::Log_Level`, опциональная печать через `rg_cout`. Буфер — системные страницы (`SYS_GET_RAW_MEM`), освобождаются в деструкторе/`clear()` независимо от порядка разрушения аллокатора (посты статические). CRITICAL не завершает процесс.
- Добавлены макросы `RG_LOGPOST_CREATE_STATIC()` / `RG_LOGPOST_CREATE()` и семейство `RG_LOGPOST_<LEVEL>` (+`2` с лейблом, +`_SILENT`, +`_SILENT2`) для MEM/DEBUG/INFO/WARN/WARNING/ERROR/CRITICAL/FATAL; справочное написание `CRITIACL` сохранено алиасом.
- Оба заголовка подключены в цепочку `include/other-include.hpp`.

> Examples

- В `examples/kernel_tools.cpp` добавлено демо LogPost: статический пост класса (`RG_LOGPOST_CREATE_STATIC`) и локальный пост.

> Tests

- Добавлены сюиты `char_traits` (7 кейсов, включая constexpr `static_assert`) и `logpost` (13 кейсов: буфер/рост/очистка, лейблы, фильтрация уровней, печать, статический пост в классе, макросы, некопируемость). Всего 203 кейса, 22 сюита; проверено на clang/build.sh, rgcmd и GCC-fallback.

## FIX

- Убран недоделанный стаб `LogPost` из `include/debug.hpp` (заменён реальной системой).
- В адаптированных макросах исправлены ошибки референса: пропущенные запятые в `_SILENT`-вариантах, порядок аргументов `label`/`print` в `2`/`_SILENT2`, нумерация уровней приведена к реальному `Rinegine::Log::Types`; завершено построение авто-лейбла (в референсе был пустой бесконечный цикл).
- Существующие `RG_LOG_*` (Debug-based) не тронуты; ветка `{}` при отсутствии `RG_DEBUG` сохранена.

# [0.3.0/frontend] — 2026-11-28 (`200464f`, `5e73d7c`, `dc19973`, `3de5cfe`, `e681a81`)

## ADD

> Kernel

- Входные заголовки получили `.hpp`-алиасы (`<Rinegine/Kernel.hpp>`, `<Rinegine/WIP/Kernel.hpp>` и т.д., 12 штук) для IDE/clangd; прямой WIP-вход не требует `#define RG_WIP`.
- Добавлены `RG_MAIN() { ... }` (сахар для `rg_main`) и `Rinegine::Kernel::Run(argc, argv, fn)` для входа через свой `main()`.
- В `Shorts` добавлен lowercase-алиас `namespace rg = Rinegine`.
- Добавлены канонические алиасы типов `List<T>` (= `LIST<T>`) и `Matrix3D<T>` (= `RG_3DMatrix<T>`); snake_case-алиасы методов `SysTime::year/month/day/hour/minute/second/milliseconds/day_of_week`, `Console::write/write_line`, `is_color_supported()`, `Allocator::get_default()`. Старые имена полностью сохранены.
- Расширен API `String`: `empty() const`, `find/substr/starts_with/contains`, `npos`, `operator!=`, симметричные свободные `operator==`/`!=`/`+` для `const char*` слева, `to_string` для float/double.
- Расширен API `Array<T>`: reserve-конструктор `Array<T>(array_reserve, n)` (ёмкость без создания элементов), `insert/erase`, `operator==`/`!=`; у `LIST<T>` — const-перегрузки `front()/back()`.
- Документированы три пути вывода (`rg_cout` / `Console` / `IOstream`) в `general.hpp`.

> Examples

- Корневой `main.cpp` перенесён в `examples/demo.cpp` (`example.rgset`/`wexample.rgset` обновлены); добавлены `examples/kernel_tools.cpp` (по примеру на инструмент) и `examples/run_demo.cpp` (свой `main` + `Run()`), корневые `kernel_tools.rgset`/`run_demo.rgset`.

> Docs

- README: кроссплатформенный быстрый старт (Linux/clang/rgcmd из корня фреймворка), соглашения фронтенда, список сознательно отложенного (слияние modules-деревьев, пер-инструментные заголовки, политика bounds-check, массовое переименование).

## FIX

- Целочисленный `to_string` ограничен `is_integral_v` (раньше шаблон принимал любой тип); вызов с `Error` приведён к `int`.
- Линк-проверка `interPoint.hpp`: декоративное `__asm__`-имя символа теперь только для clang; GCC/MinGW получают обычный символ — GCC-сборка работает без санитизации.

# [0.3.0/tests] — 2026-11-28 (`5a3de14`, `d5940df`, `7408e1b`, `0a89644`)

## ADD

- Добавлена тестовая система инструментов ядра: `tests/modules-wip/Kernel/` — один драйвер `main.cpp` + per-tool `test_*.hpp` + харнесс (`harness.hpp`); без аргументов выполняются все тесты, с аргументами — выборка по сюиту/кейсу (`--list`, `--help`; коды 0/1/2). Стартовая сюита: 165 кейсов, 19 сюитов.
- Добавлен `build.sh`: автовыбор clang++ (родной компилятор), GCC-fallback с compat-механизмами (`compat/gcc.hpp` — замена `__is_integral`; `compat/sanitize_asm.py` — исторически для ANSI-имени символа, теперь no-op).
- Добавлен `kernel_tests.rgset` для штатного clang/rgcmd-пути; README тестов с картой покрытия и известными проблемами.

## FIX

> Kernel (баги, найденные тестами)

- `Array<T>::end()`/`back()` использовали байтовые смещения вместо числа элементов (const `back()` возвращал ссылку на временный объект).
- `LIST<T>::emplace`: невалидный `static_cast<NODE<T>*>` от `BYTE*` заменён на `reinterpret_cast`.
- `itows`: индекс ручного разворота строки `buf[size-1]` → `buf[size-1-i]`.
- `convert`: в `utf8d` отсутствовали 144 байта переходов DFA (чтение за пределами массива ломало весь не-ASCII UTF-8) — таблица достроена.
- `EntryPoint`: код возврата `rg_main` терялся (`RG_CATCH_ERROR` возвращал результат `TryCatch`) — теперь пропагируется.

# [repo] — 2026-11-28 (`700ebaa`, `0e82cb2`, `01ad7fd` и др.)

## CHORE

- Из README (main и wip) убрано неверное утверждение о «полных копиях веток оригинала».
- Удалён устаревший smoke-тест `wip_kernel_test.cpp` / `.rgset` (не компилировался под текущее ядро).
- clang сделан компилятором по умолчанию в `build.sh` (GCC — проверенный fallback).
- Чистка истории `wip` (два прохода `git-filter-repo`, с согласия пользователя): удалены `compiler/`, `compiller/` (опечатка в имени, 462 MB), `other/`, `lib/backup/`, старое `modules/include/`, `docs/`, логи/кэш/ассеты, старые версии exe/o/библиотек; текущие рабочие бинарники возвращены отдельными коммитами. Локальный `.git`: 696 → 9.6 MB; `wip` force-pushed. `main` и теги на GitHub не тронуты. Полный бэкап до чистки: `/home/ai_agent/rinegine-backup-20261128.bundle`.
