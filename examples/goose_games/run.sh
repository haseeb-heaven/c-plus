#!/bin/sh
# Build and run the exact Goose 3D game samples with the C+ compiler.
#
#   sh examples/goose_games/run.sh doom
#   sh examples/goose_games/run.sh minecraft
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
    doom)      SRC="$DIR/31_mini_doom.goose" ;;
    minecraft) SRC="$DIR/30_mini_minecraft.goose" ;;
    *) echo "usage: $0 [doom|minecraft]" >&2; exit 2 ;;
esac

[ -x "$C" ] || { echo "error: C+ compiler not found at $C" >&2; exit 1; }
[ -n "$GOOSE" ] && [ -x "$GOOSE" ] || {
    echo "error: goose not found (set GOOSE_BIN)" >&2
    exit 1
}
[ -f "$SRC" ] || { echo "error: missing $SRC" >&2; exit 1; }

echo "goose   $SRC -> $OUT/$NAME.c"
"$GOOSE" -o "$OUT/$NAME.c" "$SRC" --standalone || exit 1

# The Goose build knows the runtime object and the native gfx/audio link
# response file for this machine; reuse exactly those.
DRY=$("$GOOSE" build "$SRC" --dry-run 2>&1 | tail -1)
RUNTIME=$(printf '%s\n' "$DRY" | tr ' ' '\n' | grep 'goose_runtime\.o$' | tail -1)
RSP=$(printf '%s\n' "$DRY" | tr ' ' '\n' | grep '^@' | tail -1)
[ -n "$RUNTIME" ] && [ -f "$RUNTIME" ] || {
    echo "error: Goose runtime object not found; run 'goose build' once" >&2
    exit 1
}

echo "c+      $OUT/$NAME.c -> $OUT/$NAME"
if [ -n "$RSP" ]; then
    "$C" build "$OUT/$NAME.c" --legacy-c --sanitize=none -std=c11 -O2 \
        -o "$OUT/$NAME" -- "$RUNTIME" "$RSP" -lm -pthread || exit 1
else
    "$C" build "$OUT/$NAME.c" --legacy-c --sanitize=none -std=c11 -O2 \
        -o "$OUT/$NAME" -- "$RUNTIME" -lm -pthread || exit 1
fi

case "$NAME" in
    doom)      exec "$OUT/$NAME" --wad "$DIR/data/freedoom1-e1m1.wad" "$@" ;;
    minecraft) exec "$OUT/$NAME" --test --frames 30 "$@" ;;
esac
