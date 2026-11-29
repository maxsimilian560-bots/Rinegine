#!/usr/bin/env bash
# Run the WIP Graphics tests under a private Xvfb display (headless GL via
# Mesa llvmpipe) and a private headless weston (Wayland platform tests).
# Builds first if the binary is missing.
#
# Usage: tests/modules-wip/Graphics/run_tests.sh [suite|suite.case ...]

set -euo pipefail
cd "$(dirname "$0")/../../.." # framework root

BIN="tests/modules-wip/Graphics/build/graphics_tests"
if [ ! -x "$BIN" ]; then
  tests/modules-wip/Graphics/build.sh
fi

# --- Xvfb (X11 + GL/Vulkan тесты) ---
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
trap 'kill "$XVFB_PID" 2>/dev/null || true; kill "${WESTON_PID:-}" 2>/dev/null || true' EXIT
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

# --- weston headless (Wayland тесты) ---
WESTON_PID=""
if command -v weston >/dev/null 2>&1; then
  if [ -z "${XDG_RUNTIME_DIR:-}" ]; then
    XDG_RUNTIME_DIR="/tmp/rg-runtime-$$"
    mkdir -p "$XDG_RUNTIME_DIR"
    chmod 700 "$XDG_RUNTIME_DIR"
    export XDG_RUNTIME_DIR
  fi
  WL_SOCK="rg-wl-$$"
  weston --backend=headless-backend.so --socket="$WL_SOCK" \
    --width=1280 --height=1024 >/dev/null 2>&1 &
  WESTON_PID=$!
  for _ in $(seq 1 100); do
    [ -S "$XDG_RUNTIME_DIR/$WL_SOCK" ] && break
    sleep 0.1
  done
  if [ -S "$XDG_RUNTIME_DIR/$WL_SOCK" ]; then
    export WAYLAND_DISPLAY="$WL_SOCK"
  else
    echo "run_tests.sh: weston socket not ready (wayland tests will fail)" >&2
  fi
else
  echo "run_tests.sh: weston not installed (wayland tests will fail)" >&2
fi

RC=0
"$BIN" "$@" || RC=$?

if [ -x "${BIN}_avx" ]; then
  echo "=== AVX variant ==="
  "${BIN}_avx" "$@" || RC=$?
fi

exit $RC