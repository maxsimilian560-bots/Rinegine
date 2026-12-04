#!/usr/bin/env bash
# Build the WIP Graphics module tests.
#
# Compiler selection: clang++ by default (the framework's native compiler);
# GCC is supported as a fallback (compat shim from the Kernel tests).
# Run from the framework root (the script cd's there).
#
# Builds: kernel library, graphics library (unity TU), test driver, and an
# AVX variant (graphics_tests_avx) when the host CPU supports AVX.
#
# Usage: tests/modules-wip/Graphics/build.sh
# Run:   tests/modules-wip/Graphics/run_tests.sh   (starts Xvfb automatically)

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

# stb — git-сабмодуль: в свежем клоне пуст, пока не инициализирован.
if [ ! -f vendor/include/stb/stb_image.h ]; then
  echo "build.sh: сабмодуль stb не инициализирован — выполните:" >&2
  echo "  git submodule update --init vendor/include/stb" >&2
  exit 2
fi

if [ -z "${CXX:-}" ]; then
  if command -v clang++ >/dev/null 2>&1; then CXX=clang++; else CXX=g++; fi
fi
case "$CXX" in
  *clang*) COMPAT=0 ;;
  *)       COMPAT=1 ;;
esac

STD="-std=c++23"
FLAGS="-O2 -g -DRG_DEBUG -fno-omit-frame-pointer"
GINC="-I./ -Ivendor/include -I/usr/include/freetype2"
OUT="tests/modules-wip/Graphics/build"
mkdir -p "$OUT"

EXTRA=""
if [ "$COMPAT" = 1 ]; then
  EXTRA="-include tests/modules-wip/Kernel/compat/gcc.hpp"
fi

echo "[1/5] kernel library (modules-wip/Kernel/Kernel.cpp) with $CXX"
$CXX $STD $FLAGS $EXTRA -I./ -c modules-wip/Kernel/Kernel.cpp -o "$OUT/kernel.o"
ar rcs "$OUT/librg-wip-kernel.a" "$OUT/kernel.o"

echo "[2/5] graphics library (modules-wip/Graphics/Graphics.cpp)"
$CXX $STD $FLAGS $GINC $EXTRA -c modules-wip/Graphics/Graphics.cpp -o "$OUT/graphics.o"
ar rcs "$OUT/librg-wip-graphics.a" "$OUT/graphics.o"

echo "[3/5] test driver (tests/modules-wip/Graphics/main.cpp)"
$CXX $STD $FLAGS -DRG_WIP $GINC $EXTRA -c tests/modules-wip/Graphics/main.cpp -o "$OUT/graphics_tests.o"

echo "[4/5] link"
$CXX "$OUT/graphics_tests.o" -L"$OUT" -lrg-wip-graphics -lrg-wip-kernel \
  -lGL -lX11 -lfreetype -lvulkan -lshaderc_shared -lwayland-client -lxkbcommon -o "$OUT/graphics_tests"

echo "[5/5] AVX variant (RG_MATH_AVX)"
if grep -qw avx /proc/cpuinfo 2>/dev/null; then
  $CXX $STD $FLAGS -DRG_WIP -DRG_MATH_AVX -mavx $GINC $EXTRA \
    -c tests/modules-wip/Graphics/main.cpp -o "$OUT/graphics_tests_avx.o"
  $CXX "$OUT/graphics_tests_avx.o" -L"$OUT" -lrg-wip-graphics -lrg-wip-kernel \
    -lGL -lX11 -lfreetype -lvulkan -lshaderc_shared -lwayland-client -lxkbcommon -o "$OUT/graphics_tests_avx"
  echo "      built: $OUT/graphics_tests_avx"
else
  echo "      skipped: host CPU has no AVX"
fi

echo "done: $OUT/graphics_tests"
echo "Run: tests/modules-wip/Graphics/run_tests.sh   (Xvfb + all tests)"