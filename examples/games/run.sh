#!/bin/sh
# Build and run the C+ 3D games in Modern C+ (Safe mode).
#
#   sh examples/games/run.sh minecraft
#   sh examples/games/run.sh doom
#   sh examples/games/run.sh minecraft --proof   # extra args go to the game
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

. "$ROOT/examples/raylib_demos/raylib_env.sh"
raylib_setup "$ROOT" "$OUT" || exit 2

echo "c+      $SRC -> $OUT/$BIN"
"$C" build "$SRC" --default --no-werror --sanitize=none \
    -I"$ROOT" -I"$RL/include" -o "$OUT/$BIN" -- $RAYLIB_LIBS || exit 1

cd "$OUT" || exit 2
exec "$OUT/$BIN" "$@"
