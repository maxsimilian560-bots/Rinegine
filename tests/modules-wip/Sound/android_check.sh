#!/usr/bin/env bash
# Cross-compile check: the WIP Sound module (with the real AAudio backend)
# must compile with the NDK (aarch64-linux-android26, AAudio API level).
# Runtime verification requires a device/emulator — out of scope here.
#
# Usage: tests/modules-wip/Sound/android_check.sh [ndk-path]
# Requires: Android NDK (default /opt/android-ndk).

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

NDK="${1:-/opt/android-ndk}"
CXX="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++"
if [ ! -x "$CXX" ]; then
  echo "android_check: NDK clang++ not found at $CXX" >&2
  exit 2
fi

OUT="tests/modules-wip/Sound/build"
mkdir -p "$OUT"

echo "[1/2] compile Sound.cpp for Android (aarch64-linux-android26)"
"$CXX" --target=aarch64-linux-android26 -std=c++23 -O2 -DRG_DEBUG \
  -I./ -Ivendor/include \
  -c modules-wip/Sound/Sound.cpp -o "$OUT/sound_android.o"

echo "[2/2] verify AAudio symbols present"
if "$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-nm" "$OUT/sound_android.o" 2>/dev/null \
    | grep "AAudio_createStreamBuilder" >/dev/null; then
  echo "OK: AAudio backend compiled into sound_android.o"
else
  echo "FAIL: AAudio symbols missing" >&2
  exit 1
fi