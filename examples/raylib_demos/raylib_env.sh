#!/bin/sh
# raylib_env.sh -- resolve raylib for the C+ demo runners.
#
# Order:
#   1. $CPLUS_RAYLIB (explicit prefix)
#   2. examples/raylib (legacy vendored tree)
#   3. system raylib (pkg-config)
#   4. third_party/raylib source, built once into <out>/raylib
#
# CPLUS_RAYLIB_MODE=vendored forces step 4 (used by the packaging/test runs).
#
# Sets and exports RL (prefix with include/ and lib/) and RAYLIB_LIBS.

raylib_build_bundled() {
    RL="$OUT/raylib"
    if [ -f "$RL/include/raylib.h" ] && [ -f "$RL/lib/libraylib.a" ]; then
        return 0
    fi
    echo "building bundled raylib (one time)..." >&2
    cmake -S "$ROOT/third_party/raylib" -B "$RL/build" \
        -DBUILD_SHARED_LIBS=OFF -DBUILD_EXAMPLES=OFF >/dev/null || return 1
    cmake --build "$RL/build" --parallel >/dev/null || return 1
    cmake --install "$RL/build" --prefix "$RL" >/dev/null || return 1
    return 0
}

raylib_setup() {
    ROOT=$1
    OUT=$2
    RL=""

    if [ -n "${CPLUS_RAYLIB:-}" ] && [ -d "$CPLUS_RAYLIB/include" ]; then
        RL=$CPLUS_RAYLIB
    elif [ -d "$ROOT/examples/raylib/lib" ]; then
        RL="$ROOT/examples/raylib"
    elif [ "${CPLUS_RAYLIB_MODE:-}" = "vendored" ] &&
         [ -d "$ROOT/third_party/raylib/src" ]; then
        raylib_build_bundled || return 1
    elif command -v pkg-config >/dev/null 2>&1 && pkg-config --exists raylib; then
        RL=$(pkg-config --variable=prefix raylib)
    elif [ -d "$ROOT/third_party/raylib/src" ]; then
        raylib_build_bundled || return 1
    else
        RL=$(brew --prefix raylib 2>/dev/null || echo /opt/homebrew/opt/raylib)
    fi

    case "$(uname -s)" in
        Darwin)
            PLATFORM_LIBS="-framework CoreVideo -framework IOKit -framework Cocoa -framework QuartzCore -framework GLUT -framework OpenGL"
            ;;
        Linux)
            PLATFORM_LIBS="-lm -lpthread -ldl -lrt -lX11"
            ;;
        MINGW*|MSYS*|CYGWIN*)
            PLATFORM_LIBS="-lopengl32 -lgdi32 -lwinmm"
            ;;
        *)
            PLATFORM_LIBS=""
            ;;
    esac

    RAYLIB_LIBS="-L$RL/lib -Wl,-rpath,$RL/lib -lraylib $PLATFORM_LIBS -Wno-unused-command-line-argument"
    export RL RAYLIB_LIBS
    return 0
}
