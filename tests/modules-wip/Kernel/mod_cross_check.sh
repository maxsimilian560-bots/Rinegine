#!/usr/bin/env bash
# Cross-compile checks for the Kernel mod system (include/mod.hpp):
#   1. MinGW  — the Win32 LoadLibraryA/GetProcAddress/FreeLibrary path
#   2. NDK    — the Android dlopen/dlsym/dlclose path (when an NDK exists)
# Runtime verification of DLL loading requires Windows; Android runtime
# requires a device/emulator. Linux .so loading is covered by kernel_tests
# (mods suite).
#
# Usage: tests/modules-wip/Kernel/mod_cross_check.sh [ndk-path]
# Requires: mingw-w64-gcc; optional Android NDK (default /opt/android-ndk).

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

OUT="tests/modules-wip/Kernel/build"
mkdir -p "$OUT"

cat > "$OUT/mod_probe.cpp" <<'EOF'
// Compile-only probe of the mod system's platform paths.
#define RG_WIP
#include <Rinegine/Kernel>
namespace K = Rinegine::Kernel;
void mod_probe() {
  K::Mod m;
  m.load(K::String("mods/hello.dll"));
  m.symbol("rg_mod_init");
  m.unload();
  K::ModManager mgr;
  mgr.load_config(K::String("mods.ini"));
  mgr.unload_all();
}
EOF

CXX=x86_64-w64-mingw32-g++
if ! command -v "$CXX" >/dev/null 2>&1; then
  echo "mod_cross_check: $CXX not found (pacman -S mingw-w64-gcc)" >&2
  exit 2
fi

echo "[1/2] compile mod probe for Win32 (LoadLibrary path)"
"$CXX" -std=c++23 -O2 -DRG_DEBUG \
  -include tests/modules-wip/Kernel/compat/gcc.hpp \
  -I./ -c "$OUT/mod_probe.cpp" -o "$OUT/mod_probe_win.o"
if x86_64-w64-mingw32-nm "$OUT/mod_probe_win.o" 2>/dev/null | grep "LoadLibraryA" >/dev/null; then
  echo "OK: Win32 DLL path compiled (LoadLibraryA present)"
else
  echo "FAIL: LoadLibraryA symbols missing" >&2
  exit 1
fi

NDK="${1:-/opt/android-ndk}"
NCXX="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/clang++"
if [ -x "$NCXX" ]; then
  echo "[2/2] compile mod probe for Android (dlopen path)"
  "$NCXX" --target=aarch64-linux-android21 -std=c++23 -O2 -DRG_DEBUG \
    -I./ -c "$OUT/mod_probe.cpp" -o "$OUT/mod_probe_android.o"
  if "$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-nm" "$OUT/mod_probe_android.o" 2>/dev/null | grep "dlopen" >/dev/null; then
    echo "OK: Android .so path compiled (dlopen present)"
  else
    echo "FAIL: dlopen symbols missing" >&2
    exit 1
  fi
else
  echo "[2/2] SKIP: NDK not found at $NDK (Android path shares the Linux dlopen code)"
fi