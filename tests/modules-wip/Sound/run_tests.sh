#!/usr/bin/env bash
# Run the WIP Sound tests. No display/sound card needed: DSP/mixer tests
# are offline; ALSA integration uses the "null" device (headless).
# Builds first if the binary is missing.
#
# Usage: tests/modules-wip/Sound/run_tests.sh [suite|suite.case ...]

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

BIN="tests/modules-wip/Sound/build/sound_tests"
if [ ! -x "$BIN" ]; then
  tests/modules-wip/Sound/build.sh
fi

exec "$BIN" "$@"