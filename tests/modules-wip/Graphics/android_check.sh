#!/usr/bin/env bash
# Cross-compile check: the WIP Graphics module for Android via the NDK.
# Platform layer Android::Window (ANativeWindow + AInputQueue); backends
# compiled in: OpenGL ES 3.0 / EGL (real), Vulkan VK_KHR_android_surface
# (real). Runtime verification requires a device/emulator (compile-only).
#
# Usage: tests/modules-wip/Graphics/android_check.sh [ndk-path]
# Requires: Android NDK (default /opt/android-ndk); system shaderc headers
# (NDK sysroot has no shaderc — a local symlink to /usr/include/shaderc is
# used so only shaderc is exposed, not host glibc).

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

NDK="${1:-/opt/android-ndk}"
CXX="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++"
NM="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-nm"
if [ ! -x "$CXX" ]; then
  echo "android_check: NDK clang++ not found at $CXX" >&2
  exit 2
fi

OUT="tests/modules-wip/Graphics/build"
mkdir -p "$OUT"

# shaderc headers (compile-only): expose only shaderc, not host glibc.
if [ ! -f /usr/include/shaderc/shaderc.h ]; then
  echo "android_check: /usr/include/shaderc/shaderc.h not found (pacman -S shaderc)" >&2
  exit 2
fi
mkdir -p "$OUT/hostinc"
ln -sfn /usr/include/shaderc "$OUT/hostinc/shaderc"

cat > "$OUT/android_check.cpp" <<'EOF'
// Compile-only probe of the Android platform layer.
#define RG_WIP
#include <Rinegine/Kernel>
#include "modules-wip/Graphics/include/platform/api.hpp"
#include "modules-wip/Graphics/include/platform/android/window.hpp"
namespace G = Rinegine::Graphics;
void android_probe(ANativeWindow* nw, AInputQueue* q) {
  G::Android::Window w;
  G::WindowSettings s;
  w.init(s, nw);
  w.set_input_queue(q);
  w.poll_events();
  (void)w.size();
  (void)w.native_window();
  w.close();
}
EOF

echo "[1/3] compile Android platform probe (aarch64-linux-android21)"
"$CXX" --target=aarch64-linux-android21 -std=c++23 -O1 -DRG_DEBUG \
  -I./ -c "$OUT/android_check.cpp" -o "$OUT/android_check.o"
echo "OK: Android platform layer compiles with the NDK"

echo "[2/3] compile full Graphics.cpp for Android (aarch64-linux-android26)"
# Бэкенды OpenGL ES3/EGL и Vulkan VK_KHR_android_surface компилируются
# полностью (RG_OPENGL_ES: fixed-function выключен, профиль ES3).
"$CXX" --target=aarch64-linux-android26 -std=c++23 -O1 -DRG_DEBUG \
  -I./ -Ivendor/include -I/usr/include/freetype2 -I"$OUT/hostinc" \
  -c modules-wip/Graphics/Graphics.cpp -o "$OUT/graphics_android.o"

echo "[3/3] verify real backend symbols present (no stubs)"
fail=0
for sym in eglGetDisplay eglCreateContext vkCreateAndroidSurfaceKHR; do
  if "$NM" "$OUT/graphics_android.o" 2>/dev/null | grep "$sym" >/dev/null 2>&1; then
    echo "  OK: $sym"
  else
    echo "  FAIL: $sym missing" >&2
    fail=1
  fi
done
[ "$fail" = 0 ] || exit 1
echo "OK: full Graphics.cpp compiles for Android (NDK), backends real"