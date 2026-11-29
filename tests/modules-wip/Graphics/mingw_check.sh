#!/usr/bin/env bash
# Cross-compile check: the WIP Graphics module (with the real Direct3D 11
# backend) must compile for Windows via MinGW. Runtime verification of
# DirectX requires Windows (or DXVK) — out of scope on this Linux host.
#
# Usage: tests/modules-wip/Graphics/mingw_check.sh
# Requires: mingw-w64-gcc; freetype headers (system Linux headers are used
# for the compile-only check; mingw-w64-freetype2 is in AUR).

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

CXX=x86_64-w64-mingw32-g++
if ! command -v "$CXX" >/dev/null 2>&1; then
  echo "mingw_check: $CXX not found (pacman -S mingw-w64-gcc)" >&2
  exit 2
fi

OUT="tests/modules-wip/Graphics/build"
mkdir -p "$OUT"

echo "[1/2] compile Graphics.cpp for Win32 (D3D11 path)"
"$CXX" -std=c++23 -O2 -DRG_DEBUG \
  -include tests/modules-wip/Kernel/compat/gcc.hpp \
  -I./ -Ivendor/include -I/usr/include/freetype2 \
  -c modules-wip/Graphics/Graphics.cpp -o "$OUT/graphics_win.o"

echo "[2/2] verify D3D11 symbols present"
if x86_64-w64-mingw32-nm "$OUT/graphics_win.o" 2>/dev/null | grep "D3D11CreateDevice" >/dev/null; then
  echo "OK: D3D11 backend compiled into graphics_win.o"
else
  echo "FAIL: D3D11 symbols missing" >&2
  exit 1
fi