#!/usr/bin/env bash
# Cross-compile check: the FULL WIP Kernel unity TU (modules-wip/Kernel/
# Kernel.cpp) must compile for Windows (MinGW) and Android (NDK).
# Previously only the mod-system probe was cross-checked (mod_cross_check.sh)
# and win-kernel.rgset targeted the old stable modules/src/Kernel.cpp.
# Runtime verification requires Windows / a device; this is compile-only.
#
# Usage: tests/modules-wip/Kernel/kernel_cross_check.sh [ndk-path]
# Requires: mingw-w64-gcc; Android NDK (default /opt/android-ndk).

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

OUT="tests/modules-wip/Kernel/build"
mkdir -p "$OUT"

MINGW=x86_64-w64-mingw32-g++
if ! command -v "$MINGW" >/dev/null 2>&1; then
  echo "kernel_cross_check: $MINGW not found (pacman -S mingw-w64-gcc)" >&2
  exit 2
fi

echo "[1/2] compile full Kernel.cpp for Win32 (MinGW)"
"$MINGW" -std=c++23 -O1 -DRG_DEBUG \
  -include tests/modules-wip/Kernel/compat/gcc.hpp \
  -I./ -c modules-wip/Kernel/Kernel.cpp -o "$OUT/kernel_win.o"
echo "OK: Kernel.cpp compiles for Win32"

NDK="${1:-/opt/android-ndk}"
CXX="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++"
if [ ! -x "$CXX" ]; then
  echo "kernel_cross_check: NDK clang++ not found at $CXX" >&2
  exit 2
fi

echo "[2/2] compile full Kernel.cpp for Android (aarch64-linux-android26)"
"$CXX" --target=aarch64-linux-android26 -std=c++23 -O1 -DRG_DEBUG \
  -I./ -c modules-wip/Kernel/Kernel.cpp -o "$OUT/kernel_android.o"
echo "OK: Kernel.cpp compiles for Android (NDK)"