# Тесты модуля Graphics (modules-wip/Graphics)

Набор из **100 тест-кейсов в 16 сюитах**: математический слой, бэкенды OpenGL,
Vulkan (включая паритет: текстуры/текст/буферы) и DirectX, платформы X11 и
Wayland, текстуры и текст (FreeType), диспетчеризация бэкендов и объектный
слой (Object/Scene/Camera, runtime-переключение API).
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
`libx11`, `freetype2`, `xorg-xdpyinfo` (ожидание готовности Xvfb),
`weston` + `libxkbcommon` (Wayland-тесты), `shaderc` + `vulkan-swrast`
(Vulkan), `ttf-dejavu` (текст), `mingw-w64-gcc` (compile-тест DirectX).
Вендор: `vendor/include/stb` (сабмодуль, инициализируется
`git submodule update --init vendor/include/stb`).

Сгенерированный xdg-shell (лежит в репозитории) пересоздаётся так:

```bash
wayland-scanner client-header /usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml \
  modules-wip/Graphics/include/platform/wayland/xdg-shell-client.h
wayland-scanner private-code /usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml \
  modules-wip/Graphics/src/platform/wayland/xdg-shell-code.h
```

## Карта покрытия

| Сюит | Кейсы | Что проверяется |
|---|---|---|
| `math_vec` | 9 | dot/cross/length/normalize/distance/mix/reflect/min/max/clamp/углы, constexpr-пути |
| `math_mat4` | 10 | layout (64 байта, column-major), конструкторы, умножение (SSE2/AVX сверка со скаляром), vec-трансформ, транспонирование, определитель, обратная, constexpr |
| `math_transform` | 8 | translate/rotate/scale, perspective/ortho/frustum (GL [-1,1] и ZO [0,1]), lookAt |
| `opengl` | 12 | контексты 2.0/3.3/4.6 (GLX), очистка и readback пикселей, треугольники во всех профилях, индексный меш, шейдеры (кастомные + перекомпиляция на лету + невалидный исходник), буферы + DrawArrays, матричные слоты, legacy клиентские массивы (2.0) |
| `texture` | 4 | RGBA8/R8 (nearest, точные текселы), обновление области (TextureData), уничтожение текстуры отключает сэмплирование |
| `text` | 5 | FreeType-растр в атлас: рендер в 2.0/3.3, UTF-8 кириллица, масштаб меняет покрытие, невалидный путь шрифта. Нужен ttf-dejavu |
| `vulkan` | 9 | контекст на llvmpipe (Xlib surface), очистка/readback, полноэкранный и половинный треугольники (Y-flip), индексный меш, шейдеры GLSL→SPIR-V + перекомпиляция, невалидный исходник, матричные слоты, тест глубины |
| `directx` | 3 | контракт заглушки на Linux (Init false, хэндлы 0, матричные слоты). Реальный D3D11 — `mingw_check.sh` (compile-тест под Windows); runtime — на Windows |
| `x11` | 8 | создание/закрытие окна, resize-событие, close через WM_DELETE_WINDOW, key/mouse события (XSendEvent), заголовок (XFetchName), глобальная позиция курсора (XWarpPointer+XQueryPointer), полная интеграция X11→OpenGL с readback |
| `wayland` | 4 | создание/закрытие под headless-weston, fullscreen→configure→Resize, resize задаёт композитор (no-op клиента), заголовок + стабильность poll |
| `vk_texture` | 4 | паритет текстур Vulkan: RGBA8/R8 (nearest), subimage, destroy (readback origin сверху-слева) |
| `vk_text` | 3 | текст Vulkan: FreeType-атлас, UTF-8 кириллица, невалидный шрифт |
| `vk_buffers` | 2 | буферный API Vulkan: DrawArrays через VBO, DrawElements через индексный буфер |
| `dispatch` | 5 | таблица BackendApi + заглушки DirectX, lifecycle кадра Renderer, отказ переключения mid-frame, переключение GL↔VK с readback центра, микробенчмарк if vs указатели (нс/вызов в выводе) |
| `gui` | 6 | математика якорей GuiMatrix, SetSurfaceSize, спрайт CenterCenter в GL↔VK, угловые якоря readback (GL/VK origin), текст CenterTop, GUI-проход поверх 3D |
| `objects` | 8 | Object::ApplyTransform, анимация Sprite, MeshObject, рендер сцены с readback, Text, авто-пересоздание ресурсов при GL↔VK, регрессия мульти-draw кадра Vulkan (UBO-кольцо/staging/утечка DrawText), Remove/Clear |

## Известные ограничения

- Сюиты `opengl`/`vulkan` требуют X-сервера: без дисплея кейсы падают с
  понятной ошибкой (запускай через `run_tests.sh`). Математические сюиты
  работают без дисплея.
- `Vulkan::ReadPixels` завершает текущий кадр (submit + present + wait
  fence): один readback на кадр; для нескольких проверок рисуй кадр заново.
  Поверхность B8G8R8A8 — ReadPixels приводит к RGBA8 (контракт API).
- Vulkan validation layers включаются макросом `RG_VULKAN_VALIDATION`
  (нужен пакет `vulkan-validation-layers`; по умолчанию выключены).
- Vulkan-бэкенд, этап 1: буферный API (CreateBuffer/DrawArrays/DrawElements),
  текстуры и текст — следующие этапы; произвольные uniform'ы по имени —
  этап 2 (сейчас: матричные слоты + setTexture/ColorSet).
- Тесты и библиотеки должны собираться одним компилятором: clang-драйвер
  не линкуется с GCC-сборкой ядра (декоративное asm-имя LinkTest-символа
  в `interPoint.hpp` существует только в clang-ветке).
- Корневой `librg-wip-kernel.a` в репозитории — сборка мейнтейнера с его
  машины (`-march=native`); на этой машине он может не запускаться
  (SIGILL). Тесты собирают свою kernel-библиотеку в `build/`.