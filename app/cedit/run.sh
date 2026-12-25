#!/bin/sh
# Build cedit if needed and launch the editor.
#   sh app/cedit/run.sh [file.md]
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd)
CPLUS=${CPLUS:-"$ROOT/build/c+"}
BIN="$ROOT/build/app/cedit"
if [ ! -x "$CPLUS" ]; then
    echo "run.sh: C+ compiler not found at $CPLUS (build it first)" >&2
    exit 1
fi
if [ ! -x "$BIN" ] || [ "$HERE/cedit.cp" -nt "$BIN" ]; then
    mkdir -p "$ROOT/build/app"
    # shellcheck disable=SC2086
    nice -n 10 "$CPLUS" "$HERE/cedit.cp" --release --default --no-werror \
        --sanitize=none -I"$ROOT" $(pkg-config --cflags sdl3) \
        -o "$BIN" -- $(pkg-config --libs sdl3) \
        -Wno-unused-command-line-argument
fi
exec "$BIN" "$@"
