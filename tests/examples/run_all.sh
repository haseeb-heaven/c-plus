#!/bin/sh
# End-to-end gate for every demo / app / game in examples/.
# Builds each suite with the current C+ compiler, executes it, and requires the
# suite's own proof marker to report zero failures.  GUI suites need SDL3,
# raylib and FFmpeg (pkg-config); when one is missing the suite is reported as
# SKIP rather than silently passing.
#
#   CPLUS_BIN=$PWD/build/c+ sh tests/examples/run_all.sh
#
# Prints: EXAMPLES_ALL <suites> <pass> <fail> <skip>
set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
cd "$ROOT" || exit 2
[ -x "$CPLUS" ] || { echo "EXAMPLES_ALL FAIL compiler not found: $CPLUS"; exit 1; }
case "$CPLUS" in /*) ;; *) CPLUS=$(CDPATH= cd -- "$(dirname -- "$CPLUS")" && pwd)/$(basename -- "$CPLUS") ;; esac
export CPLUS_BIN="$CPLUS" CPLUS="$CPLUS"

# SafeLibs and the DataStack runtime archives are optional build targets of
# the repository; build them when absent so a clean CI checkout works.
if [ ! -f "$ROOT/build/safe/libcplus_safecrt.a" ]; then
    sh "$ROOT/scripts/build_safecrt.sh" >/tmp/cplus_safecrt_build.log 2>&1 || {
        echo "EXAMPLES_ALL FAIL safecrt-build"; exit 1; }
fi
if [ ! -f "$ROOT/build/libc/libcplus_hardened.a" ]; then
    sh "$ROOT/tests/libc/build_libc.sh" >/tmp/cplus_libc_build.log 2>&1 || {
        echo "EXAMPLES_ALL FAIL libc-build"; exit 1; }
fi

LOG=${CPLUS_EXAMPLES_LOG:-"$ROOT/build/examples_all"}
mkdir -p "$LOG" || exit 2

. "$ROOT/examples/bounded.sh"

suites=0; pass=0; fail=0; skip=0
run_suite() { # name extended-regex command...
    name=$1; pattern=$2; shift 2
    suites=$((suites + 1))
    if bounded 2400 "$@" >"$LOG/$name.log" 2>&1 && grep -Eq -- "$pattern" "$LOG/$name.log"; then
        pass=$((pass + 1))
        echo "PASS  $name"
    else
        fail=$((fail + 1))
        echo "FAIL  $name  (see $LOG/$name.log)"
        tail -5 "$LOG/$name.log" | sed 's/^/      /'
    fi
}

skip_suite() { # name reason
    skip=$((skip + 1))
    echo "SKIP  $1  ($2)"
}

have_pkg() { pkg-config --exists "$1" 2>/dev/null; }

run_suite cli-examples "^EXAMPLES_CLI [0-9]+ [0-9]+ 0$" sh "$ROOT/tests/examples/run_examples.sh"
run_suite stdlib-migration "^MODERN_STRING_TEST [0-9]+ [0-9]+ 0$" sh "$ROOT/tests/stdlib_migration/run_modern_string.sh"
run_suite modern-c-ports "^PORTS_MODERN_C [0-9]+ [0-9]+ 0$" sh "$ROOT/examples/modern_c_ports/run.sh"
run_suite olive-still "^OLIVE_DEMO PASS" sh "$ROOT/examples/modern_c_ports/olive_demo/run.sh"
run_suite olive-examples "^OLIVE_EXAMPLES [0-9]+ [0-9]+ 0$" sh "$ROOT/examples/modern_c_ports/olive_demo/run_examples.sh"
run_suite cplus-stl "^CPLUS_STL_ALL [0-9]+ [0-9]+ 0$" sh "$ROOT/tests/cplus_stl/run_all.sh"

if have_pkg sdl3 && have_pkg libavformat && have_pkg raylib; then
    run_suite apps "PROOF_SUMMARY pass=10 fail=0" sh -c "sh '$ROOT/examples/apps/build.sh' && sh '$ROOT/examples/apps/run.sh'"
    run_suite stb-demos "IMAGE_LAB" sh "$ROOT/examples/stb_demos/run.sh"
    run_suite sokol-demos "SOKOL_CUBE" sh "$ROOT/examples/sokol_demos/run.sh"
    run_suite microui "^MICROUI_TEST [0-9]+ [0-9]+ 0$" sh "$ROOT/examples/microui/run.sh"
    run_suite nuklear "^NUKLEAR_GUI_TEST [0-9]+ [0-9]+ 0$" sh "$ROOT/examples/nuklear_gui/run.sh"
    run_suite olive-sdl "^OLIVE_SDL_TEST [0-9]+ [0-9]+ 0$" sh "$ROOT/examples/modern_c_ports/olive_demo/run_sdl.sh"
    run_suite games "^GAMES_TEST [0-9]+ [0-9]+ 0$" sh "$ROOT/examples/games/verify.sh"
else
    missing=""
    have_pkg sdl3 || missing="$missing sdl3"
    have_pkg raylib || missing="$missing raylib"
    have_pkg libavformat || missing="$missing ffmpeg"
    skip_suite apps "$missing"
    skip_suite stb-demos "$missing"
    skip_suite sokol-demos "$missing"
    skip_suite microui "$missing"
    skip_suite nuklear "$missing"
    skip_suite olive-sdl "$missing"
    skip_suite games "$missing"
fi

echo "EXAMPLES_ALL $suites $pass $fail $skip"
[ "$fail" -eq 0 ] && [ "$skip" -eq 0 ]
