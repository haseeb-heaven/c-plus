#!/bin/sh
# Build every C+ example app, or just the ones named on the command line.
#
#   sh examples/apps/build.sh              # build all
#   sh examples/apps/build.sh snake_gui    # build one
#   sh examples/apps/build.sh calculator_gui maze3d_gui
#
# Everything is compiled with the C+ compiler ($CPLUS, default build/c+).
# Third-party implementation objects (stb, miniaudio, Nuklear) are compiled
# once with clang, exactly as their upstreams document; no library is pasted
# into a .hp header.
set -eu

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd)
OUT="$HERE/out"
CPLUS=${CPLUS:-"$ROOT/build/c+"}
CC=${CC:-clang}

mkdir -p "$OUT"

need_compiler() {
    [ -x "$CPLUS" ] || {
        echo "error: C+ compiler not found at $CPLUS" >&2
        echo "       build it first: cmake -S . -B build && cmake --build build" >&2
        exit 1
    }
}

pkg() {
    pkg-config "$@" 2>/dev/null || true
}

have_pkg() {
    pkg-config --exists "$1" 2>/dev/null
}

# --- third-party implementation objects ------------------------------------

build_stb() {
    [ -f "$OUT/stb_impl.o" ] && return 0
    echo "  clang  third_party/stb/stb_impl.c"
    "$CC" -c "$ROOT/third_party/stb/stb_impl.c" -o "$OUT/stb_impl.o" -O2 \
        -I"$ROOT/third_party/stb"
}

build_miniaudio() {
    [ -f "$OUT/miniaudio.o" ] && return 0
    echo "  clang  third_party/miniaudio/miniaudio.c"
    "$CC" -c "$ROOT/third_party/miniaudio/miniaudio.c" -o "$OUT/miniaudio.o" \
        -O2 -I"$ROOT/third_party/miniaudio"
}

build_nuklear() {
    [ -f "$OUT/nuklear_impl.o" ] && return 0
    echo "  clang  third_party/nuklear/nuklear_impl.c"
    "$CC" -c "$ROOT/third_party/nuklear/nuklear_impl.c" -o "$OUT/nuklear_impl.o" \
        -O2 -I"$ROOT/third_party/nuklear" $(pkg --cflags sdl3)
}

# --- per-target build rules ------------------------------------------------

SDL_LIBS="-framework CoreAudio -framework AudioToolbox -framework CoreFoundation"

build_plain() { # name source [extra args...]
    name=$1; src=$2; shift 2
    echo "  c+     $name"
    "$CPLUS" build "$HERE/$src" --default --no-werror --sanitize=none \
        -I"$ROOT" "$@" -o "$OUT/$name"
}

build_stb_app() { # name source
    build_stb
    echo "  c+     $1"
    "$CPLUS" build "$HERE/$2" --default --no-werror --sanitize=none \
        -I"$ROOT" -I"$ROOT/third_party/stb" -o "$OUT/$1" \
        -- "$OUT/stb_impl.o"
}

build_audio_app() { # name source
    build_miniaudio
    echo "  c+     $1"
    "$CPLUS" build "$HERE/$2" --default --no-werror --sanitize=none \
        -I"$ROOT" -I"$ROOT/third_party/miniaudio" -o "$OUT/$1" \
        -- "$OUT/miniaudio.o" $SDL_LIBS -Wno-unused-command-line-argument
}

build_sdl_app() { # name source
    build_miniaudio
    have_pkg sdl3 || {
        echo "  skip   $1 (SDL3 development files missing)" >&2
        return 0
    }
    echo "  c+     $1"
    "$CPLUS" build "$HERE/$2" --default --no-werror --sanitize=none \
        -I"$ROOT" -I"$ROOT/third_party/miniaudio" $(pkg --cflags sdl3) \
        -o "$OUT/$1" -- "$OUT/miniaudio.o" $(pkg --libs sdl3) $SDL_LIBS \
        -Wno-unused-command-line-argument
}

build_gui_app() { # name source
    build_miniaudio
    build_nuklear
    have_pkg sdl3 || {
        echo "  skip   $1 (SDL3 development files missing)" >&2
        return 0
    }
    echo "  c+     $1"
    "$CPLUS" build "$HERE/$2" --default --no-werror --sanitize=none \
        -I"$ROOT" -I"$ROOT/third_party/miniaudio" -I"$ROOT/third_party/nuklear" \
        $(pkg --cflags sdl3) -o "$OUT/$1" -- "$OUT/miniaudio.o" \
        "$OUT/nuklear_impl.o" $(pkg --libs sdl3) $SDL_LIBS \
        -Wno-unused-command-line-argument
}

build_video_app() { # name source
    have_pkg libavformat || {
        echo "  skip   $1 (FFmpeg development files missing)" >&2
        return 0
    }
    echo "  c+     $1"
    # FFmpeg 9 headers use union type-punning helpers that the C+ lifetime
    # checker flags as false positives, so the media bridge is built in the
    # compiler's legacy-C compatibility mode.  See examples/apps/README.md.
    if ! "$CPLUS" build "$HERE/$2" --default --no-werror --sanitize=none \
        -I"$ROOT" $(pkg --cflags libavformat libavcodec libavutil) \
        -o "$OUT/$1" -- $(pkg --libs libavformat libavcodec libavutil) \
        -Wno-unused-command-line-argument 2>"$OUT/$1.build.log"; then
        if ! "$CPLUS" build "$HERE/$2" --legacy-c --no-werror --sanitize=none \
            -I"$ROOT" $(pkg --cflags libavformat libavcodec libavutil) \
            -o "$OUT/$1" -- $(pkg --libs libavformat libavcodec libavutil) \
            -Wno-unused-command-line-argument; then
            echo "  fail   $1; see $OUT/$1.build.log" >&2
            return 1
        fi
        echo "  note   $1 built in legacy-C mode (FFmpeg header compatibility)" >&2
    fi
}

build_raylib_app() { # name source
    have_pkg raylib || {
        echo "  skip   $1 (raylib development files missing)" >&2
        return 0
    }
    echo "  c+     $1"
    "$CPLUS" build "$HERE/$2" --default --no-werror --sanitize=none \
        -I"$ROOT" $(pkg --cflags raylib) -o "$OUT/$1" -- \
        $(pkg --libs raylib) -Wno-unused-command-line-argument
}

# --- targets ---------------------------------------------------------------

build_one() {
    case "$1" in
        image_proof)      build_stb_app image_proof media/image_proof.cp ;;
        text_proof)       build_stb_app text_proof media/text_proof.cp ;;
        audio_proof)      build_audio_app audio_proof media/audio_proof.cp ;;
        video_proof)      build_video_app video_proof media/video_proof.cp ;;
        calculator_cli)   build_plain calculator_cli calculator/calculator_cli.cp ;;
        calculator_tui)   build_plain calculator_tui calculator/calculator_tui.cp ;;
        calculator_gui)   build_gui_app calculator_gui calculator/calculator_gui.cp ;;
        tic_tac_toe_cli)  build_plain tic_tac_toe_cli games/tic_tac_toe_cli.cp ;;
        snake_gui)        build_sdl_app snake_gui games/snake_gui.cp ;;
        maze3d_gui)       build_raylib_app maze3d_gui games/maze3d_gui.cp ;;
        *)
            echo "error: unknown example '$1'" >&2
            echo "       known: image_proof text_proof audio_proof video_proof" >&2
            echo "              calculator_cli calculator_tui calculator_gui" >&2
            echo "              tic_tac_toe_cli snake_gui maze3d_gui" >&2
            exit 1
            ;;
    esac
}

need_compiler

if [ "$#" -eq 0 ]; then
    set -- image_proof text_proof audio_proof video_proof \
           calculator_cli calculator_tui calculator_gui \
           tic_tac_toe_cli snake_gui maze3d_gui
fi

status=0
for target in "$@"; do
    build_one "$target" || status=1
done
exit "$status"
