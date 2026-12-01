#!/usr/bin/env bash
# Cross-compile check: the WIP Entity module for Windows via MinGW.
# Entity — интегратор Graphics+Sound (header-only); Entity.cpp — unity-TU.
# Compile-only (рантайм требует Windows). Graphics/Sound бэкенды на Win32
# компилируются (WGL/VK-win32/D3D11), Entity использует их высокий уровень.
#
# Usage: tests/modules-wip/Entity/mingw_check.sh
# Requires: mingw-w64-gcc; freetype + vulkan-headers + shaderc (host).

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

CXX=x86_64-w64-mingw32-g++
if ! command -v "$CXX" >/dev/null 2>&1; then
  echo "mingw_check: $CXX not found (pacman -S mingw-w64-gcc)" >&2
  exit 2
fi

OUT="tests/modules-wip/Entity/build"
mkdir -p "$OUT"

echo "[1/2] compile Entity.cpp for Win32 (MinGW)"
"$CXX" -std=c++23 -O1 -DRG_DEBUG \
  -include tests/modules-wip/Kernel/compat/gcc.hpp \
  -I./ -Ivendor/include -I/usr/include/freetype2 -idirafter /usr/include \
  -c modules-wip/Entity/Entity.cpp -o "$OUT/entity_win.o"

echo "[2/2] verify Entity symbols present"
NM=x86_64-w64-mingw32-nm
if "$NM" "$OUT/entity_win.o" 2>/dev/null | grep "Rinegine" >/dev/null 2>&1; then
  echo "  OK: Entity symbols present"
else
  echo "  FAIL: no Entity symbols" >&2
  exit 1
fi
echo "OK: Entity.cpp compiles for Win32 (MinGW)"