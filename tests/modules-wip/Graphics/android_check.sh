#!/usr/bin/env bash
# Cross-compile check: the Android platform layer (ANativeWindow +
# AInputQueue) must compile with the NDK. Runtime verification requires a
# device/emulator; backend integration (EGL/VK-android) is a later stage.
#
# Usage: tests/modules-wip/Graphics/android_check.sh [ndk-path]
# Requires: Android NDK (default /opt/android-ndk).

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

NDK="${1:-/opt/android-ndk}"
CXX="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++"
if [ ! -x "$CXX" ]; then
  echo "android_check: NDK clang++ not found at $CXX" >&2
  exit 2
fi

OUT="tests/modules-wip/Graphics/build"
mkdir -p "$OUT"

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

echo "[1/2] compile Android platform probe (aarch64-linux-android21)"
"$CXX" --target=aarch64-linux-android21 -std=c++23 -O1 -DRG_DEBUG \
  -I./ -c "$OUT/android_check.cpp" -o "$OUT/android_check.o"
echo "OK: Android platform layer compiles with the NDK"

echo "[2/2] compile full Graphics.cpp for Android (aarch64-linux-android26)"
# Бэкенды OpenGL/Vulkan на Android — заглушки (EGL/VK-android — поздний
# этап), платформенный слой Android компилируется полностью.
"$CXX" --target=aarch64-linux-android26 -std=c++23 -O1 -DRG_DEBUG \
  -I./ -Ivendor/include -I/usr/include/freetype2 \
  -c modules-wip/Graphics/Graphics.cpp -o "$OUT/graphics_android.o"
echo "OK: full Graphics.cpp compiles for Android (NDK)"