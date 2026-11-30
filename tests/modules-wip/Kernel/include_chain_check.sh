#!/usr/bin/env bash
# Regression probe (session bug, 2026-11-29): including <Rinegine/Kernel>
# together with the Graphics entry chain redefined rg_min/rg_max when the
# demo included both. The entries must be safe to combine in one TU.
# Compile-only; run from anywhere (the script cd's to the framework root).
#
# Usage: tests/modules-wip/Kernel/include_chain_check.sh
# Requires: clang++ (or CXX override), X11/GL/freetype headers.

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

CXX="${CXX:-clang++}"
OUT="tests/modules-wip/Kernel/build"
mkdir -p "$OUT"

cat > "$OUT/include_chain_probe.cpp" <<'EOF'
#define RG_WIP
#include <Rinegine/Kernel>
#include <Rinegine/WIP/Graphics>
#include <Rinegine/WIP/Sound>
// All entry chains in one TU: names and macros must not clash.
int include_chain_probe() {
  Rinegine::Kernel::String s = "ok";
  Rinegine::Graphics::WindowSettings ws;
  ws.name = s;
  Rinegine::Sound::AudioClip clip;
  clip.sample_rate = 48000;
  Rinegine::Sound::Mixer mixer;
  mixer.Init(clip.sample_rate, 256);
  return static_cast<int>(s.size());
}
EOF

echo "[1/1] compile Kernel+Graphics+Sound double-include probe with $CXX"
"$CXX" -std=c++23 -O2 -DRG_DEBUG \
  -I./ -Ivendor/include -I/usr/include/freetype2 \
  -c "$OUT/include_chain_probe.cpp" -o "$OUT/include_chain_probe.o"
echo "OK: Kernel + Graphics + Sound entries combine without redefinitions"