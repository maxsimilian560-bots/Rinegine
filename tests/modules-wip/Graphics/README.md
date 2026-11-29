# Тесты модуля Graphics (modules-wip/Graphics)

Набор из **48 тест-кейсов в 6 сюитах**: математический слой, бэкенд OpenGL,
текстуры и текст (FreeType).
Один драйвер `main.cpp` подключает тесты из `test_*.hpp`; без аргументов
выполняются все тесты, с аргументами — выборка по сюиту/кейсу (`--list`,
`--help`; коды 0/1/2). Харнесс — по образцу тестов Kernel (POD-регистрация,
без аллокатора на статической инициализации).

## Сборка и запуск

```bash
# из корня фреймворка
tests/modules-wip/Graphics/build.sh      # clang по умолчанию, CXX=g++ — fallback
tests/modules-wip/Graphics/run_tests.sh  # поднимает Xvfb и гоняет все тесты
tests/modules-wip/Graphics/run_tests.sh math_mat4        # один сюит
tests/modules-wip/Graphics/run_tests.sh opengl.triangle_330  # один кейс
```

`build.sh` собирает: kernel-библиотеку, graphics-библиотеку (unity-TU
`Graphics.cpp`), драйвер и **AVX-вариант** (`graphics_tests_avx`,
`-mavx -DRG_MATH_AVX`) если CPU поддерживает AVX. `run_tests.sh` прогоняет
оба варианта под приватным Xvfb (софтверный GL — Mesa llvmpipe,
`LIBGL_ALWAYS_SOFTWARE=1`).

Штатный путь сборки библиотеки: `echo linux-wgraphics.rgset | ./bin/rgcmd`
(из корня фреймворка) → `librg-wip-graphics.a`.

## Зависимости

Системные пакеты (Arch): `mesa` (GL + llvmpipe), `xorg-server-xvfb`,
`libx11`, `freetype2`, `xorg-xdpyinfo` (ожидание готовности Xvfb).
Вендор: `vendor/include/stb` (сабмодуль, инициализируется
`git submodule update --init vendor/include/stb`).

## Карта покрытия

| Сюит | Кейсы | Что проверяется |
|---|---|---|
| `math_vec` | 9 | dot/cross/length/normalize/distance/mix/reflect/min/max/clamp/углы, constexpr-пути |
| `math_mat4` | 10 | layout (64 байта, column-major), конструкторы, умножение (SSE2/AVX сверка со скаляром), vec-трансформ, транспонирование, определитель, обратная, constexpr |
| `math_transform` | 8 | translate/rotate/scale, perspective/ortho/frustum (GL [-1,1] и ZO [0,1]), lookAt |
| `opengl` | 12 | контексты 2.0/3.3/4.6 (GLX), очистка и readback пикселей, треугольники во всех профилях, индексный меш, шейдеры (кастомные + перекомпиляция на лету + невалидный исходник), буферы + DrawArrays, матричные слоты, legacy клиентские массивы (2.0) |
| `texture` | 4 | RGBA8/R8 (nearest, точные текселы), обновление области (TextureData), уничтожение текстуры отключает сэмплирование |
| `text` | 5 | FreeType-растр в атлас: рендер в 2.0/3.3, UTF-8 кириллица, масштаб меняет покрытие, невалидный путь шрифта. Нужен ttf-dejavu |

## Известные ограничения

- Сюит `opengl` требует X-сервера: без дисплея кейсы падают с понятной
  ошибкой (запускай через `run_tests.sh`). Математические сюиты работают
  без дисплея.
- Тесты и библиотеки должны собираться одним компилятором: clang-драйвер
  не линкуется с GCC-сборкой ядра (декоративное asm-имя LinkTest-символа
  в `interPoint.hpp` существует только в clang-ветке).
- Корневой `librg-wip-kernel.a` в репозитории — сборка мейнтейнера с его
  машины (`-march=native`); на этой машине он может не запускаться
  (SIGILL). Тесты собирают свою kernel-библиотеку в `build/`.