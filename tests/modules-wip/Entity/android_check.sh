#!/usr/bin/env bash
# Cross-compile check: the WIP Entity module for Android via the NDK.
# Entity — интегратор Graphics+Sound (header-only); Entity.cpp — unity-TU.
# Compile-only (рантайм требует устройства). Graphics/Sound бэкенды на
# Android компилируются (EGL/GLES3/VK-android).
#
# Usage: tests/modules-wip/Entity/android_check.sh [ndk-path]
# Requires: Android NDK (default /opt/android-ndk); system shaderc headers.

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

NDK="${1:-/opt/android-ndk}"
CXX="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++"
NM="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-nm"
if [ ! -x "$CXX" ]; then
  echo "android_check: NDK clang++ not found at $CXX" >&2
  exit 2
fi

OUT="tests/modules-wip/Entity/build"
mkdir -p "$OUT"

if [ ! -f /usr/include/shaderc/shaderc.h ]; then
  echo "android_check: /usr/include/shaderc/shaderc.h not found (pacman -S shaderc)" >&2
  exit 2
fi
mkdir -p "$OUT/hostinc"
ln -sfn /usr/include/shaderc "$OUT/hostinc/shaderc"

echo "[1/2] compile Entity.cpp for Android (aarch64-linux-android26)"
"$CXX" --target=aarch64-linux-android26 -std=c++23 -O1 -DRG_DEBUG \
  -I./ -Ivendor/include -I/usr/include/freetype2 -I"$OUT/hostinc" \
  -c modules-wip/Entity/Entity.cpp -o "$OUT/entity_android.o"

echo "[2/2] verify Entity symbols present"
if "$NM" "$OUT/entity_android.o" 2>/dev/null | grep "Rinegine" >/dev/null 2>&1; then
  echo "  OK: Entity symbols present"
else
  echo "  FAIL: no Entity symbols" >&2
  exit 1
fi
echo "OK: Entity.cpp compiles for Android (NDK)"