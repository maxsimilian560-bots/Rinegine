# Тесты инструментов ядра (modules-wip/Kernel)

Набор из **380 тест-кейсов в 46 сюитах**, покрывающий все реализованные
инструменты WIP-ядра. Один драйвер `main.cpp` подключает тесты из
`test_*.hpp` в этой же папке; без аргументов выполняются все тесты,
с аргументами — только выбранные.

Тестовый код использует инструменты самого фреймворка (`String`, `Array`,
`Debug`, `Console`, `File`, `FileLoad`, `CreateFolder`, `RemoveFolder`,
`to_string`, …) и не использует `std`. Исключение — interop-тесты,
намеренно сравнивающие свои версии со стандартными (std-string →
`String` в `string.ctor_std_string` и `debug.std_string_overload`).
Захват stdout опирается на C/POSIX-слой (`dup`/`freopen`), очистка
временных файлов — на `Kernel::RemoveFolder`, разбор чисел — на C `strtol`.
Внешние библиотеки не используются.

## Сборка и запуск

Все команды выполняются из корня фреймворка.

### clang / rgcmd (штатный путь фреймворка — основной)

Проверено на clang 23.1.5 / Linux x86-64: 380/380 (safe-режим: 385/385).

```bash
echo linux-wkernel.rgset | ./bin/rgcmd                          # librg-wip-kernel.a
echo tests/modules-wip/Kernel/kernel_tests.rgset | ./bin/rgcmd  # kernel_tests
./tests/modules-wip/Kernel/kernel_tests                         # прогон
```

Бинарник появляется в `tests/modules-wip/Kernel/kernel_tests` (rgcmd
резолвит `source` и `name` относительно папки rgset). Обратите внимание: сборка
`linux-wkernel.rgset` перезаписывает корневой `librg-wip-kernel.a`
флагами `-march=native -ffast-math` — не коммитьте его без необходимости.

### build.sh (clang по умолчанию, GCC — fallback)

```bash
./tests/modules-wip/Kernel/build.sh
./tests/modules-wip/Kernel/build/kernel_tests            # все тесты
./tests/modules-wip/Kernel/build/kernel_tests array      # сюит целиком
./tests/modules-wip/Kernel/build/kernel_tests array.array_end_back  # один кейс
./tests/modules-wip/Kernel/build/kernel_tests string vec # несколько сюитов
./tests/modules-wip/Kernel/build/kernel_tests --list     # список кейсов
./tests/modules-wip/Kernel/build/kernel_tests --help
```

Коды возврата: `0` — все прошли, `1` — есть падения, `2` — неизвестный фильтр.

`build.sh` автоматически выбирает `clang++` (родной компилятор фреймворка,
никаких костылей не нужно). GCC используется только если clang недоступен
или задан явно (`CXX=g++`); проверено на g++ 16. Для GCC **без изменения
исходников фреймворка** применяются два совместимостных механизма
(папка `compat/`):

- `compat/gcc.hpp` — force-includes замена clang-builtin `__is_integral`
  собственными специализациями (без std);
- `compat/sanitize_asm.py` — исторически переписывал ANSI-escape имя
  символа линк-проверки в `.s` (GNU as его не принимает). С тех пор
  `interPoint.hpp` сам выдаёт GCC обычный символ, так что скрипт стал
  no-op и оставлен только для совместимости со старыми checkout'ами.

## Карта покрытия

| Сюит | Инструменты | Исходники |
|---|---|---|
| `array` | `RawArray`, `Array<T>` (тривиальные и нетривиальные T) | `include/array.hpp`, `src/array.hpp` |
| `string` | `Base_String`/`String`, `to_string` (включая экстремумы целых) | `include/string.hpp` |
| `list` | `LIST<T>`, `NODE<T>`, итераторы | `include/list.hpp` |
| `vec` | `vec2/vec3/vec4`, алиасы, конверсии, `bvec*` | `include/vec.hpp` |
| `matrix` | `Matrix<T>`, `RG_3DMatrix<T>`, `SpecialMatMulti`, `CountMatMinus` | `include/matrix.hpp` |
| `buffer` | `Buffer<N>` (format-конструктор, усечение, конверсии) | `include/buffer.hpp` |
| `allocator` | `Allocator`, `low_level`, `SYS_*`, `MEM_*`, `MEM_FLAG` | `include/allocator.hpp`, `src/allocator.hpp` |
| `stream` | `Stream`, `StreamBuffer`, `StreamOps`, `Pair` (свой memory-backend) | `include/stream.hpp` |
| `iostream` | `IOstream::stdin/stdout/stderr_stream` | `include/iostream.hpp` |
| `fstream` | `File::open` + флаги, seek/tell/size, ошибки | `include/fstream.hpp` |
| `files` | `FileLoad`, `RG_IsFile`, `GetTypePath`, `FileFinder`, `Write` | `include/files.hpp`, `src/files.hpp` |
| `folder` | `isDirectory`, `CreateFolder`, `RemoveFolder` | `include/folder.hpp`, `src/folder.hpp` |
| `convert` | UTF-8 ↔ UTF-16 примитивы `Converter` (ASCII/кириллица/CJK/эмодзи) | `include/convert.hpp` |
| `decode` | `itos`, `itoa`, `itows` | `src/decode.hpp` |
| `debug` | `Debug`: уровни, фильтрация, вывод, `no_close`, `log_path` | `src/debug.hpp` |
| `console` | `Console`, `IsColorSupported`, `SetColorConsole`, `SetTrueColorConsole` | `include/console.hpp`, `src/console.hpp`, `src/defined.hpp` |
| `systime` | `SysTime` (форматы и паддинг всех полей) | `src/defined.hpp` |
| `util` | `Util` traits/`Hash` (FNV-1a векторы), `Flags`, `rg_min/max`, loop-макросы | `include/util.hpp`, `include/general.hpp` |
| `kernel` | `EarlyInit`, `EntryPoint`/`Main`, `tolowstr`, `isSubstringAt`, `TryCatch`, `RG_CMD`, `GetVersion`, `KeyIs*`, `s_fill*`, `s_move`, `Error`, `nop` | `src/earlyinit.hpp`, `src/defined.hpp`, `src/main.hpp`, `src/version.hpp` |
| `frontend` | `.hpp`-алиасы входов, алиасы `rg`/`RG`/`K`, `RG_MAIN`, новый API (`find/substr/starts_with`, симметричные операторы, `to_string` дробных, `array_reserve`, `insert/erase`, `List`) | `Rinegine/*.hpp`, `Rinegine/WIP/Shorts`, `include/interPoint.hpp`, `include/string.hpp`, `include/array.hpp` |
| `char_traits` | `CharTraits<char/wchar_t/char16_t/char32_t>` (constexpr static_assert + runtime), алиасы типов, `MbState`, `SourceLocation` | `include/char_traits.hpp` |
| `logpost` | `LogPost`: буфер/рост/очистка, формат и лейблы (авто из `SourceLocation`), фильтрация уровней, печать, статический пост в классе, макросы `RG_LOGPOST_*`, некопируемость | `include/logpost.hpp` |
| `algo_copy` | `Algo::swap/move/copy/copy_backward/move_backward/fill/fill_n/reverse/equal/destroy`, constexpr-пути | `include/algo/copy.hpp` |
| `algo_search` | `Algo::find/find_if/count/count_if/search/lower_bound/binary_search`, `String::find` поверх Algo | `include/algo/search.hpp` |
| `algo_sort` | `Algo::sort/is_sorted/insertion_sort`: малые/большие/дубликаты/компаратор/строки, constexpr | `include/algo/sort.hpp` |
| `algo_hash` | FNV-1a 64: стандартные test vectors, bytes/range/C-строка, совместимость `Util::Hash` | `include/algo/hash.hpp` |
| `meta_lexer` | `Meta::Lexer`: пунктуация, строки с escape, числа, пути, комментарии, позиции, ошибки | `include/meta/lexer.hpp` |
| `meta_parser` | `Meta::Meta_Parser`: секции, виды значений, bool-слова, формы чисел, ошибки, `parse_file` | `include/meta/parser.hpp` |
| `mods` | `Mod`/`ModManager`: загрузка .so, символы, init/shutdown-хуки, конфиг (enabled/disabled/битые), ошибки | `include/mod.hpp`, `examples/mods/hello_mod.cpp` |
| `regressions` | по кейсу на исторический баг (FIX CHANGELOG-AI): Array end/back, LIST emplace, itows reverse, utf8d DFA, to_string extremes, FNV negative char, String find boundaries, Array insert/erase moves, String(char) ctor trap, LogPost CRITICAL | `test_regressions.hpp` |
| `string_utils` | `from_char/is_space/trim*/split/replace/to_lower/to_upper` + цепочки | `include/string.hpp` |
| `array_sort` | `Array<T>::sort` (default + компаратор, строки, пустой) | `include/array.hpp`, `include/algo/sort.hpp` |
| `meta_writer` | `Meta::write_config`: round-trip видов, квотирование ambiguous-строк, файловый round-trip | `include/meta/writer.hpp` |
| `format` | `FormatToN`/`Fmt` (замена std-format): `{}`/`{:d}`/`{:#x}`, escape, bool/char/дробные, усечение | `include/format.hpp` |
| `console_stream` | `OutStream`/`InStream`/`g_cout`/`endl` (замена std-iostream): типы вывода, токены ввода, FILE* | `include/console_stream.hpp` |
| `action` | `Action` (замена std-function): вызов/захват/move/проброс исключений, `TryCatch`-успех | `include/defined.hpp` |
| `wstring` | `WString` = `Base_String<wchar_t>`: широкие литералы, append/compare/find, `itows`, wide-folder API | `include/string.hpp`, `include/folder.hpp` |
| `initializer_list` | собственный корневой `<initializer_list>`: brace-init Array/RawArray, layout, приватный ctor, range-for | корневой `initializer_list`, `include/array.hpp` |

Сюит `mods` требует пример мода `build/libhello_mod.so` — его собирает
`build.sh` (шаг 4) из `examples/mods/hello_mod.cpp`. Запускать тесты из
корня фреймворка (пути в конфигах относительные). Win32 DLL-путь и
Android .so-путь compile-тестируются отдельно:
`./tests/modules-wip/Kernel/mod_cross_check.sh` (MinGW + NDK, если есть).
Регрессия двойного подключения входов `<Rinegine/Kernel>` +
`<Rinegine/WIP/Graphics>` (переопределение rg_min/rg_max):
`./tests/modules-wip/Kernel/include_chain_check.sh` (compile-only).

Новые возможности фронтенда также покрыты кейсами внутри профильных сюитов:
`string.empty_const/find/substr/starts_with_contains/symmetric_operators/not_equal/to_string_float`,
`array.reserve_ctor/insert_erase/equality`, `list.const_front_back/list_alias`,
`matrix.matrix3d_alias`, `systime.snake_aliases`, `console.snake_aliases`,
`allocator.default_allocate_deallocate` (алиас `get_default`).
Вход `Run()` проверяется примером `examples/run_demo.cpp` (свой `main`),
`RG_MAIN()` — примером `examples/kernel_tools.cpp` и compile-time проверкой в `frontend`.

Временные файлы тестов создаются в `.rgk_tmp/` (игнорируется git) и удаляются
после прогона. Вывод фреймворка, который проверяется тестами (логгер, Console,
цвета), перехватывается редиректом stdout в файл и читается через `FileLoad`.

## Баги фреймворка, найденные тестами и исправленные

1. **`Array<T>::end()`/`back()`** (`include/array.hpp`) — использовали байтовое
   смещение `RawArray::size` вместо числа элементов: для `Array<int>`
   `end()-begin()` давало 12 вместо 3, `back()` читал мусор; const-версия
   `back()` возвращала ссылку на временный объект. Исправлено на
   `data() + size()` / `data()[size()-1]`. Для `char`/`BYTE` поведение не
   изменилось (поэтому `String` не затронут).
2. **`LIST<T>::emplace`** (`include/list.hpp`) — `static_cast<NODE<T>*>` от
   `BYTE*` (невалидный cast, не компилировался при инстанцировании).
   Заменён на `reinterpret_cast`, как в `push()`.
3. **`itows`** (`src/decode.hpp`) — ручной разворот строки писал в
   `buf[size-1]` вместо `buf[size-1-i]`, портя результат для чётных длин.
4. **`utf8d`** (`include/convert.hpp`) — таблица содержала только 256 байт
   классов символов; отсутствовали 144 байта переходов DFA, из-за чего
   `utf8d[256 + state*16 + type]` читал за пределами массива, и любой
   не-ASCII UTF-8 декодировался неверно. Таблица переходов достроена.
5. **`EntryPoint`** (`src/defined.hpp`) — макрос `RG_CATCH_ERROR` разворачивается
   в `return TryCatch(...)`, поэтому `return exit_code` был недостижим и код
   возврата пользовательского `rg_main` терялся (процесс всегда завершался с 0).
   Теперь возвращается код `TryCatch`, а при успехе — код `rg_main`.

## Известные проблемы, НЕ исправленные (задокументированы)

- **Файловый логгер не работает**: `Debug::add` никогда не накапливает
  `textErr`, поэтому `Debug::update()` всегда выходит рано и лог-файл не
  создаётся. Тесты покрывают консольный вывод, фильтрацию уровней и
  безопасность `update()`; файловый вывод не проверяется.
- **`RG_3DMatrix::fill(x,y,z,scalar)`** при `z > 1` использует индексацию
  `zz*y + yy*x + xx`, несовместимую с `get(x,y,z)` (`z*h*w + y*w + x`).
  Тесты покрывают согласованный случай `z == 1` и ручную запись через `get`.
- **`Matrix::operator*` / `operator*=`** вызывают `s_calloc`, который нигде
  не объявлен и не определён (ошибка линковки при инстанцировании).
  Не покрыты.
- **`GetTypePath`** ищет последнюю '.' во всей строке, не останавливаясь на
  разделителях пути: `"dir.d/file"` → `"d/file"`. Тест фиксирует это поведение.
- **`SYS_DEL_MEM`** обнуляет `head->size` до `munmap`, поэтому страница
  фактически не освобождается (утечка). Тест проверяет только обнуление
  указателя и заголовка.
- **`MEM_CELL_TEST`/`MEM_RAW_CELL_TEST`** возвращают 0 при успехе (семантика
  в стиле `strcmp`), что контринтуитивно; тесты фиксируют фактический контракт.
- **Не реализованы** (объявлены, но определений нет — тесты невозможны):
  `Map` (`include/map.hpp` пуст), `Raw_Pointer` (реализация в `src/pointer.hpp`
  целиком закомментирована), `RG_CRand`/`RG_Rand`/`Rand`/`RandRange`/
  `wstring_to_seed`, `RG_List`, `RG_ENCODE`, `RG_GetVersion`, `Lock::s_memtest`/
  `s_get_size`/`s_new`/`s_delete`/`s_calloc`.
- **`Converter::utf8_to_utf16`/`utf16_to_utf8`** на Linux вызывают
  `MultiByteToWideChar`/`WideCharToMultiByte`, которых здесь нет; кроме того,
  концепт `con_any_string` требует `value_type`, которого у `String` нет.
  Тесты используют сами примитивы `multi_byte_to_wide_char` /
  `wide_char_to_multi_byte`.
- **`Read()`** (`src/files.hpp`) — шаблон, определённый только в библиотечном
  TU и не объявленный в публичных заголовках; из пользовательского кода не
  инстанцируется. `Write()` объявлен тестами явно (extern).
- **`Console::Write(const char*, size_t)`** и `WriteLine(const char*, size_t)`
  объявлены, но не определены (свободные заглушки в `src/console.hpp` не
  являются членами класса). Покрыты только `String`-перегрузки.
- **`nop()`** — вызов без аргументов неоднозначен между `nop()` и `nop(...)`
  на GCC; тест вызывает вариатическую перегрузку.
- **`Open()` и `RunProgram()`** намеренно не покрыты: они запускают внешние
  процессы/десктоп-приложения (`xdg-open`, `fork`+`execl`), что недопустимо
  в автоматическом прогоне. `RG_CMD` покрыт на безопасных командах
  `true`/`false`. Их канонические snake_case-алиасы `open`/`run_program`
  (`include/kernel.hpp`) покрыты компиляционно: тест `frontend.canonical_aliases_system`
  берёт адреса с проверкой сигнатур, но не вызывает их.
