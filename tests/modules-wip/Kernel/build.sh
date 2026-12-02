#!/usr/bin/env bash
# Build the WIP Kernel tool tests.
#
# Compiler selection: clang++ by default (the framework's native compiler,
# see linux-wkernel.rgset); GCC is supported as a fallback. Override with
# CXX=... if needed. Run from the framework root (the script cd's there).
#
# GCC needs two compatibility mechanisms (compat/), applied automatically:
#   1. __is_integral builtin            -> compat/gcc.hpp (force-included)
#   2. __asm__ symbol label with ANSI   -> compat/sanitize_asm.py rewrites
#      escapes in interPoint.hpp           the symbol in generated .s files
# clang needs neither.
#
# Usage: tests/modules-wip/Kernel/build.sh
# Output: tests/modules-wip/Kernel/build/kernel_tests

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
OUT="tests/modules-wip/Kernel/build"
mkdir -p "$OUT"

EXTRA=""
if [ "$COMPAT" = 1 ]; then
  EXTRA="-include tests/modules-wip/Kernel/compat/gcc.hpp"
fi

sanitize() {
  if [ "$COMPAT" = 1 ]; then
    python3 tests/modules-wip/Kernel/compat/sanitize_asm.py "$1"
  fi
}

echo "[1/5] kernel library (modules-wip/Kernel/Kernel.cpp) with $CXX"
if [ "$COMPAT" = 1 ]; then
  # GCC: -S + sanitize (GNU as не принимает ANSI-escape в asm-метках LinkTest)
  $CXX $STD $FLAGS $EXTRA -I./ -S modules-wip/Kernel/Kernel.cpp -o "$OUT/kernel.s"
  sanitize "$OUT/kernel.s"
  $CXX -c "$OUT/kernel.s" -o "$OUT/kernel.o"
else
  # clang: прямой -c (интегрированный ассемблер принимает декоративные
  # asm-метки). Единый путь с Graphics/Sound/Entity и rgctl — иначе
  # LinkTest-символы -S и -c различаются и линковка примеров падает.
  $CXX $STD $FLAGS $EXTRA -I./ -c modules-wip/Kernel/Kernel.cpp -o "$OUT/kernel.o"
fi
ar rcs "$OUT/librg-wip-kernel.a" "$OUT/kernel.o"

echo "[2/5] test driver (tests/modules-wip/Kernel/main.cpp)"
if [ "$COMPAT" = 1 ]; then
  $CXX $STD $FLAGS -DRG_WIP $EXTRA -I./ -S tests/modules-wip/Kernel/main.cpp -o "$OUT/kernel_tests.s"
  sanitize "$OUT/kernel_tests.s"
  echo "[3/5] link"
  $CXX "$OUT/kernel_tests.s" -L"$OUT" -lrg-wip-kernel -ldl -o "$OUT/kernel_tests"
else
  $CXX $STD $FLAGS -DRG_WIP $EXTRA -I./ -c tests/modules-wip/Kernel/main.cpp -o "$OUT/kernel_tests.o"
  echo "[3/5] link"
  $CXX "$OUT/kernel_tests.o" -L"$OUT" -lrg-wip-kernel -ldl -o "$OUT/kernel_tests"
fi

echo "[4/5] example mod shared library (examples/mods/hello_mod.cpp)"
$CXX $STD -O2 -I./ -shared -fPIC examples/mods/hello_mod.cpp -o "$OUT/libhello_mod.so"

echo "[5/5] done: $OUT/kernel_tests"
echo "Run: $OUT/kernel_tests            (all tests)"
echo "     $OUT/kernel_tests array      (one suite)"
echo "     $OUT/kernel_tests --list     (list cases)"
