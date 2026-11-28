#!/usr/bin/env bash
# Build the WIP Kernel tool tests with GCC.
#
# The framework targets clang (linux-wkernel.rgset). Two clang-isms are
# handled here without touching framework sources:
#   1. __is_integral builtin            -> compat/gcc.hpp (force-included)
#   2. __asm__ symbol label with ANSI   -> compat/sanitize_asm.py rewrites
#      escapes in interPoint.hpp           the symbol in generated .s files
#
# Usage: tests/modules-wip/Kernel/build.sh   (from anywhere)
# Output: tests/modules-wip/Kernel/build/kernel_tests

set -euo pipefail
cd "$(dirname "$0")/../../.." # repository root

CXX="${CXX:-g++}"
STD="-std=c++23"
FLAGS="-O2 -g -DRG_DEBUG -fno-omit-frame-pointer"
SHIM="-include tests/modules-wip/Kernel/compat/gcc.hpp"
SAN="tests/modules-wip/Kernel/compat/sanitize_asm.py"
OUT="tests/modules-wip/Kernel/build"

mkdir -p "$OUT"

echo "[1/4] kernel library (modules-wip/Kernel/Kernel.cpp)"
$CXX $STD $FLAGS $SHIM -S modules-wip/Kernel/Kernel.cpp -o "$OUT/kernel.s"
python3 "$SAN" "$OUT/kernel.s"
$CXX -c "$OUT/kernel.s" -o "$OUT/kernel.o"
ar rcs "$OUT/librg-wip-kernel.a" "$OUT/kernel.o"

echo "[2/4] test driver (tests/modules-wip/Kernel/main.cpp)"
$CXX $STD $FLAGS -DRG_WIP $SHIM -I./ -S tests/modules-wip/Kernel/main.cpp -o "$OUT/kernel_tests.s"
python3 "$SAN" "$OUT/kernel_tests.s"

echo "[3/4] link"
$CXX "$OUT/kernel_tests.s" -L"$OUT" -lrg-wip-kernel -o "$OUT/kernel_tests"

echo "[4/4] done: $OUT/kernel_tests"
echo "Run: $OUT/kernel_tests            (all tests)"
echo "     $OUT/kernel_tests array      (one suite)"
echo "     $OUT/kernel_tests --list     (list cases)"
