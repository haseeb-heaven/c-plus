#!/bin/sh
# Build and run the sokol demos in Modern C+ (Safe mode).
#
#   sh examples/sokol_demos/run.sh            # all demos, proof mode
#   sh examples/sokol_demos/run.sh triangle   # one demo (interactive)
#   SOKOL_PROOF= sh examples/sokol_demos/run.sh cube
#
# Proof mode renders a few frames, saves the framebuffer to
# examples/sokol_demos/screenshots/ and exits; the default of this runner
# is proof mode so a plain invocation is non-interactive.
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd)
OUT="$HERE/out"
CPLUS=${CPLUS:-"$ROOT/build/c+"}
CC=${CC:-clang}

mkdir -p "$OUT" "$HERE/screenshots"

[ -x "$CPLUS" ] || { echo "error: C+ compiler not found at $CPLUS" >&2; exit 1; }

build_sokol() {
    [ -f "$OUT/sokol.o" ] && return 0
    echo "  clang  sokol/sokol.c"
    "$CC" -x objective-c -c "$HERE/sokol/sokol.c" -o "$OUT/sokol.o" \
        -I"$HERE/sokol" -O2
}

build_objc_stubs() {
    [ -f "$OUT/sokol.o" ] || return 1
    # Always regenerate: an empty stub list would silently link and crash.
    echo "  nm     sokol.o -> objc_stubs.s"
    nm -u "$OUT/sokol.o" | grep '^_objc_msgSendClass' \
        | python3 "$HERE/gen_objc_stubs.py" > "$OUT/objc_stubs.s" || true
    "$CC" -c "$OUT/objc_stubs.s" -o "$OUT/objc_stubs.o"
}

build_stb() {
    [ -f "$OUT/stb_impl.o" ] && return 0
    echo "  clang  third_party/stb/stb_impl.c"
    "$CC" -c "$ROOT/third_party/stb/stb_impl.c" -o "$OUT/stb_impl.o" -O2 \
        -I"$ROOT/third_party/stb"
}

build_demo() { # name
    build_sokol
    build_objc_stubs
    build_stb
    echo "  c+     $1"
    "$CPLUS" build "$HERE/$1.cp" --default --sanitize=none -std=c99 \
        -I"$HERE/sokol" -I"$ROOT/third_party/stb" -o "$OUT/$1" -- \
        "$OUT/sokol.o" "$OUT/objc_stubs.o" "$OUT/stb_impl.o" \
        -framework QuartzCore -framework Cocoa -framework Metal \
        -framework OpenGL -framework AudioToolbox -framework Foundation \
        -lobjc
}

run_demo() { # name
    build_demo "$1" || return 1
    echo "  run    $1"
    # Proof mode by default so the runner is non-interactive; set
    # SOKOL_PROOF= (empty) to play the demo in a real window instead.
    ( cd "$HERE" && SOKOL_PROOF=${SOKOL_PROOF-1} "$OUT/$1" )
}

if [ "$#" -eq 0 ]; then
    set -- triangle cube
fi

status=0
for demo in "$@"; do
    run_demo "$demo" || status=1
done
exit "$status"
