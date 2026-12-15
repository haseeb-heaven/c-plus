#!/bin/sh
# Build and run the single-file C+ games in Modern C+ (Safe mode).
#
#   sh examples/games/run.sh retro_maze_3d   (3D maze game, raylib)
#   sh examples/games/run.sh pacman          (Pac-Man, sokol)
set -u
DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$DIR/../.." && pwd)
C=${CPLUS_BIN:-"$ROOT/build/c+"}
NAME=${1:-retro_maze_3d}
[ $# -gt 0 ] && shift
OUT="$DIR/out"
mkdir -p "$OUT"

[ -x "$C" ] || { echo "error: C+ compiler not found at $C" >&2; exit 1; }

raylib_flags() {
    command -v pkg-config >/dev/null 2>&1 && pkg-config --exists raylib || {
        echo "error: raylib not found (install raylib)" >&2
        return 1
    }
    RL_CFLAGS=$(pkg-config --cflags raylib)
    RL_LIBS=$(pkg-config --libs raylib)
    case "$(uname -s)" in
        Darwin)
            RL_LIBS="$RL_LIBS -framework CoreVideo -framework IOKit -framework Cocoa -framework QuartzCore -framework GLUT -framework OpenGL"
            ;;
    esac
    export RL_CFLAGS RL_LIBS
}

case "$NAME" in
    retro_maze_3d)
        SRC="$DIR/retro_maze_3d/retro_maze_3d.cp"
        BIN=retro_maze_3d
        raylib_flags || exit 1
        echo "c+      $SRC -> $OUT/$BIN"
        # shellcheck disable=SC2086
        "$C" build "$SRC" --default --sanitize=none -std=c99 \
            $RL_CFLAGS -o "$OUT/$BIN" -- $RL_LIBS || exit 1
        cd "$DIR/retro_maze_3d" || exit 2
        exec "$OUT/$BIN" "$@"
        ;;
    pacman)
        SRC="$DIR/pacman/pacman.cp"
        BIN=cplus_pacman
        echo "clang    sokol.c -> $OUT/sokol.o"
        clang -x objective-c -c "$DIR/pacman/sokol.c" -o "$OUT/sokol.o" \
            -I"$DIR/pacman" -O2 || exit 1
        echo "nm       sokol.o -> $OUT/objc_stubs.s"
        nm -u "$OUT/sokol.o" | grep '^_objc_msgSendClass' \
            | python3 "$DIR/pacman/gen_objc_stubs.py" > "$OUT/objc_stubs.s" || exit 1
        clang -c "$OUT/objc_stubs.s" -o "$OUT/objc_stubs.o" || exit 1
        echo "c+      $SRC -> $OUT/$BIN"
        "$C" build "$SRC" --default --sanitize=none -std=c99 -I"$DIR/pacman" \
            -o "$OUT/$BIN" -- "$OUT/sokol.o" "$OUT/objc_stubs.o" \
            -framework QuartzCore -framework Cocoa -framework Metal \
            -framework OpenGL -framework AudioToolbox -framework Foundation \
            -lobjc || exit 1
        cd "$OUT" || exit 2
        exec "$OUT/$BIN" "$@"
        ;;
    *)
        echo "usage: $0 [retro_maze_3d|pacman]" >&2
        exit 2
        ;;
esac
