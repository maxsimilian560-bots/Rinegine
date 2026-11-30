#!/usr/bin/env bash
# Cross-compile check: the WIP Sound module (with the real WASAPI backend)
# must compile for Windows via MinGW. Runtime verification of WASAPI
# requires Windows — out of scope on this Linux host (same pattern as
# the Graphics D3D11 check).
#
# Usage: tests/modules-wip/Sound/mingw_check.sh
# Requires: mingw-w64-gcc.

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

CXX=x86_64-w64-mingw32-g++
if ! command -v "$CXX" >/dev/null 2>&1; then
  echo "mingw_check: $CXX not found (pacman -S mingw-w64-gcc)" >&2
  exit 2
fi

OUT="tests/modules-wip/Sound/build"
mkdir -p "$OUT"

echo "[1/2] compile Sound.cpp for Win32 (WASAPI path)"
"$CXX" -std=c++23 -O2 -DRG_DEBUG \
  -include tests/modules-wip/Kernel/compat/gcc.hpp \
  -I./ -Ivendor/include \
  -c modules-wip/Sound/Sound.cpp -o "$OUT/sound_win.o"

echo "[2/2] verify WASAPI symbols present"
if x86_64-w64-mingw32-nm "$OUT/sound_win.o" 2>/dev/null | grep "IAudioClient" >/dev/null; then
  echo "OK: WASAPI backend compiled into sound_win.o"
else
  echo "FAIL: WASAPI symbols missing" >&2
  exit 1
fi