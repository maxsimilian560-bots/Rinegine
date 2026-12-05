# CHANGELOG — AI (qwen4-max)

Изменения, внесённые автономным агентом в ветку `wip` форка
`maxsimilian560-bots/Rinegine`. Формат — как в `CHANGELOG.md`.
Ветка `main` и релизные теги не трогаются. Хеши — после чистки истории
(старые хеши до 2026-11-28 недействительны).

# [0.3.0/docs-dark-theme] — 2026-12-05

## ADD

> Пользователь: «Сделай тёмную тему документации. А так же проверь, чтоб она была актуальной.»

- **Тёмная тема docs-html**: все цвета `assets/style.css` переведены в CSS-переменные; палитры `:root` (светлая) и `:root[data-theme="dark"]` (тёмная, контрастная) + fallback `prefers-color-scheme: dark` без JS. Переключатель «🌙 тёмная / ☀ светлая» в шапке навигации (`assets/nav.js`, `window.RgTheme`): выбор хранится в `localStorage["rg-theme"]`, по умолчанию — системная тема. Раннее применение без мигания — inline-скрипт в `<head>` **всех 61 страниц**. Захардкоженных цветов вне палитр не осталось (включая inline-style главной страницы).

## FIX

> Аудит актуальности: сверка всех страниц docs-html с текущим состоянием wip

- **Счётчики тестов**: kernel/index 380→**395** (+safe 400), allocator safe 385→**400**, sound/index 91→**139**, modules/index Sound 83→**139** / Entity 27→**31** / Kernel «23 инструмента»→**30**, setup 267→**395**, ci.html 380/385/91→395/400/139, crossplatform 380/91→395/139, format.html 10→**15** кейсов.
- **SSO String** (`string.html`): было «строка на Array<char>» — добавлен раздел SSO_Buffer (inline 128 Б, branchless, grow+try_extend, A/B-эффекты), обновлены append/find (memchr-скачок) и copy/move-семантика.
- **Пул узлов List** (`list.html`): добавлен раздел (чанки 64, freelist, эффекты A/B). **Маска Map** (`map.html`): note про `h & (cap-1)` и эффекты find/find_miss. **Array** (`array.html`): note про байтовый push_back для тривиально-копируемых и copy без zero-fill; исправлена склейка строк в sig-блоке.
- **Allocator** (`allocator.html`): баннер init в MEM-канале (RG_LOG_MEM, Log_Level>=5), `bool init()` вместо void, try_extend упоминает SSO_Buffer::grow.
- **Sound**: index.html — слои/интерфейс дополнены Echo/Chorus/Compressor/HrtfDataset/MidiFile/SoundFont/Synth/MidiSequence, убрано устаревшее «следующие этапы: MIDI/SoundFont, HRTF-датасеты» (реализовано); dsp.html — «без внешних данных» уточнено (датасеты RGHR подключаются).
- **Graphics platforms.html**: Win32-платформа реализована (было «следующий этап») — добавлен раздел Win32 (Window/WGL/VK_KHR_win32_surface, MinGW compile-тест); Android-интеграция EGL/GLES3 + VK_KHR_android_surface реализована (было «следующий этап»). Wayland EGL/VK и D3D12/текстуры D3D11 — по-прежнему следующие этапы (проверено по исходникам, оставлено).
- **rgctl вместо rgcmd** в быстрых стартах: index.html, basics/setup.html, basics/examples.html (включая устаревшую заметку про путь `$PWD` для rgcmd 0.2.2), modules/{graphics,sound,tokenize}/index.html — команды `./bin/rgctl -f <file>.rgset`; legacy rgcmd упомянут как запасной.
- **Навигация** (`nav.js`): заголовки Sound-разделов актуализированы («DSP (фильтры/эффекты/HRTF)», «Форматы (WAV/OGG/MP3/FLAC/MIDI/SF2)»); главная — список модулей Sound/Entity вместо «Audio».

## CHORE

- Проверки темы: `node --check nav.js` rc=0; node-смоук логики темы (системная тёмная по умолчанию, переключение, сохранение/чтение localStorage, явное применение) — OK. linkcheck 201/0, матрица покрытия 0, doxygen 0 ошибок.
- Батарея: Kernel 395 clang + 395 GCC, safe 400, Graphics 103×2, Sound 139, Entity 31, rgctl 73, 21 пример ALL-PASS, MinGW+NDK rc=0. Все тяжёлые операции — последовательно, nice -n 19.

# [0.3.0/allocator-banner-gate] — 2026-12-05

## FIX

> Пользователь: «у тебя всегда выводится Allocator is init! … я бы его либо в дебаг, либо в mem бы запихнул отладку»

- **Баннер «Allocator is init!» убран из безусловного вывода** (`Kernel::Allocator::init()`, `src/allocator.hpp`): `rg_cout` заменён на `RG_LOG_MEM` — канал MEM гейтится `RG_DEBUG` и `Debug::Log_Level` (default 4 = DEBUG, MEM = 5 отфильтрован). В релизе и обычном debug — тишина; видно только при mem-отладке (`Log_Level >= 5`), с таймстампом и записью в лог. Проверено на реальном примере (demo, RG_DEBUG-сборка): баннера в выводе нет. Публичный API не изменён.

## ADD

- **+1 тест-кейс** (Kernel **395**, safe **400**): `allocator.init_banner_gated` — свежий `Allocator` при default `Log_Level` не печатает баннер (StdoutCapture), при `Log_Level=5` MEM-строка появляется; уровень восстанавливается.

## CHORE

- Комментарий QuietAllocatorBoot в тестах Kernel обновлён (баннер теперь в MEM-канале; заглушение stdout сохраняет смысл для раннего лога).
- Батарея: Kernel 395 clang + 395 GCC, safe 400, Graphics 103×2, Sound 139, Entity 31, rgctl 73, 21 пример ALL-PASS, doxygen 0 ошибок, linkcheck 0, матрица покрытия 0 пробелов, MinGW+NDK rc=0. Все тяжёлые операции — последовательно, nice -n 19.

# [0.3.0/audio-continuation] — 2026-12-05

## ADD

> Бэклог #6 (выбор пользователя): продолжение аудио — эффекты, внешние HRTF-датасеты, MIDI/SoundFont-синтез. Без std, существующий публичный API не изменён.

- **Эффекты Delay/Chorus/Compressor**: `dsp/delay.hpp` — `Echo` (задержка с обратной связью, wet/dry) и `Chorus` (модулируемая задержка, LFO со сдвигом фазы 90° справа); `dsp/compressor.hpp` — `Compressor` (feed-forward пиковый детектор, связанный стерео, жёсткое колено, attack/release, makeup, `GainReductionDb()`). Обёртки `DelayEffect`/`ChorusEffect`/`CompressorEffect` в `high/effect.hpp` (ленивая перестройка, как у ReverbEffect).
- **Внешние HRTF-датасеты**: `dsp/hrtf_dataset.hpp` — `HrtfDataset` (загрузчик измеренных HRIR, формат **RGHR v1** — документированный little-endian контейнер без внешних зависимостей: magic/version/rate/count/hrir_len + записи az/el/HRIR L,R), `DatasetHrtf` (свёртка моно-входа с интерполяцией двух ближайших направлений по обратным расстояниям, ресемплинг HRIR под частоту устройства при Init, **fallback на ParametricHrtf** без датасета), обёртка `HrtfDatasetEffect`.
- **MIDI/SoundFont-синтез**: `format/midi.hpp` — `MidiFile` (SMF формат 0/1/2, big-endian, VLQ, **running status**, tempo map → секунды, SMPTE division, meta tempo/end-of-track, sysex-пропуск; `MidiEvent`, `TicksToSeconds`, `duration`); `format/soundfont.hpp` — `SoundFont` (SF2 RIFF 'sfbk': sdta/smpl, phdr/pbag/pgen/inst/ibag/igen/shdr, глобальные зоны, keyRange/velRange, генераторы offsets/coarse/fine/pan/ADSR/attenuation/sampleModes/rootKey; пресетные генераторы относительные; модуляторы игнорируются — документированный subset; `FindPreset` с fallback на банк 0, `ZonesFor` → `Sf2RenderZone`); `high/synth.hpp` — `Synth` (пул 32 голоса, ADSR, лупы 1/3, дробный шаг высоты, **pitch bend действует на звучащие голоса**, sustain-педаль, CC 0/7/64/120/123, voice stealing, `AllNotesOff`) и `MidiSequence` (проигрывание MidiFile блоками, `Done`/`Position`/`Restart`); живая подача в микшер — через `ProSound::Push`.
- **+48 тест-кейсов** (Sound **139**): dsp_delay (7), dsp_compressor (6), hrtf_dataset (8), midi (8), soundfont (8), synth (11). MIDI/SF2/RGHR-ассеты **генерируются в самих тестах** (байтовые сборщики в harness), внешние файлы не нужны. Тестовые ассеты-сборщики также в примере pro_sound.

## FIX

- **SMF-парсер: чанки MTrk без RIFF-выравнивания** — первая версия пропускала pad-байт после нечётного трека (в SMF выравнивания нет) и ломала формат 1; исправлено. `duration` учитывает end-of-track (а не только последнее событие).
- **Pitch bend** теперь пересчитывает шаг звучащих голосов при смене bend (раньше применялся только к новым нотам).
- Тестовый сборщик SF2: `PutName20` читал за NUL короткого строкового литерала (UB, сегфолт на -O2) — исправлено (чтение только до NUL).

## CHORE

- Примеры расширены (без новых): `dsp_synth` — секция Echo/Chorus/Compressor с проверками в --check; `pro_sound` — секция MIDI/SoundFont (ассеты в памяти, MidiSequence → ProSound, 94 блока ≈ 0.5 с ноты). docs-html: dsp.html (задержки/компрессор/RGHR-датасеты), effects.html (4 новые обёртки), formats.html (MIDI/SF2), entities.html (Synth/MidiSequence), examples.html; README модуля и сюиты обновлены. Матрица покрытия: внутренние хелперы парсеров добавлены в PRIVATE-список (insert/sort — артефакты вызовов Kernel API, покрыты в Kernel).
- Батарея: Sound 139, Kernel 394 clang + 394 GCC, safe 399, Graphics 103×2, Entity 31, rgctl 73, 21 пример ALL-PASS, doxygen 0 ошибок, linkcheck 201/0, матрица покрытия 0 пробелов, MinGW+NDK rc=0. Все тяжёлые операции — последовательно, nice -n 19.

# [0.3.0/frontend-ergonomics] — 2026-12-05

## ADD

> Бэклог #5 (выбор пользователя): эргономика фронтенда — аддитивная унификация именования и алиасов, публичный API не ломается

- **Канонические snake_case-алиасы свободных функций Kernel** (`include/kernel.hpp`): `is_substring_at` (все 4 перегрузки), `to_lower_str`, `is_directory`, `create_folder`, `remove_folder` (String+WString), `file_load`, `is_file`, `get_type_path`, `get_last_error_string`, `key_is`, `key_is_press`, `test_key_is`, `set_color_console`, `open`, `run_program`. Legacy-имена (`isSubstringAt`/`tolowstr`/`FileLoad`/`RG_IsFile`/…) продолжают работать — алиасы форвардят в них; rgctl и старый код не затронуты. Единый стиль фронтенда: типы — PascalCase, функции/методы — snake_case (паттерн уже принят в SysTime/Console/Allocator).
- **Shorts (`Rinegine/WIP/Shorts`)**: алиасы `S = Sound` и `E = Entity` (гарды `RINEGINE_WSOUND`/`RINEGINE_WENTITY`); исправлена опечатка `RINEGINE_WNEt` → `RINEGINE_WNET` (алиас `N` для Net не включался никогда). В доках зафиксировано правило «Shorts подключать ПОСЛЕ заголовков модулей» (гарды определяются входами модулей).
- **+2 тест-кейса** (Kernel **394**, safe **399**): `frontend.canonical_aliases` (алиас == legacy на строках/папках/файлах, WString-перегрузки — адресом), `frontend.canonical_aliases_system` (клавиши/цвет консоли; `open`/`run_program` — только адрес и сигнатура, без запуска внешних процессов). Compile-time проверки алиасов Shorts в драйверах Graphics/Sound/Entity: `static_assert(Util::is_same_v<rg::G::Scene, Graphics::Scene>)` / `rg::S::AudioScene` / `rg::E::World` (Shorts перенесён после инклюдов модулей). Счётчики кейсов сюит не изменились: Graphics 103, Sound 91, Entity 31.

## FIX

- **`other_define.hpp`: убран лишний `#include <functional>`** — `Action` это собственный type-erased callable (`defined.hpp`), `std::function`/`std::bind`/`std::hash` нигде в modules-wip не используются.

## CHORE

- Примеры `kernel_tools`/`own_tools` переведены на канонические имена (`create_folder`/`file_load`/`remove_folder`/`is_directory`). docs-html: `services.html`/`files.html` — сигнатуры алиасов и примеры на новых именах, `setup.html` — Shorts `S`/`E` и порядок инклюдов. README сюиты Kernel: алиасы `open`/`run_program` покрыты компиляционно (как и сами Open/RunProgram — намеренно без запуска внешних процессов).
- Батарея: Kernel 394 clang + 394 GCC, safe 399, Graphics 103×2, Sound 91, Entity 31, rgctl 73, 21 пример ALL-PASS, doxygen 0 ошибок, linkcheck 0, матрица покрытия 0 пробелов, MinGW+NDK rc=0. Все тяжёлые операции — последовательно, nice -n 19.

# [0.3.0/bench-optimization] — 2026-12-04

## FIX

> Оптимизация типов ядра по данным полных прогонов rinegine-benchmark (выбор пользователя после UX-аудита)

- **String/find — наивный O(n·m) `Algo::search` → скачок по первому символу** (`CharTraits::find`, memchr для char) + `compare` хвоста: **132.23 → 4.38 мс (30.2x)** на 100k поисков иголки в конце 1000-символьной строки.
- **String — SSO (small-string optimization)**: внутренний буфер `Array<type>` заменён на `SSO_Buffer<type>` — короткие строки (≤127 символов для char, inline-бюджет 128 байт) хранятся inline **без аллокации**, длинные — в куче. Branchless-представление (единый указатель `m_data` на inline/кучу, `m_size`/`m_cap` без ветвлений в горячем пути) + `try_extend` при росте (рост последнего блока аллокатора на месте, без memcpy — как в `Array::reserve`). Публичный API String не изменён. Эффект (чередующийся A/B, 24 сэмпла): **construct 0.88 → 0.25 мс (3.49x)** — 100-символьная строка теперь inline; **copy 1.92x** (median); append_char 0.99x / append_str 1.00x (паритет — `try_extend` устранил регресс реаллокаций, который давала наивная SSO без try_extend: append_str 0.62x). find 27x (см. ниже).
- **Array push_back** — байтовая адресация без делений на sizeof; для тривиально-копируемых типов прямое присваивание из регистра (без `&value`-spill на стек, который давал регресс 1.25x в первой версии фикса). Условие роста `size + sizeof(type) > real_size`: **исправлено переполнение блока** для типов, чей sizeof не делит выровненную ёмкость 64 (vec3=12: элемент на смещении 60 писал за границу 64-байтового блока → порча кучи, сегфолт в mods-тестах). Итог: push_back **0.92 → 0.71 мс (1.30x)**, push_back_reserved **0.94 → 0.70 (1.34x)**.
- **Array copy-конструктор** — reserve + размер без zero-fill + одна копия (resize value-инициализировал элементы впустую перед memcpy): **0.60 → 0.49 мс (1.23x)**.
- **Map** — индекс бакета через маску `h & (cap-1)` для степеней двойки вместо деления `%` (fallback на `%` сохранён для произвольного `Rehash(newcap)`): find **1.01 → 0.87 (1.16x)**, find_miss **1.38 → 0.75 (1.83x)**, insert **8.56 → 6.67 (1.28x)**, erase **8.39 → 6.78 (1.24x)**.
- **LIST — пул узлов**: чанки по 64 узла одним вызовом аллокатора + bump-курсор + freelist освобождённых узлов; erase/clear больше не дёргают аллокатор per-node. push_back **7.88 → 4.09 (1.93x)**, push_front **7.99 → 4.08 (1.96x)**, insert_middle **5.78 → 1.88 (3.08x)**, erase_middle **4.65 → 2.03 (2.28x)**, clear **8.78 → 4.11 (2.14x)**, iterate **2.27 → 1.73 (1.31x)**.
- **LIST emplace не устанавливал `prev`** (существующий баг): узел вставлялся с prev=nullptr, erase такого узла отрывать голову списка — исправлено (`prev = _end`).

## ADD

- **+12 тест-кейсов** (Kernel **392**, safe **397**): string.find_fast_path (граничные случаи memchr-поиска), string.copy_direct, **string.sso_inline_short / sso_transition / sso_move_copy** (inline-хранение, рост inline→heap, move/copy inline- и heap-строк), list.node_pool (чанки/freelist/clear+refill), list.node_pool_nontrivial (деструкторы ровно один раз, emplace), map.rehash_non_pow2, map.find_many, array.push_back_fast_path, array.push_back_odd_sizeof (регрессия переполнения vec3), array.copy_no_zero_fill.

## CHORE

- Методика: **полные A/B-прогоны ВСЕХ 6 секций** (бинарь со старым ядром из worktree 99eb184f против нового, одинаковые текущие условия, 10 репетиций, taskset -c 0, вся секция целиком): **list** — push_back 7.92→3.87 (**2.05x**), push_front 7.48→4.44 (**1.69x**), insert_middle 3.91→1.72 (**2.27x**), erase_middle 4.36→1.86 (**2.35x**), clear 9.21→3.96 (**2.32x**), iterate 1.19x; **string (SSO)** — find 125.85→4.89 (**25.7x**, стабильно); **construct 0.96→0.26 (3.63x)** — 100-символьная строка теперь inline без аллокации (стабильно во всех раундах); copy — шум-доминированная операция (разброс одного бинаря 4–86 мс между раундами из-за zram): контрольный чередующийся A/B (24 сэмпла) даёт **1.92x** в пользу SSO, одиночные полные раунды колеблются 0.7–1.9x; append_char 1.04x / append_str 0.99x / iterate 1.00x (паритет — `try_extend` в grow() устранил регресс реаллокаций наивной SSO); **array** — copy 0.60→0.39 (**1.52x**), push_back 0.83→0.67 (**1.24x**), push_back_reserved 0.86→0.64 (**1.33x**), insert/erase/iterate ~1.0x; **map** — find 0.96→0.68 (**1.42x**), find_miss 1.20→0.73 (**1.66x**), insert_dup 9.04→6.52 (**1.39x**), erase 1.07x, insert 1.02x; **allocator** 0.98–1.08x, **pointer** 0.98–1.06x (код аллокатора/pointer не менялся — это пол шума машины). **Стабильных регрессий >10% нет** (аллокатор/pointer не менялись — их колебания 0.9–1.08x это пол шума машины; copy шум-доминирован, контрольный A/B 1.92x в пользу SSO). Сравнение с базовым уровнем 2026-12-02 искажено дрейфом среды (zram) — решающее доказательство именно A/B в одинаковых условиях. Финальные полные прогоны нового ядра перегенерировали README/графики бенчмарк-репо (main e32c26f).
- Батарея после оптимизаций (с SSO): **Kernel 392/392 clang + 392/392 GCC, safe 397/397**, **Graphics 103/103 ×2**, **Sound 91/91**, **Entity 31/31**, **rgctl 73/73**, 21 пример ALL-PASS, doxygen 0 ошибок, link-check 198/0, матрица покрытия **0 пробелов** (private-хелперы пула/маски/SSO добавлены в PRIVATE-список скрипта), MinGW+NDK всех модулей rc=0. Попутно убран задвоенный `if (RG_IsFile(...))` в обработчике ошибок defined.hpp. Все тяжёлые операции — последовательно, nice -n 19.

# [0.3.0/ux-audit] — 2026-12-04

## FIX

> Пользователь: «проверь как пользователь работу с фреймворком, включая сборку бинарников… точно ли всё работает, удобно ли, понятно ли. И поправь неудобные, неприятные, сломанные моменты»

- **Свежий клон не собирал Graphics/Sound/Entity (13 из 21 примера падали)**: сабмодуль `vendor/include/stb` в новом клоне пуст, а README не говорил про инициализацию. Добавлен шаг 0 `git submodule update --init vendor/include/stb` + подсказка про `clone --recursive`; в `build.sh` Graphics/Sound/Entity — понятная preflight-проверка stb с точной командой вместо cryptic `fatal error: 'stb/stb_image.h' file not found`.
- **rgctl --init**: (а) позиционное имя `--init <name>` раньше давало «неизвестная команда» — теперь принимается (и `--name N` сохранён); (б) в скаффолд вшивался абсолютный путь форка с машины сборки бинаря — теперь форк определяется в рантайме (кандидаты рядом с CWD, fallback RGCTL_FORK); (в) имя с путём (`--init /tmp/x`) ломало создание файлов — валидация с понятным сообщением.
- **Kernel (defined.hpp)**: обработчики ошибок звали `RG_CMD(log_path)` даже когда лог-файл не создан (свежий клон без `Logs/`) — shell-шум «Нет такого файла» при прогоне тестов. Теперь открытие лога только если файл существует (`RG_IsFile`).
- **rgctl build.sh**: кэш `kernel.o` помечается штампом архитектуры+компилятора — чужой объект (x86-64 на aarch64/Termux, ошибка `incompatible with aarch64linux`) автоматически пересобирается. Верифицировано: чужой штамп → пересборка, свой → кэш.

## CHORE

- UX-аудит «как новый пользователь»: свежий клон wip → все команды README → 4 WIP-библиотеки через rgctl (temp, корневые .a не тронуты) → все 21 пример через bin/rgctl + headless-запуск (Xvfb/--check): **21/21 ALL-PASS**. rgctl UX: --help/--version/--parse/no-args rc=0; несуществующий файл, неизвестный флаг, битый rgset, --init с путём → rc=1 с понятными сообщениями; attached -f работает. Тесты: Kernel 380, rgctl 73.
- Батарея после фиксов: Kernel 380 clang + 380 GCC, safe 385, Graphics 103×2 (перезапуск после SIGPIPE в окно дефицита памяти — rc=0), Sound 91, Entity 31, examples ALL-PASS, doxygen/linkcheck/coverage, MinGW+NDK rc=0. Все тяжёлые операции — последовательно, nice -n 19 (машина 1 ядро/~2 ГБ, живые почта+сайт).

# [0.3.0/gitignore-copy-fix] — 2026-12-03

## FIX

> Пользователь (Termux): сборка rgctl против свежего клона форка падает — `algo/set.hpp:17: fatal error: 'copy.hpp' file not found`

- **`modules-wip/Kernel/include/algo/copy.hpp` не был в git**: паттерн `.gitignore` `*copy*` игнорировал любой файл с «copy» в имени, поэтому созданный при std-удалении заголовок (Algo swap/move/copy/fill/reverse/equal/destroy, 161 строка) жил только локально и отсутствовал в клонах. Паттерн сужен до `* copy*` / `* - Copy*` (резервные копии с пробелом), `copy.hpp` добавлен в git. Проверено чистым клоном wip: сборка ядра, rgctl (RG_FORK=клон) и примера через rgctl — rc=0.

# [0.3.0/readme-rework] — 2026-12-02

## CHORE

> Пользователь: «Исправь README, мне не очень нравится, как он оформлен… сохрани идею, но переработай… это открытый репозиторий на гитхабе»

- **README.md переработан** для публичного GitHub: чистая структура (бейджи только актуальных зависимостей — C++23/clang/CI/Freetype/stb/MinGW; убраны GLFW/OpenAL/glad/curl и закомментированный HTML), таблица модулей Kernel/Graphics/Sound/Entity, актуальные счётчики тестов (Kernel 380 clang+GCC, safe 385, Graphics 103×2, Sound 91, Entity 31, rgctl 73), статус wip (std-free ядро, кроссплатформенность, CI), быстрый старт через `tests build.sh` + `bin/rgctl`, каталог 21 примера, ссылка на бенчмарк-репо с графиком, соглашения фронтенда, лицензия. Идея и ссылки мейнтейнера сохранены (Telegram/сайт/Wiki/X/VS Code-расширение).
- Проверено: все команды быстрого старта из README выполнены rc=0 (build.sh, kernel_tests 380/380, rgctl kernel_tools/run_demo, xvfb-run gui_demo); 8 локальных ссылок — 0 битых; корневые библиотеки и CHANGELOG.md не тронуты.

# [0.3.0/rgctl-build-all] — 2026-12-02

## FIX

> Пользователь: «не смог собрать с помощью rgctl какой-то пример с гуи… попробуй всё собрать через rgctl… жёсткую проверку на папку Rinegine убери»

- **rgctl: провал сборки возвращал 0** — `RG_CMD` возвращает сырой `system()`-статус (код<<8), `exit(256)` усекался шеллом до 0; ошибки компиляции/линковки выглядели успехом. В rgctl добавлено декодирование wait-status (`cmd_status`, WEXITSTATUS-эквивалент) для компиляции и запуска; проверено fail-probe (несуществующий source → rc=1).
- **rgctl build.sh: убрана жёсткая проверка папки Rinegine** (обязательный `../../Rinegine` + exit 2) — гибкое определение форка: `RG_FORK` либо кандидаты (../../Rinegine, ../Rinegine, ./Rinegine, ../../../Rinegine, ~/workspace/Rinegine); MinGW-шаг более не валит сборку при отсутствии кросс-компилятора (мягкий SKIP). Проверено сборкой из копии каталога без ../../Rinegine (RG_FORK задан) — rc=0.
- **example.rgset** ссылался на `/usr/local/Rinegine` и старую `-lrg-kernel` — переведён на WIP-ядро форка (`-I./ -L./ -lrg-wip-kernel`).
- **21 примеров-rgset**: libs теперь приоритетно ищут библиотеки в `tests/modules-wip/*/build` (локальные сборки без `-march=native` мейнтейнера), fallback `-L./` сохранён. Причина: корневая `librg-wip-kernel.a` — сборка мейнтейнера с BMI2 (`mulx`, 41 инструкция), на CPU без BMI2 — SIGILL (rc=132); плюс устаревшие символы (undefined `RemoveFolder`). Корневые библиотеки НЕ перезаписывались.
- **Единый путь компиляции clang**: `tests/modules-wip/Kernel/build.sh` и `build_safe.sh` переведены с `-S → assemble` на прямой `-c` (как Graphics/Sound/Entity и rgctl). Причина: asm-метки LinkTest (interPoint.hpp, декоративные ANSI-имена) различаются между `-S` и `-c` путями clang — пример, собранный rgctl (прямой `-c`), не линковался с `-S`-библиотекой ядра (undefined LinkChecker). GCC-путь (`-S` + sanitize_asm.py) сохранён. Проверено: Kernel 380/380, safe 385/385 на прямом пути.
- **examples/demo.cpp** подключал стабильное ядро без `RG_WIP` (`Kernel::endl` отсутствовал) — добавлен `#define RG_WIP`; example.rgset собирает его на WIP-ядре.

## CHORE

- Обновлён бинарь `bin/rgctl` (исходники rgctl живут в Rinemest/rgctl и не коммитятся). Все 4 WIP-библиотеки (linux-wkernel/wgraphics/wsound/wentity) собраны через rgctl rc=0 (в temp-каталог, корневые .a не перезаписаны). **Все 21 пример собран через `bin/rgctl` и запущен headless rc=0** (GUI под Xvfb, Sound --check): examples via rgctl ALL-PASS. Тесты rgctl **73/73**. Батарея после унификации пути компиляции: **Kernel 380/380 clang + 380/380 GCC**, **safe 385/385**, **Graphics 103/103 ×2**, **Sound 91/91**, **Entity 31/31**, Kernel/Graphics/Sound/Entity MinGW+NDK rc=0, 22 примера (ручная сборка) ALL-PASS, doxygen 0 ошибок, linkcheck 198/0, матрица покрытия 0 пробелов — BATTERY ALL-PASS. .gitignore дополнен новыми example-бинарями. Не тронуты: CHANGELOG.md, main, корневые библиотеки, modules-wip.

# [0.3.0/allocator-page-fix] — 2026-12-02

## FIX

> Баг найден бенчмарком `RG::K::String/copy` (rinegine-benchmark): сегфолт в `RawArray::reserve` после ~>16k копий строки

- **Allocator::deallocate** освобождал **текущую** страницу (`heap.ptr`) вместо опустевшей **старой** (`head`): когда последняя ячейка старой страницы освобождалась при живых аллокациях на новой, `SYS_DEL_RAW_MEM(heap.ptr,…)` делал munmap активной страницы и обнулял `heap.ptr`, а `heap.next`/`heap.end` оставались указателями в unmapped-регион — следующий `allocate` возвращал невалидную память (сегфолт в memcpy/reserve). Теперь освобождается именно `head` (страница корректно отцепляется от цепочки).
- **Allocator::size_of_allocate** не инициализирован (UB для локальных/стековых аллокаторов; размер первой страницы — мусор) — добавлен инициализатор `= 0` (детерминированная первая страница 16 МБ).

## ADD

- **allocator.free_empty_old_page** — регрессионный тест: локальный Allocator, ячейка на странице 1 + блок 17 МБ (страница 2), освобождение обоих, повторный allocate+запись. На старом коде — сегфолт, на исправленном — проходит. Kernel **380** кейсов, safe **385**.

## CHORE

- Баг найден бенчмарком `RG::K::String/copy` репозитория rinegine-benchmark (сегфолт в `RawArray::reserve` после заполнения первой страницы пула). Проверено прямыми прогонами после чистой пересборки: **Kernel 380/380** (clang), **safe 385/385**, **GCC 380/380**, **Graphics 103/103 ×2 (SSE2+AVX)**, **Sound 91/91**, **Entity 31/31**, **rgctl 73/73** (+Win32); Kernel/Graphics/Sound/Entity MinGW+NDK rc=0; **22 примера ALL-PASS rc=0**; doxygen 0 ошибок; docs-html **198 ссылок / 0 битых**; матрица покрытия 0 необоснованных пробелов. Счётчики тестов обновлены в доках (380/385). Не тронуты: CHANGELOG.md, main, rg_cout/rg_cin/rg_main, RG_ макросы, корневые библиотеки.

# [0.3.0/interface-coverage] — 2026-12-02 (`b1122ee2` и далее)

## ADD

> Аудит и полное покрытие публичного интерфейса (заголовки modules-wip) тестами, примерами и документацией

- **Тесты публичного API** (+37 кейсов): Kernel **379** — Allocator::try_extend (2), Matrix fill/randomFill/randomBoolFill/randomAddFill/randomBoolAddFill/smoothScale/matrix3d reInit (9), Map move-only значения + явный Rehash/BucketCount (2), Array fill/fillfull/fill_ptr/resize_uninit/set_size_uninit (4), Fmt-внутренности WriteUInt/WriteInt/ParseSpec/Arg/Emit (5), концепты и трейт-структуры (test_concepts.hpp, 2 + static_assert), InitFolder; Graphics **103** — Renderer public API (Perspective/Frustum/SetViewport/SetVSync/SetUniformFloat/Int/Mat4/Params), Object3D/Background SetTexture, Sprite UpdateFramePixels, Camera Apply, Scene/Object OnBackendChanged, X11 show/hide; Sound **91** — mixer пост-сеттеры/геттеры/цепочки, detail::Cubic/SampleAt, RingBuffer Available/Clear, public_api типы (SoundEntity/Listener/GameSound/Music/CombFilter/AllPassFilter/DeviceInfo/BackendApi/Voice/Effect); Entity **31** — Component base-полиморфизм, Attach, GetAabb, GetComponent.
- **4 новых идеологически разных примера** (все 22 примера собираются/работают rc=0): `threading_demo` (Thread/Mutex/LockGuard/SpinLock/SpinGuard/Atomic FetchAdd/CAS/Action в потоке), `containers_demo` (Map<String,UniquePtr>/SharedPtr UseCount/UniquePtr move/List/Array+Algo sort/find/fnv1a), `dsp_synth` (генерация sine/square/saw + Biquad LowPass/HighPass/OnePole/DelayLine/SchroederReverb, --check), `fullstack_demo` (Entity World::Draw + Graphics-рендер + Sound под Xvfb, --frames). + rgset-конфиги.
- **Документация публичного интерфейса**: новые `pointer.html` (UniquePtr/SharedPtr/Raw_Pointer) и `map.html`; справочники методов Entity (все классы), Sound (Mixer/RingBuffer/DSP/декодеры/сущности), Graphics Renderer; Kernel matrix random*/fill, Array fill/fillfull, Util трейты-структуры/концепты (con_string/con_wstring/Convertible/Base_String_Compare_*), Main/ArgReader, нереализованные объявления kernel.hpp; examples.html (+6 примеров); счётчики тестов обновлены во всех доках.
- **scripts/coverage_matrix.py**: матрица покрытия публичного интерфейса тестами/доками с обоснованными исключениями (compiler-builtins/intrinsics, платформенные API Win32/POSIX/Android/X11, макросы, параметры шаблонов, приватные внутренности, vendored dr_libs/stb, нереализованные объявления, Windows-only обёртки). **0 необоснованных пробелов** по всем 4 модулям.

## FIX

- **Matrix::fill(scalar)** звал несуществующие `Array::fill`/`fillfull` (ошибка компиляции при инстанцировании) — добавлены `Array::fill(value)`/`fillfull(n,value)`/`fill(n,arr)`; `Matrix::fill(x,y,scalar)` теперь resize+fill.
- **Fmt::Arg** печатал адрес вместо строки для `const char*`/`char*` (`__is_pointer` перехватывал раньше строковой ветки) — порядок веток исправлен, nullptr → "(null)".
- **Map<K,V>** не поддерживал move-only V (UniquePtr) — добавлен `Insert(const K&, V&&)`, Rehash перемещает элементы; `BucketCount()`.
- **Base_String**: добавлены `value_type` и const `data()` (удовлетворяет con_string/con_wstring).
- **CHECK(true)-заглушки** (10 шт. в Kernel/Graphics/Entity) заменены осмысленными проверками.

## CHORE

- Проверено прямыми прогонами после чистой пересборки: **Kernel 379/379** (clang), **safe 384/384**, **GCC 379/379**, **Graphics 103/103 ×2 (SSE2+AVX)**, **Sound 91/91**, **Entity 31/31**, **rgctl 73/73** (+Win32); Kernel/Sound/Entity MinGW+NDK rc=0; **22 примера ALL-PASS rc=0**; doxygen 0 ошибок; docs-html **198 ссылок / 0 битых**; матрица покрытия 0 необоснованных пробелов. Не тронуты: CHANGELOG.md, main, rg_cout/rg_cin/rg_main, RG_ макросы.

# [0.3.0/std-free] — 2026-12-02 (`23823d04` и далее)

## ADD

> Полное удаление std: собственный initializer_list, тесты/примеры/доки своих версий, оптимизация String/Allocator

- **Собственный `std::initializer_list`**: корневой заголовок `initializer_list` (затеняет системный через `-I./`) — `namespace std`, layout Itanium ABI (`const T*` + `size_t`), приватный ctor `(const T*, size_t)` (вызывает только компилятор для `{a,b,c}`), `size/begin/end` + свободные `begin/end`, алиас `Kernel::initializer_list`. Компилятор использует его для brace-init (probe `-H`: `. ./initializer_list`). `-I./` добавлен во все пути сборки: Kernel `build.sh`/`build_safe.sh`, Sound/Graphics `build.sh` (kernel-lib), `linux-wkernel.rgset` (`include`). **`grep std::` по `modules-wip` пуст.**
- **`Kernel::RemoveFolder(String/WString)`** — рекурсивное удаление каталога/файла (POSIX opendir/readdir/unlink/rmdir; Win32 FindFirstFile/DeleteFile/RemoveDirectory); отсутствующий путь — успех. Замена `std::filesystem::remove_all` в тестах и примерах.
- **`Util::is_copy_constructible_v` / `is_copy_assignable_v`** — через requires-выражения (без std-traits, переносимо GCC/MinGW).
- **Тесты своих версий** (+36 кейсов): `test_console_stream.hpp` (8: OutStream типы/endl/raw/FILE*, InStream токены/WString/пробелы), `test_action.hpp` (8: вызов/захват/move/пустой/проброс исключений/TryCatch/функтор + static_assert некопируемости), `test_wstring.hpp` (10: широкие литералы/append/compare/find/copy/itows/wide-folder/length), `test_initializer_list.hpp` (7: brace-init Array/RawArray/пустой/нетривиальные/range-for/прямой ctor компилятором + static_assert layout/приватности), folder +3 (remove_recursive/remove_missing/remove_file).
- **Пример `examples/own_tools.cpp`** + `own_tools.rgset`: FormatToN, Buffer, OutStream/InStream, Action/TryCatch, WString, initializer_list, RemoveFolder — без std.

## CHG

- **std убран из tests/ и examples/**: C-функции через `std::` → неквалифицированные (`strcmp/strncmp/memcmp/strlen/fflush/freopen/fprintf`); `std::move`→`Util::move`; `std::stoi`→C `strtol`; `std::numeric_limits`→литералы; `std::string_view` в harness→`String::find`; `catch(std::exception)`→`catch(String/const char*/...)`; `std::filesystem::remove_all`→`RemoveFolder`; `std::endl`→`Kernel::endl`; GCC-шим `compat/gcc.hpp` — собственные специализации вместо `std::is_integral`. Остались только interop-тесты сравнения свой-vs-std (`string.ctor_std_string`, `debug.std_string_overload`). `bench_std.cpp` удалён (бенчмарк-программы — отдельная будущая цель; замеры ad-hoc).
- **Base_String на CharTraits**: length/copy/assign/compare вместо char-only `strlen/memcpy/memset/strcmp` — `WString` полноценно работает (широкие литералы, append, find, compare); Iterator-ctor расширяет char→wchar_t посимвольно; `length()` для wchar_t = size(); move-конструктор/move-присваивание; NUL-инвариант (ёмкость ≥ size+1, data()[size]==0) поддержан в copy-ctor/reserve/resize/clear/операторах.
- **Оптимизация String/Allocator** (свои версии быстрее std):
  - **Выравнивание bump-шага** до `alignof(max_align_t)`: произвольные размеры (логи/Console) больше не сдвигают пул — исправлен баг невыровненных wchar-буферов (`wcslen`/SSE читали мусор, копия WString теряла символ).
  - **`Allocator::try_extend(ptr, old, new)`**: последний блок пула расширяется на месте (без allocate/copy/deallocate); в safe-режиме перезаписываются head.size и хвостовые канарейки. Используется в `RawArray::reserve`.
  - **`Array::resize_uninit` / `set_size_uninit`**: рост логического размера без zero-fill; горячий путь `operator+=` — одна проверка ёмкости + копия + NUL (без двойного reserve/resize).
  - **Ad-hoc замер** (release -O2, временный probe, не бенчмарк-программа): строковый append **5.7×** быстрее `std::string`, посимвольный **1.8×**; содержимое побайтово IDENTICAL.
- **Документация своих версий**: новые `docs-html/modules/kernel/format.html`, `console_stream.html`, `action.html`, `initializer_list.html` + nav.js; обновлены `string.html` (WString/append/NUL-инвариант), `allocator.html` (выравнивание/try_extend), `files.html` (RemoveFolder, CreateFolder без исключений), `util.html` (новые трейты, Hash<String>), `array.html` (resize_uninit), `index.html`; Kernel README (355 кейсов / 45 сюит, новые сюиты в карте, std-free политика). Doxyfile INPUT += корневой `initializer_list`.

## CHORE

- Проверено прямыми прогонами после чистой пересборки: **Kernel 355/355** (clang), **safe 360/360**, **GCC 355/355**, **Graphics 100/100 ×2 (SSE2+AVX)**, **Sound 83/83**, **Entity 27/27**, **rgctl 73/73** (+ Win32 rgctl.exe); Kernel/Sound/Entity MinGW+NDK rc=0; **все 18 примеров** собираются/работают rc=0 (headless: --frames/--check); doxygen 0 ошибок; docs-html **192 ссылки / 0 битых**. Не тронуты: CHANGELOG.md, main, rg_cout/rg_cin/rg_main, RG_ макросы.

# [0.3.0/allocator-safe-ci] — 2026-12-01 (`801d34c7` и далее)

## ADD

> Пункт №4 бэклога, этапы 2+3: compile-time safe-режим Allocator + CI

- **SafeAllocator как compile-time режим Allocator**: пустой макрос `RG_ALLOCATOR_SAFE` выбирает режим при компиляции. По умолчанию — быстрый bump-путь Allocator (производительность не меняется); при определении макроса — per-block head+tail канарейки (`MEM_HEAD` + `SafeMemTail`) прямо в пуле: `allocate` пишет их, `deallocate` сверяет и логирует порчу (выход за границы), `check(ptr)` — целостность head+tail. `Array`/`String` ходят через Allocator и получают защиту автоматически. Выбор compile-time → без runtime-накладных расходов в быстром режиме.
- **SafeAllocator согласован**: общий `SafeMemTail` с safe-режимом Allocator, doc-связь; остаётся всегда-safe изолированным (per-page) вариантом.
- **Тесты safe-режима**: `test_allocator_safe.hpp` (+5 кейсов под `#ifdef RG_ALLOCATOR_SAFE`: check_ok, tail_corruption, head_corruption, overrun_detected, array_works); `build_safe.sh` (`-DRG_ALLOCATOR_SAFE`). Дефолтный Kernel **309/309**, safe-сборка **314/314**.
- **CI GitHub Actions** (`.github/workflows/ci.yml`, push/PR в `wip`): job `linux-native` (clang; Kernel + safe-тесты, Graphics под Xvfb, Sound, Entity, doxygen с падением при ошибках, link-check) и job `cross-checks` (MinGW + Android NDK r26b; Kernel/Sound/Graphics/Entity compile-чеки). YAML валиден (`yaml.safe_load`); команды — локально проверенные скрипты.
- **scripts/docs_link_check.py**: коммитимый link-check docs-html (href/src → файлы).
- **Документация**: `allocator.html` (safe-режим), `basics/ci.html` + nav.js, Kernel README (режим + build_safe + CI).

## CHORE

- Проверено прямыми прогонами: **Kernel 309/309** (дефолт) и **314/314** (safe), **Graphics 100/100 (SSE2+AVX)**, **Sound 83/83**, **Entity 27/27**, **rgctl 73/73**; Kernel/Sound/Entity MinGW+NDK rc=0; doxygen 0 ошибок; docs-html 180 ссылок / 0 битых. Пункт #4 бэклога завершён полностью (этапы 1+2+3).

# [0.3.0/std-removal] — 2026-12-01 (`94a7d110` и далее)

## CHG

> Аудит и удаление std из фреймворка (собственные версии, минимум потокобезопасности)

- **Аудит**: поиск `std::` по всем модулям — все 187 вхождений были в Kernel (Graphics/Sound/Entity = 0).
- **Заменено собственными версиями**: `std::format`→`Kernel::FormatToN`/`Buffer`; `std::cout/cin/endl/wcout/wcin`→`OutStream`/`InStream` (C stdio, без locale/локов); `std::wstring`→`WString` (`Base_String<wchar_t>`); `std::string`→`String`; `std::chrono`→C time (`clock_gettime`/`localtime`); `std::filesystem`→POSIX `stat`/`mkdir`; `std::ifstream/ofstream`→`Kernel::File`/`Stream`; `std::function<void()>`→`Action` (type-erasure на Allocator); `std::move/forward/swap`→`Util`; `std::size_t/memcpy/memcmp/strcmp/strlen`→`size_t`/`__builtin_*`; `std::underlying_type_t/is_signed_v/is_floating_point_v`→переносимые `Util`-трейты; `std::fill/uninitialized_fill/transform/tolower/views`→циклы; `std::to_string`→`Kernel::to_string`; Hash-специализации `std::string_view/u32string_view` удалены.
- **Тримминг заголовков**: из `include.hpp` удалены `<iostream>/<atomic>/<mutex>/<thread>/<functional>/<format>/<filesystem>/<fstream>/<chrono>/<source_location>/<typeinfo>/<limits>/<stdexcept>/<type_traits>`; оставлены C-заголовки и `<string>` (interop-тесты).
- **Геометрический рост** `RawArray::reserve` (амортизированный O(1) append).
- **Переносимость GCC/MinGW**: `Util::is_signed_v/is_floating_point_v` вместо clang-only builtins; `Base_String` Iterator-ctor constrained `!is_integral`; `folder` `::stat`+`<sys/stat.h>`; console `stdout` без `::` (макрос MinGW).
- **Бенчмарк** (`bench_std.cpp`): `FormatToN` ~2x быстрее `std::format`, точность побайтово IDENTICAL. `String` append медленнее `std::string` (накладные расходы собственного Allocator) — документированный компромисс.

## NOTE

- `std::initializer_list` алиаснут в `Kernel` (`using std::initializer_list;`) — это compiler-intrinsic для brace-init `{a,b,c}`, не заменим пользовательским кодом без слома list-initialization; единственное оставшееся `std::` в коде фреймворка.
- Проверено: Kernel 319/319, Graphics 100×2, Sound 83, Entity 27, rgctl 73; Kernel/Sound/Entity MinGW+NDK rc=0.

# [0.3.0/kernel-threading] — 2026-12-01 (`33d2e61e` и далее)

## ADD

> Пункт №4 бэклога, этап 1: инструменты потоков ядра (без std) + миграция Sound

- **Kernel::Atomic<T>** (include/atomic.hpp): lock-free атомарная переменная на `__atomic` builtins (trivially copyable T ≤8 байт) — Load/Store/Exchange/CompareExchange/FetchAdd/FetchSub/AddFetch, operator T/operator=; `MemoryOrder` (Relaxed…SeqCst = __ATOMIC_*). `SpinLock`/`SpinGuard` (realtime-спинлок).
- **Kernel::Mutex** (include/mutex.hpp): pthread_mutex (Linux/Android) / CRITICAL_SECTION (Windows), Lock/Unlock/TryLock; RAII `LockGuard`.
- **Kernel::Thread** (include/thread.hpp): pthread / CreateThread; принимает callable (лямбда/функтор/функция) через type-erasure на `Allocator` (без std::function). Владение callable передаётся потоку — трассампинг освобождает после Invoke, поэтому Join/Detach безопасны без гонок. Move-only, Join/Detach/Joinable, деструктор joinит.
- **Миграция Sound** с сырых примитивов: `med/mixer.hpp` SpinLock/SpinLockGuard → алиасы Kernel, SPSC RingBuffer head/tail → `Kernel::Atomic<size_t>`; `backend/alsa` pthread → `Kernel::Thread`, running/thread_live → `Atomic<int>`; `backend/wasapi` CreateThread → `Kernel::Thread`, running → `Atomic<int>`. Сырых `__atomic`/`pthread`/`CreateThread` в Sound не осталось.
- **Тесты Kernel**: +16 кейсов — atomic (7), mutex (3, включая конкурентный счётчик под мьютексом), thread (6: Join/Detach/move, лямбды с захватом, конкурентный счётчик на Atomic, стресс создания/освобождения callable). Kernel **309/309**.
- **Документация**: `docs-html/modules/kernel/threading.html` + запись в nav.js; kernel/index.html (tool-card + счёт 309), Kernel README.

## CHORE

- Проверено после чистой пересборки: **Kernel 309/309**, **Graphics 100/100 (SSE2+AVX)**, **Sound 83/83**, **Entity 27/27**, **rgctl 73/73**; Kernel/Sound/Entity MinGW+NDK compile-чеки rc=0 (новые заголовки компилируются под Win32/Android); doxygen 0 ошибок; docs-html 178 ссылок / 0 битых. Без std в новых заголовках (std:: только в комментариях). Этапы SafeAllocator-как-режим и CI — далее.

# [0.3.0/sound-formats] — 2026-12-01 (`ff670278` и далее)

## ADD

> MP3/FLAC в Sound без ffmpeg (пункт №3 бэклога) + vendor-build.py под dr_libs

- **Sound MP3/FLAC**: `format/mp3.hpp` (`Mp3Decoder`, `LoadMp3`) и `format/flac.hpp` (`FlacDecoder`, `LoadFlac`) — стриминг `Read`/`Seek` по интерфейсу `Decoder`. `LoadAudio`/`OpenDecoder` диспетчеризуют по расширению `.mp3`/`.flac` (ветки добавлены в `vorbis.hpp`). Интерфейс `Decoder` расширяем — ffmpeg-бэкенд возможен позже без слома API.
- **Вендор dr_libs**: `vendor/include/dr_libs/{dr_mp3.h,dr_flac.h}` (public domain / MIT-0, снапшот upstream mackron/dr_libs). Реализация `DR_MP3_IMPLEMENTATION`/`DR_FLAC_IMPLEMENTATION` — только в TU библиотеки (`RinegineLib`), пользовательские TU и Entity-интегратор получают декларации (без дубля символов, как со stb_vorbis). Системный ffmpeg не требуется; без std в обёртках.
- **vendor-build.py**: `ensure_dr_libs()` (проверка наличия + загрузка из upstream при отсутствии) вызывается из `copy_header_libs()`; исправлен баг выбора компилятора в `--auto` (необъявленная `name`/`compiler_name`). cmake-путь glfw/freetype/glad и мульти-таргеты сохранены без изменений.
- **.gitignore**: whitelist `!vendor/include/dr_libs/` — снапшот коммитится в форк (как stb).
- **Тесты formats**: +7 кейсов — `flac_decode_tone` (lossless verbatim-тон 440 Гц, точное совпадение сэмплов + Гёрцель), `flac_stereo` (L440/R880), `flac_decoder_stream`, `mp3_decode_silence` (3 silent-кадра MPEG1 Layer3, 3456 кадров), `mp3_decoder_stream`, `mp3_flac_bad`, `load_audio_dispatch_mp3_flac`. Ассеты синтезируются в коде (FLAC STREAMINFO + VERBATIM-сабфреймы с CRC-8/16; MP3 silent-кадры) — без системных энкодеров. Sound **83/83**.
- **Документация**: `docs-html/modules/sound/{formats,index}.html`, `modules/index.html`, `modules-wip/Sound/README.md` — MP3/FLAC (dr_libs, без ffmpeg), счёт тестов 83.

## CHORE

- Проверено после чистой пересборки: **Kernel 293/293**, **Graphics 100/100 (SSE2+AVX)** под Xvfb, **Sound 83/83**, **Entity 27/27**, **rgctl 73/73**; Sound mingw/android rc=0 (WASAPI/AAudio + dr_libs компилируются), Entity mingw/android rc=0; doxygen 0 ошибок; docs-html 175 ссылок / 0 битых. Исходники rgctl в форк не коммитятся.

# [0.3.0/audit-gaps] — 2026-12-01 (`4156047d` и далее)

## ADD

> Закрытие пробелов аудита + TODO ядра + улучшение чтения аргументов

- **Аргументы**: `Main::Arguments` унифицирован на всех ОС (`[0]`=программа, `[1..]`=аргументы; исправлен Windows-сдвиг в `EntryPoint`). `Main::Folder` теперь каталог программы с разделителем (был полный путь к exe — ломал `Debug::init` Folder+"Logs"). Новый `Kernel::ArgReader` (include/main.hpp): `Has`/`Value` («--flag value» и «--flag=value»)/`Positional`/`Count`/`At` — удобное чтение из rg_main. `Kernel::init()` реализован (ручная инициализация аллокатора).
- **Умные указатели** (include/pointer.hpp, были мёртвой заглушкой): `UniquePtr<T>` (move-only RAII), `SharedPtr<T>` (счётчик ссылок), `MakeUnique`/`MakeShared` (Allocator + placement new), `Raw_Pointer` реализован.
- **Map<K,V>** (include/map.hpp, был пуст): хеш-таблица (цепочки), `Insert`/`Find`/`Contains`/`Remove`/`operator[]`/`Size`/`Clear`, rehash при load factor > 2; `Util::Hash<String>` (FNV-1a).
- **Entity кросс-чеки**: `tests/modules-wip/Entity/mingw_check.sh` + `android_check.sh` (MinGW/NDK rc=0).
- **Документация**: README модулей Kernel/Graphics/Sound; страница `docs-html/basics/rgctl.html` + запись в nav.js.
- **bin/rgctl**: Linux-бинарник rgctl в форке (замена rgcmd). Исходники rgctl остаются в Rinemest (не коммитятся в форк).
- Тесты Kernel: +18 кейсов (pointer 8, map 6, argreader 4); обновлён `kernel.main_folder`.

## CHORE

- Закрыты/обоснованы все значимые `@todo`/TODO ядра (include+src): doc-заглушки «TODO1 srcBRIEF» заменены описаниями, мёртвый код src/map.hpp и src/pointer.hpp удалён, stray-комментарии очищены, Windows/Linux-заметки оформлены как описания ограничений. grep TODO по Kernel include+src пуст.
- Проверено: **Kernel 293/293**, **Graphics 100/100 (SSE2+AVX)**, **Sound 76/76**, **Entity 27/27**, **rgctl 73/73**; Entity MinGW+NDK rc=0; doxygen 0 ошибок; docs-html 175 ссылок / 0 битых; bin/rgctl запускается (--version/--parse).

# [0.3.0/entity] — 2026-12-01 (`1e135492` и далее)

## ADD

> Новый модуль Entity (пункт №2 бэклога) — интегратор Graphics+Sound

- **modules-wip/Entity** (`Rinegine::Entity`, header-only + unity `Entity.cpp`) — сущности мира с компонентами поверх Graphics+Sound; порт концептов 0.2.2 (`graphics/draw/{entity,player,world}` + `graphics/material`, ветка `archive/0.2.2`) в новый стиль (CamelCase+namespaces, без std, LogPost).
  - `transform.hpp`: `Transform` (pos/rot/scale), `Bounds` (полуразмеры AABB), `Aabb::From`/`Overlaps`, `Penetration` (выталкивание по оси минимального проникновения).
  - `component.hpp`: `Component` (Update/Sync), `GraphicsComponent` (оборачивает `Graphics::Object`), `SoundComponent` (`Sound::SoundEntity`); расширяемо (ИИ/физика/логика).
  - `entity.hpp`: `Entity` — transform + характеристики (name/id/type/color/visible/enabled/solid) + компоненты (владеет); `GetGraphics`/`GetSound`/`SyncComponents`/`GetAabb`. `EntityType` Default/Player/Static (None — макрос X11).
  - `world.hpp`: `World` — владеет сущностями, `Graphics::Scene`+`Sound::AudioScene` владеют объектами подсистем; `Add` (регистрирует графику/звук в сценах), `Remove`/`Clear`, `Update`/`Draw`, `Move`/`SetPos` с AABB-разрешением коллизий, `Collides`.
  - `material.hpp`: `Material` — шейдер Graphics (`ShaderHandle`) + tint/металлик/шероховатость, `Apply` к объекту (порт `RG_Material`).
  - `player.hpp`: `Player` — тело + камера `Graphics::Scene`, `ConnectToWorld`/`Move`/`SetPos` (через World с коллизиями), `Update` (sync камеры + высота глаз).
- `Entity.cpp` unity-TU: Kernel первым с `RinegineLib` (interPoint без main), затем Graphics/Sound в header-only режиме (без дублей реализаций stb_image/stb_vorbis).
- `Rinegine/WIP/Entity` forwarding-заголовок; `linux-wentity.rgset` (сборка librg-wip-entity.a).
- Тесты `tests/modules-wip/Entity/` (harness + 27 кейсов: transform/AABB/компоненты/Entity/World/коллизии/Material/Player; headless, без GPU). Пример `examples/entity_world.cpp` + `entity_world.rgset` (мир с сущностями графика+звук, Player с коллизиями, offline-микшер).
- docs: `docs-html/modules/entity/index.html` + карточка в modules/index.html + запись в nav.js; группа `Entity` в groups.dox; README модуля.

## CHORE

- Проверено: сборка модуля+тестов rc=0; **тесты Entity 27/27**; пример `entity_world` запускается headless (коллизия разрешена, камера синхронизирована, звук позиционирован, offline-микшер); MinGW кросс-компиляция Entity.cpp rc=0; doxygen 0 ошибок; новый код модуля без std. Имя модуля выбрано пользователем (Entity — по цели интеграции подсистем, не «Игра»).

# [0.3.0/crossplatform-graphics] — 2026-12-01 (`2d662f7` и далее)

## ADD

> Кроссплатформенная графика (пункт №1 бэклога улучшений): Win32 + Android путь рендера

- **Платформа Win32** — `Graphics/include/platform/win32/window.hpp` (`Graphics::Win32::Window`, header-only): `CreateWindowExW` + message-loop (`PeekMessageW`/`DispatchMessageW`), оконная процедура раскладывает WM_SIZE/WM_CLOSE/WM_KEYDOWN/WM_KEYUP/WM_MOUSEMOVE/WM_*BUTTON/WM_MOUSEWHEEL в общую очередь `Event` (контракт `platform/api.hpp`, как `X11::Window`). Fullscreen — `WS_POPUP` на весь монитор (`GetMonitorInfoW`), borderless — `WS_POPUP`; `set_title`/`resize`/`set_fullscreen`/`show`/`hide`. Нативные хэндлы: `native_display()` = `HINSTANCE`, `native_window()` = `HWND`. Заголовок UTF-8 → UTF-16 конвертером ядра. `platform/set.hpp` подключает win32 под `_WIN32`.
- **OpenGL/WGL (Win32)** — `src/backend/opengl/context_wgl.hpp`: pixel format (`ChoosePixelFormat`/`SetPixelFormat`, double-buffer RGBA8 depth24 stencil8), контекст `wglCreateContextAttribsARB` (4.6→3.3 core) с fallback на compat `wglCreateContext` (2.0); временный контекст для загрузки `wglGetProcAddress`; vsync `wglSwapIntervalEXT`. Функции GL 2.0+ вызываются через указатели `rg_*` (макросы-ремапы `gl*`→`rg_gl*`): opengl32.dll экспортирует только GL 1.1.
- **OpenGL/EGL (Android)** — `src/backend/opengl/context_egl.hpp`: `eglGetDisplay(EGL_DEFAULT_DISPLAY)`→`eglInitialize`→`eglChooseConfig` (`EGL_OPENGL_ES3_BIT`, RGBA8 depth24 stencil8)→`eglCreateWindowSurface` (`ANativeWindow*`)→`eglBindAPI(EGL_OPENGL_ES_API)`→`eglCreateContext` (`EGL_CONTEXT_CLIENT_VERSION=3`)→`eglMakeCurrent`; vsync `eglSwapInterval`. Профиль всегда ES3 (`version=330`).
- **OpenGL ES 3.0** — `RG_OPENGL_ES` (Android): fixed-function (GL 1.1) в ES отсутствует — legacy-пути (`SyncFixedFunctionMatrices`, `DrawClientFixed`, клиентские массивы, legacy-ветки DrawMesh/DrawText) выключены гардами; `GL_LUMINANCE`/`GL_MULTISAMPLE` заменены core-форматами/EGL-конфигом; встроенные шейдеры — `#version 300 es` + `precision highp float` (`DefaultShaderSource`/`TextFragmentSource`).
- **Vulkan Win32/Android поверхности** — `vk.hpp`: `PlatformSurfaceExtension()` + `CreatePlatformSurface()` (`vkCreateWin32SurfaceKHR` / `vkCreateAndroidSurfaceKHR` / `vkCreateXlibSurfaceKHR`); `Vulkan::Init` использует платформенный хелпер, State хранит нейтральные `native_display`/`native_window`.
- Платформенный контекст GL абстрагирован: `gl.hpp` — заголовки GLX/WGL/EGL+GLES3, `GLContext` (нативные хэндлы), `GetGLProcAddress`; `context_glx.hpp`/`context_wgl.hpp`/`context_egl.hpp` — `CreateContext`/`DestroyContext`/`SwapBuffers`/`SetVSyncPlatform`; нейтральный `context.hpp` — Init/Shutdown/Present/SetVSync. Загрузчик `LoadGLFunctions` платформенный (`decltype(rg_*)`).
- Кросс-чеки Graphics расширены: `mingw_check.sh` — Win32 platform probe + полный Graphics.cpp (D3D11+WGL+Vulkan) + проверка символов (`D3D11CreateDevice`/`vkCreateWin32SurfaceKHR`/`wglCreateContext`); `android_check.sh` — platform probe + полный Graphics.cpp (EGL/GLES3+Vulkan) + символы (`eglGetDisplay`/`eglCreateContext`/`vkCreateAndroidSurfaceKHR`). NDK: shaderc через локальный symlink (без host glibc).

## REMOVE

- Guard'ы `RG_OPENGL_UNAVAILABLE`/`RG_VULKAN_UNAVAILABLE` удалены — OpenGL/Vulkan компилируются на Linux/Win32/Android; заглушки `src/backend/opengl/stub.hpp` и `src/backend/vulkan/stub.hpp` удалены (более не используются).

## CHORE

- Проверено (compile-only Win/Android, рантайм Linux): Graphics mingw_check rc=0 + android_check rc=0 (символы реальных бэкендов присутствуют, Win32-символы отсутствуют в Android-объекте); **Graphics 100/100 (SSE2+AVX)** под Xvfb, **Kernel 275/275**, **Sound 76/76** после чистой пересборки; Linux GLX/Xlib без регрессий. doxygen 0 ошибок, docs-html 0 битых ссылок; `basics/crossplatform.html` обновлён (Win32/Android — не заглушки, платформенный слой окна, кроссплатформенный рендер).
- Ограничения (compile-only): WGL MSAA — best-effort (базовый `ChoosePixelFormat`); рантайм Windows/Android требует Windows / устройства и проверяется пользователем отдельно.

# [0.3.0/wip-removal] — 2026-12-01 (`fc536b6` и далее)

## REMOVE

> WIP-песочница удалена (решение пользователя, 2026-12-01)

- **`modules-wip/WIP` и `tests/modules-wip/WIP` удалены целиком** по явному решению пользователя («удали их, они не нужны… сохрани медленный но безопасный аллокатор в ядре»). Экспериментальные V1/V2 аллокаторы/массивы и дубль stream-слоя не входят в публичный API. Полезная часть — безопасный head+tail-аллокатор — уже сохранена в ядре как `Kernel::SafeAllocator` (`include/safe_allocator.hpp`, сюит `safe_allocator`, 8 кейсов) и остаётся.
- Удалена doxygen-группа `WIP` из `groups.dox`; обновлены `docs-html/modules/index.html` и `docs-html/basics/crossplatform.html` (песочница удалена, SafeAllocator в ядре; строка WIP убрана из таблицы кросс-чеков).

## CHORE

- Проверено после удаления: Kernel 275/275 (safe_allocator 8/8 на месте), Graphics 100/100 (SSE2+AVX), Sound 76/76; doxygen 0 ошибок, docs-html 0 битых ссылок. Кросс-чеки Kernel/Graphics/Sound (MinGW+NDK) rc=0.

# [0.3.0/crossplatform] — 2026-11-30 (`429fa2c` и далее)

## ADD

> Кроссплатформенный аудит + SafeAllocator + примеры Sound

- `Kernel/include/safe_allocator.hpp` — **`Kernel::SafeAllocator`**: «медленный, но безопасный» аллокатор с канарейками головы (`MEM_HEAD`) и хвоста (`SafeMemTail`, два magic-слова). `check()/head_ok()/tail_ok()` обнаруживают выход за границы блока с обеих сторон; `deallocate()` логирует порчу. Переиспользует helpers быстрого `Allocator` (`SYS_GET_RAW_MEM`/`low_level`), каждый блок — отдельная системная страница (без пула). Кроссплатформенно: Linux/Android (mmap), Windows (VirtualAlloc). Та же head+tail-механика реализована в WIP V1.
- Сюит тестов `safe_allocator` (8 кейсов): аллокация/реаллокация/освобождение, целостность головы/хвоста, **обнаружение порчи хвоста (overrun) и головы**, изоляция блоков, zero-alloc. Kernel: 267 → **275** кейсов.
- `tests/modules-wip/Kernel/kernel_cross_check.sh` — полный `Kernel.cpp` под MinGW (Win32) и NDK (Android, aarch64-linux-android26). Ранее кросс-чекался только mod-probe, а `win-kernel.rgset` смотрел на старый `modules/src/Kernel.cpp`.
- `tests/modules-wip/Graphics/android_check.sh` расширен: помимо platform-probe — **полный `Graphics.cpp`** под NDK (бэкенды OpenGL/Vulkan на Android — заглушки).
- **WIP-песочница доведена до компиляции и тестов** (`modules-wip/WIP`): битые экспериментальные V1/V2 переписаны чисто в раздельных пространствах `Rinegine::WIP::V1` / `::V2`. **V1** — безопасный аллокатор с head+tail-канарейками (`MEM_HEAD`+`Tail`, `check/head_ok/tail_ok`) + массив; **V2** — быстрый bump-аллокатор из одного пула (`init/allocate/reset`, deallocate no-op) + массив; stream-слой (`File`/`Console`) сохранён. Unity-TU `WIP.cpp` (stream+V1+V2). `tests/modules-wip/WIP` — **12 кейсов** (v1_alloc/v1_array/v2_alloc/v2_array/stream), `build.sh`/`run_tests.sh`/`wip_cross_check.sh` (полный WIP.cpp под MinGW+NDK).
- Примеры Sound (каждый с `.rgset`, headless `--check`/`--device=null`): `music_player` (стриминг Music + кроссфейд SetTrack), `spatial_audio` (панорама/затухание/Доплер/окклюзия/HRTF — детерминированные замеры), `pro_sound` (ручная подача в кольцо, расписание SetStartDelay, underrun, аддитивный синтез). Общий хелпер `examples/sound_common.hpp`.
- Docs-html: страница отчёта `basics/crossplatform.html` (guard'ы RG_SYS_*, таблица кросс-чеков и доступности бэкендов, исправленные проблемы, статус заглушек), пункт в навигации, 3 примера в каталоге.

## FIX

> Кроссплатформенные guard'ы ядра (найдены полным MinGW/NDK-чеком)

- `SetColorTCMD(WORD)` определён дважды: `src/debug.hpp` (guard `RG_SYS_WINDOWS`) и `include/kernel.hpp` (guard `__WIN32`, который MinGW тоже определяет) → дубль в kernel.hpp убран, оставлено одно определение + inline-объявление.
- `utf8_decode/utf8_encode` определены с `std::string` вместо объявленного `Kernel::String` → сигнатуры приведены к объявлениям (`include/defined.hpp`).
- `Open(std::wstring)` — перегрузка без объявления → добавлено объявление под `RG_SYS_WINDOWS`.
- OpenGL/Vulkan guard'ы (`RG_OPENGL_UNAVAILABLE`/`RG_VULKAN_UNAVAILABLE`) расширены на `__ANDROID__` → полный Graphics.cpp компилируется под NDK.

## REMOVE

- Битые экспериментальные внутренности V1/V2 (невалидный `Allocator::page_size()`, глобальный `GetDefault`, guard'ы без `__ANDROID__`) заменены чистой реализацией; дубль stream-слоя в WIP оставлен как самостоятельный вариант `Rinegine::WIP` (отдельный от `Kernel`).

## CHORE

- Проверено: Kernel 275/275, Graphics 100/100 (SSE2+AVX), Sound 76/76, **WIP 12/12** после чистой пересборки; kernel_cross_check (MinGW+NDK) rc=0, Graphics mingw/android rc=0, Sound mingw/android rc=0, **wip_cross_check (MinGW+NDK) rc=0**; 3 новых примера rgcmd rc=0 + headless-запуск; doxygen 0 ошибок, docs-html 0 битых ссылок.
- Заглушки Tokenize/Net/Neural/WebCore/Audio — пустые TODO-namespace, статус зафиксирован в отчёте (компилируются тривиально, API/тестов нет).

# [0.3.0/sound] — 2026-11-30 (`6bfa42d` и далее)

## ADD

> Sound — новый модуль `modules-wip/Sound`: системный звук без OpenAL

- Бэкенды устройств (`include/backend/` + `src/backend/`): универсальный контракт (Init/Shutdown/IsInit/GetInfo/Start/Stop/Available, pull-callback interleaved float32 стерео) в пространствах `Rinegine::Sound::Alsa / ::Wasapi / ::AAudio`. **ALSA** (Linux): snd_pcm RW_INTERLEAVED/FLOAT, pthread-поток вывода, восстановление xrun (EPIPE/ESTRPIPE); headless через `null`-плагин; без alsa-lib — заглушка (`__has_include`). **WASAPI** (Windows): shared-mode event-driven, IAudioClient/IAudioRenderClient, float32 (compile-тест MinGW). **AAudio** (Android API 26+): LOW_LATENCY data-callback (compile-тест NDK).
- `med/backend_dispatch.hpp` — `Api {Alsa, Wasapi, AAudio}`, таблица `BackendApi`, `GetBackendApi`, `DefaultApi()` по платформе, заглушки недоступных бэкендов. `med/device.hpp` — `SoundDevice`/`GetSoundDevice()` с **runtime-переключением бэкенда** (устройство переоткрывается, голоса микшера не теряются).
- `med/mixer.hpp` — `Mixer`: пул 64 голоса, три источника (AudioClip / Decoder-стриминг с carry-буфером / SPSC RingBuffer), **realtime-ресемплинг Catmull-Rom** (любая частота → частота устройства, pitch и Доплер тем же механизмом), mono→stereo, цепочки эффектов на голос и мастер, master_gain + ограничение [-1,1], start_delay (sample-accurate расписание), счётчик underrun. Потокобезопасность — SpinLock на `__atomic` (без std).
- DSP (`include/dsp/`): математика (модели затухания Off/Inverse/Linear/Exponential, equal-power панорама L²+R²=1, Доплер (c+v_l·dir)/(c+v_s·dir) с ограничением, направления азимут/элевация); биквад RBJ LP/HP, однополюсный фильтр, линия задержки с дробным чтением; **реверб Шрёдера** (4 comb + 2 all-pass на канал, демпфирование, стерео-разброс); **параметрический HRTF** (модель жёсткой сферы: Woodworth ITD дробной задержкой + однополюсный head-shadow + элевационный наклон — бинаурал без внешних датасетов); база `Effect`/`EffectChain`.
- Форматы (`include/format/`): `AudioClip`/`Decoder`, конвертеры s16/u8/s24/s32/float и mono/stereo (без аллокаций); **WAV** — свой парсер RIFF (PCM 8/16/24/32, float32/64, extensible) + стриминговый WavDecoder; **OGG/Vorbis** — вендоренный stb_vorbis (public domain, реализация в TU библиотеки, STB_VORBIS_HEADER_ONLY у пользователя); `LoadAudio`/`OpenDecoder` по расширению; бинарная загрузка через Kernel::File (нулевые байты целы, без текст-режима).
- Высокий уровень (`include/high/`): **иерархия сущностей** `SoundEntity` (позиция/скорость/громкость/питч/луп/spatial, затухание, occlusion, hrtf, встроенная цепочка окклюзия→HRTF→панорама + пользовательские AddEffect) → `GameSound` (игровой SFX, one-shot), `Music` (стриминг, fade-in/out, кроссфейд SetTrack), `Ambient` (зона inner_radius→max_distance, вариация высоты на лупе), `ProSound` (ручная подача буферов, SetStartDelay, Underruns — почва для MIDI). `Listener` (аналог Camera), `AudioScene` (владеет сущностями, мастер-цепочка, InitDevice/offline Init, Update/Mix). Конкретные эффекты: Gain/Panner/LowPass/Reverb/Hrtf.
- Вход `<Rinegine/WIP/Sound>` (+ IDE-алиас Sound.hpp), unity-TU `Sound.cpp`, `linux-wsound.rgset` (librg-wip-sound.a), группы doxygen Sound/SoundDsp/SoundFormat/SoundBackend.

> Examples

- `examples/sound_demo.cpp` + `sound_demo.rgset`: орбитальный GameSound (HRTF), зональный Ambient, стриминговая Music (процедурный WAV, fade-in), ProSound (ручная подача 880 Гц) + мастер-реверб. `--check` — детерминированный offline-рендер с проверкой энергии каналов (avg RMS L=0.210 R=0.196, OK); `--device=null` — рантайм под ALSA null (100 периодов, rc=0). Проверено: rgcmd rc=0 для linux-wsound и sound_demo.

> Tests

- `tests/modules-wip/Sound/`: **76 кейсов, 9 сюитов** (dsp_math, dsp_filter, dsp_reverb, dsp_hrtf, formats, mixer, effects, entities, backend) — 76/76 clang и GCC. DSP/микшер/сущности — детерминированный offline-рендер; ALSA-интеграция — настоящее null-устройство (callback, lifecycle, runtime-switch). Ассет `assets/test_tone.ogg` (440/880 Гц, 0.5 с, 44100, стерео; сгенерирован libsndfile). `mingw_check.sh` (WASAPI-символы OK), `android_check.sh` (AAudio-символы, android26 OK). Include-chain проба Kernel расширена до Kernel+Graphics+Sound.

## FIX

- Знак Доплера: f'/f = (c+v_l·dir)/(c+v_s·dir) (сближение источника повышает частоту); тест-векторы подтверждают.
- stb_vorbis_get_samples_float_interleaved возвращает сэмплы **на канал** — обёртка OggDecoder больше не делит дважды (декодирование OGG было вдвое короче).
- Двойная панорама устранена: азимут применяется только эффектом PannerEffect, gain голоса несёт лишь затухание×громкость.
- HRTF head-shadow: per-ear cutoff (симметрия при az=0, контралатеральное ухо глушится правильным знаком side).
- X11-макрос `None`: `AttenuationModel::None` → `Off`, `Music::FadeState::None` → `Idle` (совместное включение с Graphics больше не ломается).

## CHORE

- Docs-html: новый раздел `modules/sound/` (index, backends, mixer, dsp, effects, entities, formats), навигация и обзор модулей обновлены, `modules/audio/index.html` — указатель на Sound, каталог примеров дополнен sound_demo. Doxygen: @file во всех заголовках, 0 ошибок.
- Вне цели (следующие этапы): ffmpeg-вендор + скрипт сборки вендоров, MIDI/SoundFont-синтез, внешние HRTF-датасеты.

# [0.3.0/gui-cleanup] — 2026-11-30 (`523f711` и далее)

## ADD

> Graphics — GUI-крепление к краям экрана (перенос LINK_GUI_TYPE из 0.2.1)

- `include/high/gui.hpp` — `enum class GuiLink` (NoLink + 9 якорей Left/Right/Center × Top/Bottom/Center; `NoLink` вместо `None` — макрос X11) и `GuiMatrix(link, width, height, scale)`: ортографическая матрица с началом координат в выбранном углу/краю/центре, единицы 2*scale на высоту экрана, aspect-коррекция X, Y вниз — семантика `rgLoadGuiMatrix` из 0.2.1. Глубина [0, 200*scale]: z=0 на ближней плоскости → GUI поверх 3D (depth LEQUAL во всех бэкендах).
- `Object::gui_link` — якорь объекта; `Scene::gui_scale`; `Scene::Draw()` — два прохода: обычные объекты с камерой, затем GUI со своей матрицей в View-слоте (Projection единичная, как оригинал грузил в rg_viewMat).
- `Renderer::SetSurfaceSize(w, h)` — resize поверхности: обновляет Params и viewport (GUI-матрицы следуют за размером).

> Examples

- `examples/gui_demo.cpp` + `gui_demo.rgset` — 3D-чайник + GUI-спрайты в четырёх углах + текст-лейбл CenterTop; `--api=opengl|vulkan`, `--check` — readback угла и центра по кадрам (Vulkan ReadPixels завершает кадр). Проверено под Xvfb в обоих API: corner=255,60,60 (LeftTop), center=191,187,171 (чайник).

> Tests

- Сюит `gui` (6): математика якорей GuiMatrix (включая aspect/scale/height=0), SetSurfaceSize, спрайт CenterCenter в GL↔VK, угловые якоря readback с учётом origin (GL снизу-слева / VK сверху-слева), текст CenterTop, GUI-проход поверх 3D. Всего Graphics: 100 кейсов, 16 сюитов (100/100 SSE2 и AVX).

## CHORE

> Чистка rg-имён (по запросу пользователя; rg_cout/rg_cin/rg_main и RG_ макросы сохранены)

- Удалены устаревшие алиасы `rg_string`/`rg_to_string`/`rg_to_string_`/`rg_char`/`rg_ostrem` (определения в general.hpp/setup.hpp/src/define.hpp, обе ветки RG_UTF); использования переведены на `Kernel::String`/`to_string`/`char`; Win32 `GetLastErrorString` — конвертация через `Converter::wide_char_to_multi_byte` вместо несуществовавшего rg_to_string (std::wstring убран).
- `rg_min`/`rg_max` → `Kernel::Min/Max` (constexpr-шаблоны в general.hpp, namespace вместо глобальных); макросы-дубли из src/define.hpp удалены; использования в allocator/kernel/тестах обновлены.
- `rg_count`/`rg_count_clear`/`rg_count_deb`/`rg_count_deb_clear` → макросы `RG_COUNT*`; глобальные счётчики `rg_count_temp*` → статики класса `Kernel::DebugCount` (Temp/TempDeb).
- OpenGL-загрузчик: указатели `rg_gl*` → `gl*` (внутри `OpenGL::detail`, без rg-префикса); GLSL-атрибуты `rg_Vertex/rg_Color/rg_TextureCoord` → `inVertex/inColor/inTexCoord` (OpenGL и Vulkan).
- Удалены мёртвые файлы `Kernel/src/defined-old.hpp` и `WIP/src/allocator/allocator_old.h` (нигде не подключались, содержали устаревшие имена).
- Проверено: grep `rg_` в modules-wip → только rg_cout/rg_cin/rg_main/rg_mod_* (C-ABI модов); Kernel 267/267, Graphics 100/100 (SSE2+AVX), MinGW compile-тест OK, все 7 примеров rgcmd rc=0.
- Docs: GUI-секция в objects.html, gui_demo в каталоге примеров, util.html (Min/Max), opengl.html (атрибуты), числа тестов обновлены (100/16), README Graphics дополнен сюитом gui.

# [0.3.0/graphics-objects] — 2026-11-30 (`5f09280`, `0fd48e9` и далее)

## ADD

> Graphics — средний уровень (`include/med/`)

- `med/backend_dispatch.hpp` — `Api {OpenGL, Vulkan, DirectX}`, `BackendApi` (таблица указателей на функции универсального контракта, 44 ячейки), `GetBackendApi(Api)`; DirectX-ячейки вне контракта этапа 1 (буферы/текстуры/шрифты) — безопасные заглушки. `DispatchIf` — if-диспетчеризация горячих функций.
- `med/renderer.hpp` — `Renderer` + глобальный `GetRenderer()`: Init/Shutdown, кадры BeginFrame/EndFrame, **runtime-переключение бэкенда `SwitchBackend(Api)` только на границе кадра** (внутри открытого кадра — отказ + лог), проброс контракта. Диспетчеризация гибридная: горячие пути (матрицы/отрисовка/кадр) — if (`DispatchIf`), холодные (ресурсы) — таблица. Выбор обоснован микробенчмарком `dispatch.benchmark`: if и таблица статистически неразличимы (15.9–19.9 нс/вызов вместе с работой GL, минимум из 3, 800k вызовов); if никогда не медленнее — прямые вызовы взяты для горячих путей. Числа всех прогонов — в docs-html objects.html.

> Graphics — высокий уровень (`include/high/`), референс 0.2.1 RG_Object

- Иерархия в `Rinegine::Graphics` (CamelCase, без RG_ типов): базовый `Object` (position/rotation/scale в градусах, color, visible, name; `ApplyTransform`, виртуальные `Draw`/`OnBackendChanged`) → `Sprite` (2D-quad, кадры анимации CPU-копиями, fps/Update, `UpdateFramePixels` для динамических текстур), `Object3D` (меш + текстура), `MeshObject` («мэш»; имя Mesh занято структурой данных backend/api.hpp), `Text` (FreeType, ленивый шрифт), `Background` (цвет очистки + полноэкранная текстура с save/restore матриц камеры).
- `Camera` (Perspective/Ortho, View = rotate(-rotation)·translate(-position)) и `Scene` (владеет объектами, Add/Remove/Clear/Draw, `SwitchBackend` = смена API + `OnBackendChanged` всем — авто-пересоздание текстур/шрифтов из CPU-копий).
- GPU-ресурсы объектов хранятся CPU-копиями и лениво загружаются в текущий бэкенд; после смены API хэндлы обнуляются и пересоздаются при следующей отрисовке.

> Examples

- `graphics_teapot` переписан через `MeshObject + Scene + Camera + Renderer` (геометрия вынесена в `examples/teapot_geometry.hpp`, общая с scene_demo); `--check` readback центра (192,188,171).
- `graphics_effects` переписан через объекты: plasma — `Sprite` с `UpdateFramePixels` каждый кадр; stars — `Object3D` с перестраиваемой геометрией (220 частиц).
- Новый `examples/scene_demo.cpp` + `scene_demo.rgset`: сцена (фон + чайник + спрайт-шахматка + текст-лейбл текущего API), **runtime-переключение OpenGL↔Vulkan каждые 30 кадров**; проверено под Xvfb: 75 кадров, 2 переключения, `--check` readback после каждого (Vulkan 166,162,148; OpenGL 137,134,122 — чайник в обоих API).

> Tests

- Сюит `dispatch` (5): таблица/заглушки, lifecycle кадра, отказ mid-frame, переключение GL↔VK с readback, микробенчмарк if vs указатели (числа в выводе).
- Сюит `objects` (8): transform, анимация спрайта, MeshObject, рендер сцены, текст, авто-пересоздание ресурсов при переключении, **регрессия мульти-draw кадра Vulkan**, Remove/Clear. Всего Graphics: 94 кейса, 15 сюитов (94/94 clang SSE2 и AVX).

## FIX

> Graphics — Vulkan: три бага мульти-draw кадра (найдены объектным слоем)

- **Общий UBO кадра**: последняя `UploadMatrices` (например, орто-проекция UI) затирала матрицы всех предыдущих draw'ов кадра при исполнении на GPU → объекты рендерились с чужой проекцией. Фикс: кольцо из 256 UBO-слотов + `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC`, свой слот на каждый draw, переbind с динамическим смещением.
- **Общий vertex/index staging**: последний draw затирал вершины/индексы предыдущих. Фикс: bump-аллокация внутри кадра (каждый draw — свой диапазон; старт 1 МБ вершины / 256 КБ индексы), рост буфера по high-water mark только на границе кадра (после фенса).
- **Утечка состояния DrawText**: `ubo_setTexture=1` и atlas-set оставались после текста → следующий кадр сэмплил атлас шрифта (чёрный рендер). Фикс: save/restore bound_set/ubo_setTexture/ubo_colorSet вокруг отрисовки текста.

## CHORE

- **Удалён legacy GLFW-слой** `include/low`, `src/low`, `src/med`, `src/high` и макрос `RG_GRAPHICS_LEGACY_GLFW` (дублировал backend/platform; одобнено пользователем). Вендор glfw остаётся в vendor/. Цепочки include/set.hpp и src/set.hpp очищены; med/high теперь подключаются безусловно.
- Docs: новая страница `docs-html/modules/graphics/objects.html` (иерархия, Renderer, переключение, бенчмарк с числами); обновлены graphics/index (слои, удаление legacy, 94 теста), vulkan.html (UBO-кольцо, staging, DrawText), каталог примеров (+scene_demo), nav.js, README тестов.
- Проверено: Graphics 94/94 (SSE2+AVX), Kernel 267/267, все 6 примеров rgcmd rc=0, runtime примеров под Xvfb rc=0, doxygen 0 errors, docs-html 0 битых ссылок.

# [0.3.0/overnight] — 2026-11-30 (`4624bf6`, `47ec3af` и далее)

## ADD

> Kernel — улучшения удобства (ночной этап, «от себя»)

- `String`/`Base_String`: `from_char(ch)` (безопасная фабрика одного символа — `Base_String(char)` попадает в reserve-конструктор от `size_t`), `is_space`, `trim/trim_left/trim_right` (ASCII-пробелы), `split(delim)` (пустые части сохраняются, пустой разделитель → по символам), `replace(from, to)` (все непересекающиеся вхождения), `to_lower/to_upper` (ASCII, UTF-8-байты не трогаются). Без std — на `CharTraits<type>::length`.
- `Array<T>::sort(comp = Algo::Less)` — in-place поверх `Algo::sort`.
- `Meta::write_config(Config)` (`include/meta/writer.hpp`) — сериализация конфигов обратно в текст: квотирование строк, которые голыми изменили бы вид (bool-слова/числа) или сломали лексинг; числа сохраняют написание; round-trip `parse(write_config(cfg))` проверен тестами.
- Graphics X11: `Window::cursor_position()` — глобальная позиция курсора (`XQueryPointer` по корневому окну), `Kernel::vec2<int32_t>`; {0,0} до создания окна.

> Examples — новые программы с .rgset-конфигами сборки

- `examples/graphics_teapot.cpp` + `graphics_teapot.rgset` — вращающийся чайник: процедурная геометрия (корпус/крышка — тела вращения по Chaikin-сглаженным профилям, носик/ручка — трубки вдоль кривых; аналитические нормали, Lambert-затенение), перспектива, `DrawMesh` (2380 вершин / 4392 треугольника); `--frames=N`, `--check` (readback центрального пикселя: 192,188,171 — керамика, не фон). Проверено под Xvfb (GL 4.6 llvmpipe).
- `examples/graphics_effects.cpp` + `graphics_effects.rgset` — эффекты: plasma (CPU-генерируемая RGBA-текстура 128×128, `TextureData` каждый кадр, полноэкранный quad) и stars (`--effect=stars`, 220 частиц с перспективной проекцией). Проверено под Xvfb (15/10 кадров).
- `examples/cursor_position.cpp` + `cursor_position.rgset` — системный: глобальная позиция курсора + события мыши окна; проверено под Xvfb (курсор 640,360 — центр экрана).
- `examples/mod_loader.cpp` + `mod_loader.rgset` — загрузка модов через `examples/mods/mods.ini` (`ModManager`), вызов экспорта `rg_mod_add(2,3)=5`; `examples/mods/build.sh` собирает `libhello_mod.so`. Проверено: 1 мод загружен через конфиг, rc=0.
- `examples/config_demo.cpp` + `config_demo.rgset` — Meta-конфиги (parse/parse_file, типизированные getter'ы, write_config round-trip OK) + String split/trim/replace/to_lower. rc=0.
- Все пять примеров собраны через rgcmd (rc=0); корневая `librg-wip-graphics.a` пересобрана (не native) с новым методом курсора. Бинарники примеров и `libhello_mod.so` — в .gitignore.

> Tests

- `test_regressions.hpp` — сюит `regressions` (10 кейсов): по кейсу на историческую неудачу из FIX-секций (Array end/back байтовые смещения, LIST emplace cast, itows reverse, utf8d DFA 144 байта, to_string integral extremes, FNV-1a negative char, String find boundaries после Algo-rewrite, Array insert/erase moves, ловушка String(char)-конструктора, LogPost CRITICAL non-terminating).
- `test_improvements.hpp` — сюиты `string_utils` (7), `array_sort` (2), `meta_writer` (3). Всего Kernel: 267 кейсов, 33 сюита.
- `include_chain_check.sh` — compile-регрессия двойного подключения `<Rinegine/Kernel>` + `<Rinegine/WIP/Graphics>` (историческое переопределение rg_min/rg_max) — OK.
- Graphics: кейс `x11.cursor_position` (XWarpPointer + XQueryPointer под Xvfb) — 81 кейс, 81/81 PASSED (SSE2 и AVX).

## FIX

> Docs — сверка обеих документаций с кодом

- docs-html: устаревшие числа тестов исправлены (Kernel 203/245 → 267, 33 сюита; Graphics 80 → 81; setup.html 203 → 267).
- docs-html: все примеры вызова rgcmd с голым именем rgset (`echo linux-wkernel.rgset | …`) заменены на `echo "$PWD/…"` — rgcmd 0.2.2 падает (`basic_string::erase` npos) на путях без директории (index, setup, graphics, tokenize).
- Новые страницы/секции: `basics/examples.html` (каталог всех примеров + навигация), String-утилиты в string.html, `Array::sort` в array.html, `write_config` в meta.html, `cursor_position` в platforms.html; счётчик meta-тестов дополнен `meta_writer`.
- README тестов Kernel/Graphics обновлены (267/33, 81, новые сюиты, include_chain_check).
- Doxygen: новые файлы документированы (@file), генерация без ошибок.

## CHORE

- Ночной автономный этап (пользователь недоступен): пакеты не запрашивались, использованы установленные зависимости и вендоры. Проверено: Kernel 267/267 (clang и GCC), Graphics 81/81 (SSE2+AVX), include_chain_check OK, mod_cross_check (MinGW/NDK) OK, все 5 примеров rgcmd rc=0 + runtime-проверки, doxygen 0 errors, docs-html 0 битых ссылок.

# [0.3.0/kernel-algo-mods] — 2026-11-30 (`7327c2c`, `ccffa79` и далее)

## ADD

> Kernel — библиотека алгоритмов (`include/algo/`)

- Частоиспользуемые алгоритмы вынесены из ручных циклов в отдельные файлы, пространство `Rinegine::Kernel::Algo`, без std, все функции constexpr:
  - `algo/copy.hpp` — swap, move (значение и диапазон), copy/copy_backward (memmove-путь для trivially-copyable в runtime), move_backward, fill/fill_n, reverse, equal, destroy (no-op для trivial).
  - `algo/search.hpp` — find, find_if, count, count_if, search (поддиапазон), Less, lower_bound, binary_search.
  - `algo/sort.hpp` — sort (quicksort median-of-three + insertion cutoff 16), insertion_sort, is_sorted.
  - `algo/hash.hpp` — FNV-1a 64 (fnv1a_bytes/fnv1a_range/fnv1a), самодостаточен; единый источник вместо двух дублей в `Util::Hash`.
- Дедупликация: `Util::Hash<string_view/u32string_view>` → `Algo::fnv1a_range` (поведение байт-в-байт сохранено); `Array::insert/erase/operator==` → `Algo::move_backward/move/equal`; `String::find` (строка и символ) → `Algo::search/find`; разворот в `to_string` целых → `Algo::reverse`.

> Kernel — конфиги (`include/meta/`)

- `meta/lexer.hpp` — `Meta::Lexer`/`Token`/`TokenType`: комментарии `#`/`;`, пунктуация `[ ] = ,`, значимые переводы строки, quoted-строки с escape (`\" \\ \n \t \r`), числа (знак/дробь/экспонента), идентификаторы-пути (`_ . / \ - + : @`), позиции line/column, ошибки как `Invalid`-токены.
- `meta/parser.hpp` — `Meta::Meta_Parser` + `Config/Section/Entry/Value` (String/Number/Bool/List): корневая секция, `[секции]`, `key = value`, списки `[a, "b c", 3]`, bool-слова true/false/yes/no/on/off (любой регистр), ручной разбор чисел (без strtod), `parse_file` через FileLoad/RG_IsFile; ошибки «line N: причина», дубликаты секций/ключей запрещены. Исторический Meta_Parser 0.2.x в очищенной истории wip отсутствует — свежая реализация той же роли (задокументировано).

> Kernel — система модов (`include/mod.hpp`)

- `Mod`/`ModManager`: загрузка динамических библиотек через конфиг Meta_Parser — развитие addon-системы 0.2.x (DLL через конфиг). Linux и Android — `dlopen/dlsym/dlclose` (RTLD_NOW|RTLD_LOCAL), Windows — `LoadLibraryA/GetProcAddress/FreeLibrary` (compile-тест MinGW). Точки входа мода (extern "C", опциональны): `rg_mod_init` (ненулевой возврат отменяет загрузку), `rg_mod_name`, `rg_mod_shutdown` (при выгрузке, обратный порядок).
- Конфиг: секции `[mod.<id>]` с `path` и `enabled` (по умолчанию true); ошибки логируются через LogPost (`RG_LOGPOST_*_SILENT`, пост `RG_HIDDEN_LOGPOST`) и пропускаются. `ModManager::load_config/load/unload_all/count/at`, прямая загрузка `Mod::load/symbol/unload`.

> Examples

- `examples/mods/hello_mod.cpp` — пример мода: точки входа + `rg_mod_add` + счётчики init/shutdown для тестов; собирается в `libhello_mod.so` шагом 4 `build.sh`.

> Tests

- `test_algo.hpp` — сюиты `algo_copy` (7), `algo_search` (6), `algo_sort` (6), `algo_hash` (4): constexpr static_assert, FNV-1a test vectors, совместимость Util::Hash.
- `test_meta.hpp` — `meta_lexer` (5), `meta_parser` (7): токены/escape/позиции/ошибки, виды значений, bool-слова, формы чисел, файловый roundtrip.
- `test_mods.hpp` — `mods` (6): прямая загрузка .so, символы, init/shutdown-хуки (второй хэндл держит библиотеку mapped), конфиг enabled/disabled/битые записи, ошибки. Всего 245 кейсов, 29 сюитов.
- `mod_cross_check.sh` — compile-проверки Win32 DLL-пути (MinGW, символ LoadLibraryA) и Android .so-пути (NDK aarch64-linux-android21, символ dlopen).

> Docs

- `docs-html/modules/kernel/`: новые страницы algo, meta, mods (стиль сниппета мейнтейнера); навигация nav.js дополнена; карточки Kernel обновлены (23 инструмента, 245 тестов). README тестов дополнен картой новых сюитов.

## CHORE

- Проверено: Kernel 245/245 (clang build.sh и GCC-fallback), rgcmd-сборка `linux-wkernel.rgset`/`kernel_tests.rgset`/`kernel_tools.rgset` (в rgset мейнтейнера `-march=native` — runtime таких бинарников только на CPU мейнтейнера, на этой машине SIGILL; локальный runtime — через build.sh), Graphics 80/80 (clang SSE2 + AVX) с новым ядром, MinGW compile-тест DLL-пути (LoadLibraryA) и NDK compile-тест Android-пути (dlopen), doxygen без ошибок, docs-html 0 битых ссылок.
- Особенность rgcmd 0.2.2: путь к rgset должен содержать директорию (абсолютный или `tests/...`); голое имя файла в корне роняет rgcmd (`basic_string::erase` npos) — обход: абсолютный путь.

# [0.3.0/graphics] — 2026-11-29 (`f88a9ea` и далее)

## ADD

> Graphics — математический слой (`include/math/`)

- `mat4` — статическая матрица 4×4 (float, column-major, 64 байта, alignas(16)): умножение mat4×mat4 и mat4×vec4 на SSE2 (baseline x86-64), задаток под AVX (макрос `RG_MATH_AVX` + `-mavx`, 256-битный путь), скалярный constexpr-путь (`__builtin_is_constant_evaluated`); транспонирование, определитель, обратная через союзную матрицу.
- `vec_ops.hpp` — свободные функции в стиле GLSL над `Kernel::vec2/3/4`: dot, cross, length/length_squared, distance, normalize (нулевой вектор безопасен), mix, reflect, покомпонентные min/max/clamp, radians/degrees. Без std: `__builtin_sqrtf/sqrt`.
- `transform.hpp` — translation/translate, scaling/scale, rotation/rotate (Родриг), perspective/ortho/frustum в двух конвенциях глубины: GL [-1,1] и ZO [0,1] (Vulkan/DirectX), lookAt. Углы в математике — радианы.

> Graphics — бэкенды (`include/backend/`, `src/backend/`)

- `backend/api.hpp` — универсальный контракт: одинаковые имена функций в пространствах `Rinegine::Graphics::OpenGL` / `Vulkan` / `DirectX`; общие типы (Vertex/Mesh/TextureDesc/ShaderSource/DrawMode/MatrixMode/ClearBits/BackendInfo/BackendInitParams), хэндлы uint32_t.
- Бэкенд **OpenGL** (первый этап цепи OpenGL → Vulkan → DirectX): профили 2.0 (compat, fixed-function), 3.3 core, 4.6 core; GLX-контекст с авто-выбором версии (4.6 → 3.3 → 2.0); собственный загрузчик GL 2.0+ через `glXGetProcAddressARB` (без glad); шейдеры (компиляция/линковка, перекомпиляция на лету, uniform'ы; встроенные исходники по мотивам старых shgl120/330/460 с исправленной математикой `projMat*viewMat*modelMat*vec4(pos,1)`); GPU-буферы; матричные слоты model/view/projection (LoadIdentity/LoadMatrixf/Translatef/Rotatef/Scalef/Ortho/Frustum/Perspective — имена из старого API, углы в градусах); отрисовка DrawPolygons/DrawMesh/DrawArrays/DrawElements (2.0 — glBegin/glEnd и клиентские массивы VertexPointer/ColorPointer/TexCoordPointer/EnableClientState; 3.3+ — scratch VAO/VBO); Clear/SetViewport/Present/SetVSync.
- Текстуры: CreateTexture/TextureData/BindTexture/DestroyTexture (RGBA8/RGB8/R8; в 2.0 R8 → GL_LUMINANCE; linear/nearest, repeat/clamp; BindTexture включает сэмплирование во встроенном шейдере — поведение старого API; TextureData сохраняет текущую привязку).
- Текст: LoadFont/DestroyFont/DrawText на FreeType (системный freetype2) — растр глифов в атлас R8 512×512 (shelf packing, кэш по кодпоинту, сброс при переполнении), UTF-8 через конвертер ядра + суррогатные пары; 2.0 — fixed-function с модуляцией, 3.3+ — отдельный текстовый шейдер (alpha из .r атласа).
- Бэкенд **DirectX** (третий этап цепи, этап 1 — Direct3D 11, только Win32): D3D11CreateDevice (hardware + WARP fallback), DXGI swapchain, RTV/DSV, HLSL через D3DCompile (vs_4_0/ps_4_0, cbuffer column-major — прямой memcpy mat4), те же универсальные имена; матричные слоты с ClipFix-конверсией; DrawPolygons/DrawMesh (веер разворачивается на CPU — D3D11 его не поддерживает), Clear/SetViewport/Present/SetVSync/ReadPixels (staging-текстура, BGRA→RGBA). На Linux — заглушка (Init false); реальная реализация **compile-тестируется MinGW** (`tests/modules-wip/Graphics/mingw_check.sh`, проверка D3D11-символов в объекте); runtime-проверка — на Windows. Direct3D 12 — следующий этап.
- OpenGL/Vulkan на Win32 до этапа платформы win32 — заглушки (WGL / VK_KHR_win32_surface); цепочка модуля компилируется под Windows целиком.

> Graphics — платформенный слой (`include/platform/`, `src/platform/`)

- `platform/api.hpp` — общий контракт: `WindowSettings` (resolution/name/type Windowed|Fullscreen|Borderless — имена из старого API), `EventType`/`Event` (Resize/Close/KeyDown/KeyUp/MouseMove/MouseButton/Scroll; имена KeyDown/KeyUp вместо KeyPress/KeyRelease — макросы X11).
- Платформа **X11** (первый этап цепи x11 → wayland → win32): класс `X11::Window` на чистом Xlib (без GLFW) — создание с визуалом бэкенда (`OpenGL::ChooseVisual`) или по умолчанию, WM_DELETE_WINDOW, очередь событий (ConfigureNotify/ClientMessage/XLookupString/Motion/Button/колесо), заголовок (XStoreName/XFetchName), resize, fullscreen через `_NET_WM_STATE_FULLSCREEN`, borderless через `_MOTIF_WM_HINTS`, show/hide, нативные хэндлы для `BackendInitParams`. Ретрай XOpenDisplay (флейки Xvfb).
- Платформа **Wayland** (второй этап): класс `Wayland::Window` на wl_surface + xdg-shell (сгенерирован wayland-scanner из wayland-protocols, файлы в репозитории) — реестр глобалов (wl_compositor/xdg_wm_base/wl_seat), toplevel configure/close, ping/pong, ввод через wl_pointer/wl_keyboard + xkbcommon (keycode→keysym), заголовок, fullscreen, неблокирующий poll_events (poll(0) + prepare_read/read_events — иначе read_events блокируется). Размер задаёт композитор (resize — no-op, документировано). Нативные хэндлы: wl_display*/wl_surface* (для Vulkan VK_KHR_wayland_surface — следующий этап). Тесты — под headless-weston (run_tests.sh поднимает приватный сокет).
- `linux-wgraphics.rgset` — штатная сборка `librg-wip-graphics.a` через rgcmd.
- Бэкенд **Vulkan** (второй этап цепи): instance/device/очередь, Xlib surface (`VK_KHR_xlib_surface`), swapchain (FIFO/IMMEDIATE по vsync), render pass (color+depth), framebuffers, command buffers, семафоры/фенсы (2 кадра в полёте, вершинные staging-буферы по одному на кадр); шейдеры GLSL 450 → SPIR-V через libshaderc (`CreateShader`/`RecompileShader`/`UseShader`/`DestroyShader` — те же имена и GLSL-исходники, что в OpenGL); пайплайны по топологиям (лениво); UBO viewProj/model/setTexture/ColorSet; матричные слоты с автоматической конверсией GL→Vulkan (Y-flip + z [-1,1]→[0,1], `detail::ClipFix`); DrawPolygons/DrawMesh (индексы разворачиваются на CPU — индексный буфер на этапе буферов); Clear (loadOp + vkCmdClearAttachments), SetViewport (dynamic state), SetVSync (пересоздание swapchain), Present, ReadPixels (копия образа в staging-буфер, BGRA→RGBA, ожидание фенса). Проверено на llvmpipe (vulkan-swrast) под Xvfb.
- **Vulkan до паритета с OpenGL** (этап Linux-полноты, `80bc5a1` и далее): буферный API (CreateBuffer/BufferData/BindBuffer/DestroyBuffer/SetVertexAttributes — host-visible с ростом; DrawArrays/DrawElements настоящие; DrawMesh через индексный staging-буфер кадра, vkCmdDrawIndexed); текстуры (linear-tiling host-visible образы R8/RGB8/RGBA8, сэмплеры linear/nearest + repeat/clamp, descriptor set на текстуру: UBO binding 0 + сэмплер binding 1, белая 1×1 по умолчанию, TextureData с учётом rowPitch); текст FreeType (атлас R8 512×512, shelf packing, кэш глифов, текстовый шейдер alpha=color.a*растр.r, UTF-8 ядра). Экранная ориентация текстур совпадает с GL; конвенция ReadPixels: origin сверху-слева (у GL — снизу-слева), документировано.
- Платформа **Android** (`__ANDROID__`, NDK): `Android::Window` — ANativeWindow из native_app_glue (init/set_input_queue), ввод AInputQueue (key/motion → Event), resize при повороте экрана, request_close; размер/fullscreen/заголовок задаёт система (no-op, документировано). Нативный хэндл ANativeWindow* для EGL/VK-android (интеграция бэкендов — следующий этап). Compile-тест: `tests/modules-wip/Graphics/android_check.sh` (NDK clang `--target=aarch64-linux-android21`, проверено с /opt/android-ndk).

> Examples

- `examples/graphics_demo.cpp` + `graphics_demo.rgset`: демо нового API — окно X11 с визуалом OpenGL, вращающийся треугольник, текст FreeType, события resize/close; `--frames=N` для headless-проверок. Проверено под Xvfb (30 кадров, rc=0). Без std.

> Docs

- `docs-html/modules/graphics/`: index переписан под новую архитектуру + новые страницы math, backend-api, opengl, vulkan, directx, platforms (стиль сниппета мейнтейнера, clickable-code); навигация nav.js дополнена детьми Graphics; карточка модуля в modules/index.html обновлена.

> Kernel

- `vec2/3/4`: constexpr-конструкторы, деструкторы и операторы (нужно для compile-time математики Graphics); кейс `vec.constexpr_vectors` (204-й).

> Tests

- `tests/modules-wip/Graphics/`: харнесс + драйвер + 80 кейсов (math_vec 9, math_mat4 10, math_transform 8, opengl 12, texture 4, text 5, vulkan 9, directx 3, x11 7, wayland 4, vk_texture 4, vk_text 3, vk_buffers 2). OpenGL/Vulkan-тесты — под Xvfb (Mesa llvmpipe / vulkan-swrast), Wayland — под headless-weston, проверка рендера readback'ом пикселей; текст — сканирование освещённых пикселей (нужен ttf-dejavu); DirectX на Linux — проверка контракта заглушки; X11 — события через XSendEvent + полная интеграция окно→OpenGL; `run_tests.sh` сам поднимает Xvfb и weston (приватные дисплей/сокет + ожидание готовности). AVX-вариант тестов (`RG_MATH_AVX`) собирается и прогоняется автоматически. `mingw_check.sh` — кросс-компиляция модуля с реальным D3D11 под Windows.

## FIX

> Kernel

- `CP_UTF8` в `convert.hpp` защищён `#ifndef` — windows.h определяет макрос с тем же именем/значением (конфликт ломал Win32-сборку).

> Graphics

- Отладка: все `RG_LOG_*` в backend/platform Graphics заменены на `LogPost` (`RG_LOGPOST_*`, посты `RG_HIDDEN_LOGPOST` в пространствах имён бэкендов/платформ); макросы ядра не тронуты (`80bc5a1`).
- Vulkan `BindBuffer` и привязка descriptor set выполняются внутри открытого кадра (`EnsureFrame`) — раньше привязка до первого draw терялась.
- Цепочка модуля Graphics перестроена: `include.hpp` больше не тянет glad/GLFW (их нет в вендорах); старый GLFW-слой `low/med/high` подключается только при `RG_GRAPHICS_LEGACY_GLFW`. Зависимости: WIP-ядро (прямой путь), системный freetype2, вендорный stb (реализация — только в TU библиотеки).
- Загрузчик GL: `decltype(&name)` уже указатель (лишняя `*` давала двойной указатель); `GL_GLEXT_PROTOTYPES` для прототипов glext.h.
- 3.3+ отрисовка: `UploadMatrices` теперь активирует программу (`glUseProgram`) до записи uniform'ов — без этого core-профиль рисовал чёрным (GL_INVALID_OPERATION). Setter'ы uniform'ов тоже активируют целевую программу; в профиле 2.0 запись uniform'ов при привязке текстуры отключена (активация программы ломает fixed-function), а fixed-function отрисовка сбрасывает активную программу.
- `TextureData` сохраняет текущую привязку текстуры (раньше сбрасывал в 0 — последующая отрисовка теряла сэмплирование).
- `glDrawArrays/glDrawElements` — GL 1.1, вызываются напрямую (не через загрузчик).

## CHORE

- Зависимости для разработки/тестов (установлены пользователем): mesa, xorg-server-xvfb, libxrandr/libxinerama/libxcursor/libxi, vulkan-headers/vulkan-icd-loader/vulkan-swrast, wayland/wayland-protocols, mingw-w64-gcc, xorg-xdpyinfo, ttf-dejavu, shaderc, vulkan-tools, weston, libxkbcommon. Вендор stb инициализирован (`git submodule update --init vendor/include/stb`).
- Проверено: Graphics 80/80 (clang SSE2, clang AVX, GCC), Kernel 204/204 (clang, GCC), rgcmd-сборка `librg-wip-graphics.a`, MinGW compile-тест D3D11, Android compile-тест NDK, демо под Xvfb (30 кадров), doxygen без ошибок, docs-html 0 битых ссылок.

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
