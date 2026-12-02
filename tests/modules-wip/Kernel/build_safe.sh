#!/usr/bin/env bash
# Build the WIP Kernel tests in SAFE allocator mode (-DRG_ALLOCATOR_SAFE).
#
# Mirrors build.sh but defines RG_ALLOCATOR_SAFE for every TU, so the
# Allocator uses head+tail canaries and the allocator_safe.* cases compile.
# Run from the framework root (the script cd's there).
#
# Usage: tests/modules-wip/Kernel/build_safe.sh
# Output: tests/modules-wip/Kernel/build-safe/kernel_tests_safe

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
FLAGS="-O2 -g -DRG_DEBUG -DRG_ALLOCATOR_SAFE -fno-omit-frame-pointer"
OUT="tests/modules-wip/Kernel/build-safe"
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

echo "[1/3] kernel library (SAFE) with $CXX"
$CXX $STD $FLAGS $EXTRA -I./ -S modules-wip/Kernel/Kernel.cpp -o "$OUT/kernel.s"
sanitize "$OUT/kernel.s"
$CXX -c "$OUT/kernel.s" -o "$OUT/kernel.o"
ar rcs "$OUT/librg-wip-kernel.a" "$OUT/kernel.o"

echo "[2/3] test driver (SAFE)"
$CXX $STD $FLAGS -DRG_WIP $EXTRA -I./ -S tests/modules-wip/Kernel/main.cpp -o "$OUT/kernel_tests.s"
sanitize "$OUT/kernel_tests.s"

echo "[3/3] link"
$CXX "$OUT/kernel_tests.s" -L"$OUT" -lrg-wip-kernel -ldl -o "$OUT/kernel_tests_safe"

echo "done: $OUT/kernel_tests_safe"
echo "Run: $OUT/kernel_tests_safe"