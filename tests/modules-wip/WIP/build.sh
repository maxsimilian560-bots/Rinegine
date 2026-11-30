#!/usr/bin/env bash
# Build the WIP sandbox tests (V1/V2 allocator+array, stream).
# clang++ by default; GCC fallback via the Kernel compat shim.
# Run from the framework root (the script cd's there).
#
# Usage: tests/modules-wip/WIP/build.sh
# Run:   tests/modules-wip/WIP/run_tests.sh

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
OUT="tests/modules-wip/WIP/build"
mkdir -p "$OUT"

EXTRA=""
if [ "$COMPAT" = 1 ]; then
  EXTRA="-include tests/modules-wip/Kernel/compat/gcc.hpp"
fi

echo "[1/3] kernel library (modules-wip/Kernel/Kernel.cpp) with $CXX"
$CXX $STD $FLAGS $EXTRA -c modules-wip/Kernel/Kernel.cpp -o "$OUT/kernel.o"
ar rcs "$OUT/librg-wip-kernel.a" "$OUT/kernel.o"

echo "[2/3] test driver (tests/modules-wip/WIP/main.cpp)"
$CXX $STD $FLAGS -DRG_WIP -I./ $EXTRA -c tests/modules-wip/WIP/main.cpp -o "$OUT/wip_tests.o"

echo "[3/3] link"
$CXX "$OUT/wip_tests.o" -L"$OUT" -lrg-wip-kernel -lpthread -o "$OUT/wip_tests"

echo "done: $OUT/wip_tests"
echo "Run: tests/modules-wip/WIP/run_tests.sh"