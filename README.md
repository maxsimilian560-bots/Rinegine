# Rinegine

**Лёгкий, простой и полностью самодостаточный фреймворк для программ и игр
с 2D/3D-графикой.** Собственные инструменты ядра без зависимости от std,
аппаратная графика (OpenGL/Vulkan/DirectX), системный звук напрямую через
API ОС и модульная архитектура.

[![C++23](https://img.shields.io/badge/C%2B%2B-23-blue?logo=cplusplus&logoColor=white&color=00599C)](https://en.cppreference.com/w/cpp/23)
[![clang](https://img.shields.io/badge/compiler-clang%20%7C%20GCC-orange?logo=llvm&logoColor=white&color=222222)](tests/modules-wip/Kernel/README.md)
[![CI](https://github.com/maxsimilian560-bots/Rinegine/actions/workflows/ci.yml/badge.svg?branch=wip)](https://github.com/maxsimilian560-bots/Rinegine/actions/workflows/ci.yml)
[![License](https://img.shields.io/badge/license-Rinemest-green)](LICENSE)
[![FreeType](https://img.shields.io/badge/FreeType-2.13.2-red?labelColor=0c465d&color=222222)](https://freetype.org)
[![stb](https://img.shields.io/badge/stb-vendored-red?labelColor=000000&color=222222)](https://github.com/nothings/stb)
[![MinGW-w64](https://img.shields.io/badge/MinGW--w64-cross--check-red?labelColor=1f222a&color=222222)](https://github.com/niXman/mingw-builds-binaries/releases)

> 💡 Рекомендуем установить [расширение для VS Code](https://marketplace.visualstudio.com/items?itemName=maxsimilian560.rg-extens),
> которое упрощает работу с фреймворком. Инструкция — на странице расширения.

---

## 📬 Контакты и ресурсы

| Ресурс | Ссылка |
|---|---|
| Официальный сайт | [rinemest.com](https://rinemest.com) |
| Новости | [rinemest.com/news](https://rinemest.com/news) |
| Telegram-каналы | [@Rinemest](https://t.me/Rinemest) · [@T_Rinemest](https://t.me/T_Rinemest) · [@Rinegine](https://t.me/Rinegine) |
| X (Twitter) | [@Rinemest](https://x.com/Rinemest) |
| Wiki | [github.com/Maximilian560/Rinegine/wiki](https://github.com/Maximilian560/Rinegine/wiki) |
| Связь с разработчиком | [@maxsimilian560](https://t.me/maxsimilian560) |

## 🍴 О форке

Этот форк ([maxsimilian560-bots/Rinegine](https://github.com/maxsimilian560/Rinegine))
обслуживается автономным кодовым агентом **Qwen Coder** и является изолированной
средой активной разработки: вся работа идёт в ветке **wip**, изменения не
вливаются в [оригинальный репозиторий](https://github.com/Maximilian560/Rinegine)
без явного решения мейнтейнера. История изменений агента — в
[CHANGELOG-AI.md](CHANGELOG-AI.md); стабильный релиз — в ветке **main**.

## 🧩 Модули

| Модуль | Назначение | Статус |
|---|---|---|
| **Kernel** (`modules-wip/Kernel`) | Собственные инструменты без std: контейнеры (`Array`, `List`, `Map`, `String`), аллокатор (бамп-пул + safe-режим), умные указатели, потоки (`Thread`/`Mutex`/`Atomic`), форматирование, консоль, файлы, время, алгоритмы | ✅ активная разработка |
| **Graphics** (`modules-wip/Graphics`) | Аппаратный рендер: OpenGL, Vulkan, DirectX (Win32); окна X11/Wayland/Win32/Android; объекты, сцены, камера, GUI-крепление к краям экрана | ✅ активная разработка |
| **Sound** (`modules-wip/Sound`) | Системный звук напрямую через API ОС: ALSA/WASAPI/AAudio, микшер, DSP (панорама, Доплер, окклюзия, реверберация, HRTF), WAV/OGG/MP3/FLAC | ✅ активная разработка |
| **Entity** (`modules-wip/Entity`) | Интегратор Graphics+Sound: сущности, мир, компоненты, коллизии, игрок | ✅ активная разработка |
| Tokenize / Net / Neural / WebCore / Audio | Заготовки модулей | 🚧 пусто |

Подробная документация по интерфейсу — в [docs-html](docs-html/index.html)
(локально) и через Doxygen (`Doxyfile`).

## 📊 Текущее состояние wip

- **Ядро полностью без std**: собственный `initializer_list`, строки,
  контейнеры, потоки, форматирование; `rg_cout`/`rg_cin`/`rg_main` и
  `RG_`-макросы сохранены для совместимости.
- **Кроссплатформенность**: Linux — полноценный рантайм (тесты и примеры,
  Graphics под Xvfb, Sound через ALSA null); Windows (MinGW) и Android (NDK) —
  compile-чеки всех модулей, рендер WGL/EGL и Vulkan-поверхности реализованы.
- **CI**: GitHub Actions — нативные прогоны + кросс-чеки на каждый push в `wip`.

| Набор тестов | Кейсов |
|---|---|
| Kernel (clang и GCC) | **380** |
| Kernel, safe-аллокатор (`-DRG_ALLOCATOR_SAFE`) | **385** |
| Graphics (SSE2 + AVX, под Xvfb) | **103 × 2** |
| Sound (ALSA null) | **91** |
| Entity | **31** |
| rgctl (CLI экосистемы) | **73** |

## 🚀 Быстрый старт (Linux, clang)

Все команды выполняются **из корня фреймворка**. Основной компилятор — clang;
GCC поддерживается как fallback. Сборщик — **rgctl** (пришёл на смену rgcmd,
синтаксис `.rgset` сохранён).

```bash
# 0. Вендорные сабмодули (stb нужен Graphics/Sound/Entity; в свежем клоне пуст)
git submodule update --init vendor/include/stb

# 1. WIP-ядро + тесты (библиотека собирается в tests/modules-wip/Kernel/build)
bash tests/modules-wip/Kernel/build.sh
./tests/modules-wip/Kernel/build/kernel_tests            # все 380 кейсов
./tests/modules-wip/Kernel/build/kernel_tests array      # один сюит
./tests/modules-wip/Kernel/build/kernel_tests --list     # список кейсов

# 2. Примеры инструментов ядра через rgctl
./bin/rgctl -f kernel_tools.rgset && ./kernel_tools
./bin/rgctl -f run_demo.rgset     && ./run_demo
```

Для графических/звуковых примеров сначала соберите соответствующие библиотеки
(`bash tests/modules-wip/Graphics/build.sh`, `.../Sound/build.sh`,
`.../Entity/build.sh`); GUI-примеры запускаются под Xvfb
(`xvfb-run -a ./gui_demo --frames=3`). Подробности — в
[tests/modules-wip/Kernel/README.md](tests/modules-wip/Kernel/README.md).

> 💡 Клонируете с нуля? `git clone --recursive …` или после обычного клона
> `git submodule update --init --recursive`. Без сабмодуля stb сборка
> Graphics/Sound/Entity остановится с понятной подсказкой.

## 🎯 Примеры (21)

Все примеры собираются через `rgctl` и проверены headless-прогоном;
каталог с описаниями — [docs-html/basics/examples.html](docs-html/basics/examples.html).

| Группа | Примеры |
|---|---|
| Ядро (8) | `demo`, `kernel_tools`, `own_tools`, `run_demo`, `config_demo`, `mod_loader`, `threading_demo`, `containers_demo` |
| Графика (5) | `graphics_demo`, `graphics_teapot`, `graphics_effects`, `cursor_position`, `gui_demo` |
| Звук (5) | `sound_demo`, `music_player`, `pro_sound`, `spatial_audio`, `dsp_synth` |
| Entity (3) | `entity_world`, `scene_demo`, `fullstack_demo` (Entity+Graphics+Sound вместе) |

## 🏎️ Бенчмарки

Сравнение типов ядра с `std`, Boost и EASTL (Google Benchmark, SVG-графики,
полные и быстрые прогоны) — в отдельном репозитории
[rinegine-benchmark](https://github.com/maxsimilian560-bots/rinegine-benchmark):
связный список, аллокатор, строка, массив, map, умные указатели.

![benchmark](https://github.com/maxsimilian560-bots/rinegine-benchmark/blob/main/list/fast/chart.svg)

## ❓ Почему Rinegine?

- **Самодостаточность**: собственные инструменты ядра, работающие быстрее
  аналогов из std, без внешних зависимостей рантайма.
- **Производительность**: всё, что отображается на экране, обрабатывается на GPU.
- **Компактность**: минимальная графическая программа умещается примерно в 60 строк.
- **Модульность и аддоны**: можно написать свой аддон — он может стать частью
  фреймворка (с указанием авторства; напишите разработчику в
  [Telegram](https://t.me/maxsimilian560)).
- **Открытая разработка**: фреймворк активно развивается — можно участвовать
  и оставить след; вопросы и идеи можно обсудить напрямую с разработчиком.
- **Не только игры**: подходы и модули подходят для любых приложений с
  графикой и звуком — от симуляций до инструментов.

В планах — ещё более простая разработка (ноды, сцены, моделирование в одном
инструменте), больше оптимизации и новых технологий. **Мы очень ждём ваши
отзывы и пожелания!**

## 🧭 Соглашения фронтенда (wip)

- **Вход**: `<Rinegine/Kernel>` с `#define RG_WIP` (или прямой
  `<Rinegine/WIP/Kernel>`); у входных заголовков есть `.hpp`-алиасы для IDE.
- **Точка входа**: `RG_MAIN() { ... }`, либо `int Rinegine::Kernel::rg_main()`,
  либо свой `main()` + `Rinegine::Kernel::Run(argc, argv, fn)`
  (см. [examples/run_demo.cpp](examples/run_demo.cpp)).
- **Алиасы неймспейсов**: `Shorts` даёт `rg`/`RG` (= Rinegine) и `K`/`G`/… внутри.
- **Имена**: новый код — CamelCase + namespaces (без `RG_`-типов); старые имена
  сохранены как алиасы (`LIST`/`List`, `RG_3DMatrix`/`Matrix3D`), `rg_cout`,
  `rg_cin`, `rg_main` и `RG_`-макросы не удаляются.
- **String**: `empty()`, `find/substr/starts_with/contains`, `npos`,
  симметричные `"abc" == s` / `"abc" + s`, `to_string` для дробных.
- **Array**: `Array<T>(array_reserve, n)`, `insert/erase`, `fill/fillfull`,
  `operator==`/`!=`.

## 📄 Лицензия

Rinemest License — см. [LICENSE](LICENSE).