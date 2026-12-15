#!/bin/sh
# Build and run the C+ games in Modern C+ (Safe mode).
#
#   sh examples/games/run.sh pacman
set -u
DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$DIR/../.." && pwd)
C=${CPLUS_BIN:-"$ROOT/build/c+"}
NAME=${1:-pacman}
[ $# -gt 0 ] && shift
OUT="$DIR/out"
mkdir -p "$OUT"

case "$NAME" in
    pacman) SRC="$DIR/pacman/pacman.cp"; BIN=cplus_pacman ;;
    *) echo "usage: $0 [pacman]" >&2; exit 2 ;;
esac

[ -x "$C" ] || { echo "error: C+ compiler not found at $C" >&2; exit 1; }
[ -f "$SRC" ] || { echo "error: missing $SRC" >&2; exit 1; }

echo "c+      $SRC -> $OUT/pacman.o"
"$C" build "$SRC" --default --sanitize=none -std=c99 -I"$DIR/pacman" \
    -c -o "$OUT/pacman.o" || exit 1

echo "clang    sokol.c -> $OUT/sokol.o"
clang -x objective-c -c "$DIR/pacman/sokol.c" -o "$OUT/sokol.o" \
    -I"$DIR/pacman" -O2 || exit 1

echo "link     -> $OUT/$BIN"
clang "$OUT/pacman.o" "$OUT/sokol.o" -o "$OUT/$BIN" \
    -framework QuartzCore -framework Cocoa -framework Metal \
    -framework OpenGL -framework AudioToolbox -framework Foundation \
    -lobjc -Wl,-undefined,dynamic_lookup || exit 1

cd "$OUT" || exit 2
exec "$OUT/$BIN" "$@"
