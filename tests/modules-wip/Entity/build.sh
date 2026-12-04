#!/usr/bin/env bash
# Build the WIP Entity module tests.
#
# Entity — интегратор Graphics+Sound (header-only). Тест-драйвер линкует
# библиотеки Kernel+Graphics+Sound+Entity. Сборка через -S (link-check
# interPoint требует одинакового пути компиляции TU и библиотеки).
#
# Usage: tests/modules-wip/Entity/build.sh   (from framework root)
# Env:   CXX=<compiler> (default clang++), RG_CLEAN=1 (rebuild deps)

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

# stb — git-сабмодуль (нужен Graphics): в свежем клоне пуст.
if [ ! -f vendor/include/stb/stb_image.h ]; then
  echo "build.sh: сабмодуль stb не инициализирован — выполните:" >&2
  echo "  git submodule update --init vendor/include/stb" >&2
  exit 2
fi

if [ -z "${CXX:-}" ]; then
  if command -v clang++ >/dev/null 2>&1; then CXX=clang++; else CXX=g++; fi
fi
case "$CXX" in *clang*) COMPAT=0 ;; *) COMPAT=1 ;; esac

STD="-std=c++23"
FLAGS="-O2 -g -DRG_DEBUG -fno-omit-frame-pointer"
GINC="-I./ -Ivendor/include -I/usr/include/freetype2"
OUT="tests/modules-wip/Entity/build"
mkdir -p "$OUT"
EXTRA=""
[ "$COMPAT" = 1 ] && EXTRA="-include tests/modules-wip/Kernel/compat/gcc.hpp"

KLIB="tests/modules-wip/Kernel/build/librg-wip-kernel.a"
GLIB="tests/modules-wip/Graphics/build/librg-wip-graphics.a"
SLIB="tests/modules-wip/Sound/build/librg-wip-sound.a"

# Зависимости: собираем недостающие библиотеки их скриптами.
if [ "${RG_CLEAN:-0}" = 1 ] || [ ! -f "$KLIB" ]; then
  echo "[deps] Kernel"; bash tests/modules-wip/Kernel/build.sh >/dev/null
fi
if [ "${RG_CLEAN:-0}" = 1 ] || [ ! -f "$GLIB" ]; then
  echo "[deps] Graphics"; bash tests/modules-wip/Graphics/build.sh >/dev/null
fi
if [ "${RG_CLEAN:-0}" = 1 ] || [ ! -f "$SLIB" ]; then
  echo "[deps] Sound"; bash tests/modules-wip/Sound/build.sh >/dev/null
fi

echo "[1/3] Entity library (modules-wip/Entity/Entity.cpp) via -S"
$CXX $STD $FLAGS $GINC $EXTRA -S modules-wip/Entity/Entity.cpp -o "$OUT/entity.s"
$CXX -c "$OUT/entity.s" -o "$OUT/entity.o"
ar rcs "$OUT/librg-wip-entity.a" "$OUT/entity.o"

echo "[2/3] test driver (tests/modules-wip/Entity/main.cpp)"
$CXX $STD $FLAGS -DRG_WIP $GINC $EXTRA -c tests/modules-wip/Entity/main.cpp -o "$OUT/entity_tests.o"

echo "[3/3] link"
$CXX "$OUT/entity_tests.o" \
  -L"$OUT" -lrg-wip-entity \
  -Ltests/modules-wip/Graphics/build -lrg-wip-graphics \
  -Ltests/modules-wip/Sound/build -lrg-wip-sound \
  -Ltests/modules-wip/Kernel/build -lrg-wip-kernel \
  -lfreetype -lGL -lX11 -lvulkan -lshaderc_shared -lwayland-client -lxkbcommon \
  -lasound -lpthread -ldl -o "$OUT/entity_tests"

echo "done: $OUT/entity_tests"
echo "Run: tests/modules-wip/Entity/run_tests.sh"