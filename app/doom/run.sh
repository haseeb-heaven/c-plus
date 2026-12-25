#!/bin/sh
# Build (if needed) and run the C+ DOOM port.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
BIN="$ROOT/build/app/doom"
if [ ! -x "$BIN" ]; then
    sh "$ROOT/app/build.sh"
fi
if [ ! -x "$BIN" ]; then
    echo "run.sh: $BIN was not built (SDL3 missing?)" >&2
    exit 1
fi
exec "$BIN" "$@"
