#!/bin/sh
# Build and run the C+ 3D games.
#
#   sh examples/games/run.sh minecraft
#   sh examples/games/run.sh doom
#   sh examples/games/run.sh minecraft --test --frames 30
#
# Sources live in examples/games/<name>/ as .cp files. Anything after the
# game name is passed to the game.
set -u
DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$DIR/../.." && pwd)
C=${CPLUS_BIN:-"$ROOT/build/c+"}
NAME=${1:-minecraft}
[ $# -gt 0 ] && shift
OUT="$DIR/out"
mkdir -p "$OUT"

case "$NAME" in
    minecraft) SRC="$DIR/minecraft/minecraft.cp"; BIN=cplus_minecraft ;;
    doom)      SRC="$DIR/doom/doom.cp";            BIN=cplus_doom ;;
    *) echo "usage: $0 [minecraft|doom]" >&2; exit 2 ;;
esac

[ -x "$C" ] || { echo "error: C+ compiler not found at $C" >&2; exit 1; }
[ -f "$SRC" ] || { echo "error: missing $SRC" >&2; exit 1; }

# The Goose runtime and native gfx/audio link files are produced once by
# `goose build`; reuse exactly those instead of inventing a link line.
GOOSE_HOME=${GOOSE_HOME:-"$HOME/.goose"}
RUNTIME=$(ls "$GOOSE_HOME"/build/runtime/*/*/goose_runtime.o 2>/dev/null | tail -1)
RSP=$(ls "$GOOSE_HOME"/build/pkg/github.com/aardappel/goose_gfx/*/*/link-cc.rsp 2>/dev/null | tail -1)
[ -n "$RUNTIME" ] && [ -f "$RUNTIME" ] || {
    echo "error: Goose runtime not found under $GOOSE_HOME" >&2
    exit 1
}

echo "c+      $SRC -> $OUT/$BIN"
if [ -n "$RSP" ]; then
    "$C" build "$SRC" --legacy-c --sanitize=none -std=c11 -O2 \
        -o "$OUT/$BIN" -- "$RUNTIME"  "@$RSP" -lm -pthread \
        -Wno-unused-command-line-argument || exit 1
else
    "$C" build "$SRC" --legacy-c --sanitize=none -std=c11 -O2 \
        -o "$OUT/$BIN" -- "$RUNTIME" -lm -pthread \
        -Wno-unused-command-line-argument || exit 1
fi

cd "$OUT" || exit 2
case "$NAME" in
    doom)      exec "$OUT/$BIN" --wad "$DIR/doom/data/freedoom1-e1m1.wad" "$@" ;;
    minecraft) exec "$OUT/$BIN" "$@" ;;
esac
