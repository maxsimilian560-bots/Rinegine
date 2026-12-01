#!/usr/bin/env bash
# Run the WIP Entity tests. Data-model tests (transform/collision/components/
# world/material/player) not require a GPU/backend, so no Xvfb needed.
# Builds first if the binary is missing.
#
# Usage: tests/modules-wip/Entity/run_tests.sh [suite|suite.case ...]

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

BIN="tests/modules-wip/Entity/build/entity_tests"
if [ ! -x "$BIN" ]; then
  bash tests/modules-wip/Entity/build.sh
fi

"$BIN" "$@"