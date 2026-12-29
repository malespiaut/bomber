#!/bin/sh
# Runs the tests under Wine on a display of their own.
# Usage: tools/test-wine.sh BUILD_FOLDER [ctest options]
set -eu

if [ "${1:-}" != --inside ]; then
	# One run at a time: two displays at once make windows fail in Wine.
	exec flock -o "${XDG_RUNTIME_DIR:-/tmp}/bomber-wine.lock" xvfb-run -a "$0" --inside "$@"
fi
shift
build=${1:?usage: tools/test-wine.sh BUILD_FOLDER [ctest options]}
shift

# The first program to open a window starts the desktop of Wine, which then
# holds the output of that program: ctest would wait for it until the end.
# A window that stays open takes that place.
wineboot >/dev/null 2>&1
wine notepad >/dev/null 2>&1 &
window=$!
trap 'kill "$window" 2>/dev/null || true' EXIT
sleep 5

rm -rf "$build"/tests/*.tmp
ctest --test-dir "$build" -j"$(nproc)" --output-on-failure "$@"
