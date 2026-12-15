#!/bin/sh
# Build and run the C+ 3D games with the C+ compiler.
#
#   sh examples/cplus_3d_games/run.sh doom
#   sh examples/cplus_3d_games/run.sh minecraft
#
# Extra arguments go to the game, e.g. --test --frames 30 for a bounded run.
#
# Pipeline (automated, no invented code or assets):
#   1. goose -o <file>.c          Goose compiles its own sample to C
#   2. c+ build <file>.c --legacy-c ...   C+ compiles that C and links the
#      Goose runtime + native gfx/audio libraries
#
# Requires `goose` (https://github.com/aardappel/goose) on PATH, or
# GOOSE_BIN=/path/to/goose.  CPLUS_BIN overrides the C+ compiler.
set -u
DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$DIR/../.." && pwd)
C=${CPLUS_BIN:-"$ROOT/build/c+"}
GOOSE=${GOOSE_BIN:-$(command -v goose 2>/dev/null || true)}
NAME=${1:-doom}
[ $# -gt 0 ] && shift
OUT="$DIR/out"
mkdir -p "$OUT"

case "$NAME" in
    doom)      SRC="$DIR/31_mini_doom.goose";      BIN=cplus_doom ;;
    minecraft) SRC="$DIR/30_mini_minecraft.goose"; BIN=cplus_minecraft ;;
    *) echo "usage: $0 [doom|minecraft]" >&2; exit 2 ;;
esac

[ -x "$C" ] || { echo "error: C+ compiler not found at $C" >&2; exit 1; }
[ -n "$GOOSE" ] && [ -x "$GOOSE" ] || {
    echo "error: goose not found (set GOOSE_BIN)" >&2
    exit 1
}
[ -f "$SRC" ] || { echo "error: missing $SRC" >&2; exit 1; }

echo "goose   $SRC -> $OUT/$BIN.c"
"$GOOSE" -o "$OUT/$BIN.c" "$SRC" --standalone || exit 1

# The Goose build knows the runtime object and the native gfx/audio link
# response file for this machine; reuse exactly those.
DRY=$("$GOOSE" build "$SRC" --dry-run 2>&1 | tail -1)
RUNTIME=$(printf '%s\n' "$DRY" | tr ' ' '\n' | grep 'goose_runtime\.o$' | tail -1)
RSP=$(printf '%s\n' "$DRY" | tr ' ' '\n' | grep '^@' | tail -1)
[ -n "$RUNTIME" ] && [ -f "$RUNTIME" ] || {
    echo "error: Goose runtime object not found; run 'goose build' once" >&2
    exit 1
}

echo "c+      $OUT/$BIN.c -> $OUT/$BIN"
if [ -n "$RSP" ]; then
    "$C" build "$OUT/$BIN.c" --legacy-c --sanitize=none -std=c11 -O2 \
        -o "$OUT/$BIN" -- "$RUNTIME" "$RSP" -lm -pthread -Wno-unused-command-line-argument || exit 1
else
    "$C" build "$OUT/$BIN.c" --legacy-c --sanitize=none -std=c11 -O2 \
        -o "$OUT/$BIN" -- "$RUNTIME" -lm -pthread -Wno-unused-command-line-argument || exit 1
fi

case "$NAME" in
    doom)      exec "$OUT/$BIN" --wad "$DIR/data/freedoom1-e1m1.wad" "$@" ;;
    minecraft) exec "$OUT/$BIN" "$@" ;;
esac
