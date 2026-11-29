#!/usr/bin/env bash
# Build the WIP Graphics module tests.
#
# Compiler selection: clang++ by default (the framework's native compiler);
# GCC is supported as a fallback (compat shim from the Kernel tests).
# Run from the framework root (the script cd's there).
#
# Additionally builds an AVX variant (graphics_tests_avx) when the host CPU
# supports AVX: same sources with -mavx -DRG_MATH_AVX, exercising the
# 256-bit mat4 path.
#
# Usage: tests/modules-wip/Graphics/build.sh
# Output: tests/modules-wip/Graphics/build/graphics_tests

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

if [ -z "${CXX:-}" ]; then
  if command -v clang++ >/dev/null 2>&1; then CXX=clang++; else CXX=g++; fi
fi
case "$CXX" in
  *clang*) COMPAT=0 ;;
  *)       COMPAT=1 ;;
esac

STD="-std=c++23"
FLAGS="-O2 -g -DRG_DEBUG -fno-omit-frame-pointer"
OUT="tests/modules-wip/Graphics/build"
mkdir -p "$OUT"

EXTRA=""
if [ "$COMPAT" = 1 ]; then
  EXTRA="-include tests/modules-wip/Kernel/compat/gcc.hpp"
fi

echo "[1/4] kernel library (modules-wip/Kernel/Kernel.cpp) with $CXX"
$CXX $STD $FLAGS $EXTRA -c modules-wip/Kernel/Kernel.cpp -o "$OUT/kernel.o"
ar rcs "$OUT/librg-wip-kernel.a" "$OUT/kernel.o"

echo "[2/4] test driver (tests/modules-wip/Graphics/main.cpp)"
$CXX $STD $FLAGS -DRG_WIP $EXTRA -I./ -c tests/modules-wip/Graphics/main.cpp -o "$OUT/graphics_tests.o"

echo "[3/4] link"
$CXX "$OUT/graphics_tests.o" -L"$OUT" -lrg-wip-kernel -o "$OUT/graphics_tests"

echo "[4/4] AVX variant (RG_MATH_AVX)"
if grep -qw avx /proc/cpuinfo 2>/dev/null; then
  $CXX $STD $FLAGS -DRG_WIP -DRG_MATH_AVX -mavx $EXTRA -I./ \
    -c tests/modules-wip/Graphics/main.cpp -o "$OUT/graphics_tests_avx.o"
  $CXX "$OUT/graphics_tests_avx.o" -L"$OUT" -lrg-wip-kernel -o "$OUT/graphics_tests_avx"
  echo "      built: $OUT/graphics_tests_avx"
else
  echo "      skipped: host CPU has no AVX"
fi

echo "done: $OUT/graphics_tests"
echo "Run: $OUT/graphics_tests            (all tests)"
echo "     $OUT/graphics_tests math_mat4  (one suite)"
echo "     $OUT/graphics_tests --list     (list cases)"