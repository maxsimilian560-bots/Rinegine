#!/usr/bin/env bash
# Run the WIP sandbox tests. No display/device needed.
# Usage: tests/modules-wip/WIP/run_tests.sh [suite|suite.case ...]

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

BIN="tests/modules-wip/WIP/build/wip_tests"
if [ ! -x "$BIN" ]; then
  tests/modules-wip/WIP/build.sh
fi
exec "$BIN" "$@"