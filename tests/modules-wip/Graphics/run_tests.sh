#!/usr/bin/env bash
# Run the WIP Graphics tests under a private Xvfb display (headless GL via
# Mesa llvmpipe). Builds first if the binary is missing.
#
# Usage: tests/modules-wip/Graphics/run_tests.sh [suite|suite.case ...]

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

BIN="tests/modules-wip/Graphics/build/graphics_tests"
if [ ! -x "$BIN" ]; then
  tests/modules-wip/Graphics/build.sh
fi

# Выбрать свободный номер дисплея.
DISPLAY_NUM=""
for n in 97 98 99 100 101 102; do
  if ! DISPLAY=:$n xdpyinfo >/dev/null 2>&1; then DISPLAY_NUM=:$n; break; fi
done
if [ -z "$DISPLAY_NUM" ]; then
  echo "run_tests.sh: no free display number in :97..:102" >&2
  exit 2
fi

Xvfb "$DISPLAY_NUM" -screen 0 1280x1024x24 -nolisten tcp >/dev/null 2>&1 &
XVFB_PID=$!
trap 'kill "$XVFB_PID" 2>/dev/null || true' EXIT

# Дождаться готовности X-сервера (до 10 секунд).
READY=0
for _ in $(seq 1 100); do
  if DISPLAY="$DISPLAY_NUM" xdpyinfo >/dev/null 2>&1; then READY=1; break; fi
  sleep 0.1
done
if [ "$READY" != 1 ]; then
  echo "run_tests.sh: Xvfb did not become ready on $DISPLAY_NUM" >&2
  exit 2
fi

export DISPLAY="$DISPLAY_NUM"
export LIBGL_ALWAYS_SOFTWARE=1

RC=0
"$BIN" "$@" || RC=$?

if [ -x "${BIN}_avx" ]; then
  echo "=== AVX variant ==="
  "${BIN}_avx" "$@" || RC=$?
fi

exit $RC