#!/usr/bin/env bash
# Build the example mod shared library for examples/mod_loader.cpp.
# Usage: ./examples/mods/build.sh   (from anywhere; cd's to framework root)
# Output: examples/mods/libhello_mod.so

set -euo pipefail
cd "$(dirname "$0")/../.." # framework root

CXX="${CXX:-clang++}"
"$CXX" -std=c++23 -O2 -shared -fPIC examples/mods/hello_mod.cpp \
  -o examples/mods/libhello_mod.so
echo "built: examples/mods/libhello_mod.so"
echo "run:   ./mod_loader   (after building mod_loader.rgset)"