#!/usr/bin/env bash
# Cross-compile check: the WIP Graphics module for Windows via MinGW.
# Backends compiled in: Direct3D 11 (real), OpenGL/WGL (real), Vulkan
# VK_KHR_win32_surface (real); platform layer Win32::Window (real).
# Runtime verification of DirectX/WGL/Vulkan requires Windows — out of
# scope on this Linux host (compile-only).
#
# Usage: tests/modules-wip/Graphics/mingw_check.sh
# Requires: mingw-w64-gcc; freetype + vulkan-headers + shaderc system
# Linux headers are used for the compile-only check (-idirafter /usr/include
# pulls host vulkan/shaderc after the MinGW sysroot; mingw-w64-freetype2 is
# in AUR).

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

CXX=x86_64-w64-mingw32-g++
if ! command -v "$CXX" >/dev/null 2>&1; then
  echo "mingw_check: $CXX not found (pacman -S mingw-w64-gcc)" >&2
  exit 2
fi

OUT="tests/modules-wip/Graphics/build"
mkdir -p "$OUT"

cat > "$OUT/win32_platform_probe.cpp" <<'EOF'
// Compile-only probe of the Win32 platform layer (HWND + message loop).
#define RG_WIP
#include <Rinegine/Kernel>
#include "modules-wip/Graphics/include/platform/api.hpp"
#include "modules-wip/Graphics/include/platform/win32/window.hpp"
namespace G = Rinegine::Graphics;
void win32_probe() {
  G::Win32::Window w;
  G::WindowSettings s;
  w.init(s);
  w.poll_events();
  (void)w.size();
  (void)w.native_display();
  (void)w.native_window();
  w.set_title("probe");
  w.resize(640, 480);
  w.set_fullscreen(true);
  w.close();
}
EOF

echo "[1/3] compile Win32 platform probe (Win32::Window)"
"$CXX" -std=c++23 -O1 -DRG_DEBUG \
  -include tests/modules-wip/Kernel/compat/gcc.hpp \
  -I./ -c "$OUT/win32_platform_probe.cpp" -o "$OUT/win32_platform_probe.o"
echo "OK: Win32 platform layer compiles with MinGW"

echo "[2/3] compile full Graphics.cpp for Win32 (D3D11 + OpenGL/WGL + Vulkan)"
"$CXX" -std=c++23 -O2 -DRG_DEBUG \
  -include tests/modules-wip/Kernel/compat/gcc.hpp \
  -I./ -Ivendor/include -I/usr/include/freetype2 -idirafter /usr/include \
  -c modules-wip/Graphics/Graphics.cpp -o "$OUT/graphics_win.o"

echo "[3/3] verify real backend symbols present (no stubs)"
NM=x86_64-w64-mingw32-nm
fail=0
for sym in D3D11CreateDevice vkCreateWin32SurfaceKHR wglCreateContext; do
  if "$NM" "$OUT/graphics_win.o" 2>/dev/null | grep "$sym" >/dev/null 2>&1; then
    echo "  OK: $sym"
  else
    echo "  FAIL: $sym missing" >&2
    fail=1
  fi
done
[ "$fail" = 0 ] || exit 1
echo "OK: full Graphics.cpp compiles for Win32 (MinGW), backends real"