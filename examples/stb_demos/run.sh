#!/bin/sh
# Build and run the stb demos, then leave their screenshots in
# examples/stb_demos/screenshots/.
#
#   sh examples/stb_demos/run.sh              # all demos
#   sh examples/stb_demos/run.sh text_poster  # one demo
#   CPLUS_FONT=/path/to/font.ttf sh examples/stb_demos/run.sh text_poster
#
# The stb implementation object is compiled once with clang, exactly as
# upstream documents (see third_party/stb/stb_impl.c).
set -eu
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd)
OUT="$HERE/out"
SHOTS="$HERE/screenshots"
CPLUS=${CPLUS:-"$ROOT/build/c+"}
CC=${CC:-clang}

mkdir -p "$OUT" "$SHOTS"

need_compiler() {
    [ -x "$CPLUS" ] || {
        echo "error: C+ compiler not found at $CPLUS" >&2
        exit 1
    }
}

build_stb() {
    [ -f "$OUT/stb_impl.o" ] && return 0
    echo "  clang  third_party/stb/stb_impl.c"
    "$CC" -c "$ROOT/third_party/stb/stb_impl.c" -o "$OUT/stb_impl.o" -O2 \
        -I"$ROOT/third_party/stb"
}

build_demo() { # name source
    build_stb
    echo "  c+     $1"
    "$CPLUS" build "$HERE/$2" --default --sanitize=none \
        -I"$ROOT" -I"$ROOT/third_party/stb" -o "$OUT/$1" \
        -- "$OUT/stb_impl.o"
}

run_demo() { # name
    build_demo "$1" "$1.cp" || return 1
    echo "  run    $1"
    ( cd "$HERE" && "$OUT/$1" )
}

need_compiler

if [ "$#" -eq 0 ]; then
    set -- text_poster image_lab
fi

status=0
for demo in "$@"; do
    run_demo "$demo" || status=1
done
exit "$status"
