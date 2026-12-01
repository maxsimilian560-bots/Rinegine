# Graphics (WIP)

Графика: математика (mat4 SSE2/AVX), бэкенды OpenGL/Vulkan/DirectX,
платформы X11/Wayland/Win32/Android, объектный слой (Object/Scene/Camera),
runtime-переключение API, GUI-крепление к краям.

## Слои

- `math/` — vec/mat4 (SSE2/AVX), transform.
- `backend/` — универсальный контракт; OpenGL (GLX/WGL/EGL-GLES3),
  Vulkan (Xlib/Win32/Android surface), DirectX (D3D11, Win32).
- `platform/` — Window: X11/Wayland (Linux), Win32 (Windows), Android.
- `med/` — диспетчеризация бэкендов, Renderer.
- `high/` — Object → Sprite/Object3D/MeshObject/Text/Background,
  Scene/Camera, GUI (GuiLink/GuiMatrix).

## Сборка

```
rgctl -f linux-wgraphics.rgset    # librg-wip-graphics.a
```

Зависимости: mesa (GL), libx11, freetype2, vulkan-headers/loader,
shaderc, wayland-client, libxkbcommon; stb (vendor).

## Тесты

```
tests/modules-wip/Graphics/build.sh
tests/modules-wip/Graphics/run_tests.sh     # 100 кейсов (SSE2+AVX), Xvfb
tests/modules-wip/Graphics/mingw_check.sh   # Win32
tests/modules-wip/Graphics/android_check.sh # Android
```

## Вход

`#include <Rinegine/WIP/Graphics>`.