#!/usr/bin/env bash
# Build the WIP Sound module tests.
#
# Compiler selection: clang++ by default (the framework's native compiler);
# GCC is supported as a fallback (compat shim from the Kernel tests).
# Run from the framework root (the script cd's there).
#
# Builds: kernel library, sound library (unity TU, stb_vorbis inside),
# test driver. Links -lasound when alsa-lib is present (otherwise the
# ALSA backend is compiled as a stub and integration tests report SKIP).
#
# Usage: tests/modules-wip/Sound/build.sh
# Run:   tests/modules-wip/Sound/run_tests.sh

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

# stb (stb_vorbis) — git-сабмодуль: в свежем клоне пуст.
if [ ! -f vendor/include/stb/stb_vorbis.c ]; then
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
SINC="-I./ -Ivendor/include"
OUT="tests/modules-wip/Sound/build"
mkdir -p "$OUT"

EXTRA=""
if [ "$COMPAT" = 1 ]; then
  EXTRA="-include tests/modules-wip/Kernel/compat/gcc.hpp"
fi

ALSA_FLAGS=""
if pkg-config --exists alsa 2>/dev/null; then
  ALSA_FLAGS="-lasound"
  echo "      alsa-lib found: real ALSA backend"
else
  echo "      alsa-lib missing: ALSA stub (pacman -S alsa-lib for integration)"
fi

echo "[1/4] kernel library (modules-wip/Kernel/Kernel.cpp) with $CXX"
$CXX $STD $FLAGS $EXTRA -I./ -c modules-wip/Kernel/Kernel.cpp -o "$OUT/kernel.o"
ar rcs "$OUT/librg-wip-kernel.a" "$OUT/kernel.o"

echo "[2/4] sound library (modules-wip/Sound/Sound.cpp)"
$CXX $STD $FLAGS $SINC $EXTRA -c modules-wip/Sound/Sound.cpp -o "$OUT/sound.o"
ar rcs "$OUT/librg-wip-sound.a" "$OUT/sound.o"

echo "[3/4] test driver (tests/modules-wip/Sound/main.cpp)"
$CXX $STD $FLAGS -DRG_WIP $SINC $EXTRA -c tests/modules-wip/Sound/main.cpp -o "$OUT/sound_tests.o"

echo "[4/4] link"
$CXX "$OUT/sound_tests.o" -L"$OUT" -lrg-wip-sound -lrg-wip-kernel \
  $ALSA_FLAGS -lpthread -o "$OUT/sound_tests"

echo "done: $OUT/sound_tests"
echo "Run: tests/modules-wip/Sound/run_tests.sh"