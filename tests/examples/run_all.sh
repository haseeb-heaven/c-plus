#!/bin/sh
# End-to-end gate for every demo / app / game in examples/.
# Builds each suite with the current C+ compiler, executes it, and requires the
# suite's own proof marker to report zero failures.
#
#   CPLUS_BIN=$PWD/build/c+ sh tests/examples/run_all.sh
#
# Prints: EXAMPLES_ALL <suites> <pass> <fail> <skip>
# Every suite result is also written to $CPLUS_EXAMPLES_LOG/results.txt.
#
# Runner matrix:
#   * CPU / offscreen suites must PASS on every runner.
#   * The OpenGL GUI suites (sokol-demos, games, and maze3d_gui inside apps)
#     need a real OpenGL 3.2 core context. Headless hosted macOS runners do
#     not provide one, so tests/examples/gl_probe.sh detects that and those
#     suites are reported as explicit SKIPs with the probe reason. A SKIP is
#     never counted as a PASS. The supported-runner test for them is
#     tests/examples/run_gui.sh, run by the workflow_dispatch examples-gui job.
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
RESULTS="$LOG/results.txt"
: >"$RESULTS"

. "$ROOT/examples/bounded.sh"

suites=0; pass=0; fail=0; skip=0
record() {
    echo "$1" | tee -a "$RESULTS"
}
run_suite() { # name extended-regex command...
    name=$1; pattern=$2; shift 2
    suites=$((suites + 1))
    if bounded 2400 "$@" >"$LOG/$name.log" 2>&1 && grep -Eq -- "$pattern" "$LOG/$name.log"; then
        pass=$((pass + 1))
        record "PASS  $name"
    else
        fail=$((fail + 1))
        record "FAIL  $name  (see $LOG/$name.log)"
        tail -5 "$LOG/$name.log" | sed 's/^/      /'
    fi
}

skip_suite() { # name reason
    suites=$((suites + 1))
    skip=$((skip + 1))
    record "SKIP  $1  ($2)"
}

have_pkg() { pkg-config --exists "$1" 2>/dev/null; }

# Every referenced source path must exist before anything builds.
run_suite sources "^EXAMPLES_SOURCES [0-9]+ [0-9]+ 0$" sh "$ROOT/tests/examples/validate_sources.sh"
if [ "$fail" -ne 0 ]; then
    echo "EXAMPLES_ALL $suites $pass $fail $skip"
    exit 1
fi

# OpenGL capability of this runner (see the runner matrix above).
gl_probe_out=$(sh "$ROOT/tests/examples/gl_probe.sh" 2>&1) || true
printf '%s\n' "$gl_probe_out" >"$LOG/gl_probe.log"
case "$gl_probe_out" in
    *"GL_PROBE available"*)
        gl_ok=1
        gl_reason=
        ;;
    *)
        gl_ok=0
        gl_reason=$(printf '%s\n' "$gl_probe_out" | sed -n '1p' | sed 's/^GL_PROBE unavailable //')
        [ -n "$gl_reason" ] || gl_reason="probe-failed"
        ;;
esac

run_suite cli-examples "^EXAMPLES_CLI [0-9]+ [0-9]+ 0$" sh "$ROOT/tests/examples/run_examples.sh"
run_suite stdlib-migration "^MODERN_STRING_TEST [0-9]+ [0-9]+ 0$" sh "$ROOT/tests/stdlib_migration/run_modern_string.sh"
run_suite modern-c-ports "^PORTS_MODERN_C [0-9]+ [0-9]+ 0$" sh "$ROOT/examples/modern_c_ports/run.sh"
run_suite olive-still "^OLIVE_DEMO PASS" sh "$ROOT/examples/modern_c_ports/olive_demo/run.sh"
run_suite olive-examples "^OLIVE_EXAMPLES [0-9]+ [0-9]+ 0$" sh "$ROOT/examples/modern_c_ports/olive_demo/run_examples.sh"
run_suite cplus-stl "^CPLUS_STL_ALL [0-9]+ [0-9]+ 0$" sh "$ROOT/tests/cplus_stl/run_all.sh"

if have_pkg sdl3 && have_pkg libavformat && have_pkg raylib; then
    if [ "$gl_ok" = 1 ]; then
        apps_pattern="PROOF_SUMMARY pass=10 fail=0 skip=0"
    else
        apps_pattern="PROOF_SUMMARY pass=9 fail=0 skip=1"
    fi
    run_suite apps "$apps_pattern" sh -c "sh '$ROOT/examples/apps/build.sh' && sh '$ROOT/examples/apps/run.sh'"
    run_suite stb-demos "IMAGE_LAB" sh "$ROOT/examples/stb_demos/run.sh"
    if [ "$gl_ok" = 1 ]; then
        run_suite sokol-demos "SOKOL_CUBE" sh "$ROOT/examples/sokol_demos/run.sh"
    else
        skip_suite sokol-demos "$gl_reason; OpenGL GUI suite needs a GUI-capable runner (tests/examples/run_gui.sh)"
    fi
    run_suite microui "^MICROUI_TEST [0-9]+ [0-9]+ 0$" sh "$ROOT/examples/microui/run.sh"
    run_suite nuklear "^NUKLEAR_GUI_TEST [0-9]+ [0-9]+ 0$" sh "$ROOT/examples/nuklear_gui/run.sh"
    run_suite olive-sdl "^OLIVE_SDL_TEST [0-9]+ [0-9]+ 0$" sh "$ROOT/examples/modern_c_ports/olive_demo/run_sdl.sh"
    if [ "$gl_ok" = 1 ]; then
        run_suite games "^GAMES_TEST [0-9]+ [0-9]+ 0$" sh "$ROOT/examples/games/verify.sh"
    else
        skip_suite games "$gl_reason; OpenGL GUI suite needs a GUI-capable runner (tests/examples/run_gui.sh)"
    fi
else
    missing=""
    have_pkg sdl3 || missing="$missing sdl3"
    have_pkg raylib || missing="$missing raylib"
    have_pkg libavformat || missing="$missing ffmpeg"
    echo "EXAMPLES_ALL FAIL missing-required-dependencies:$missing" | tee -a "$RESULTS"
    echo "EXAMPLES_ALL $suites $pass $((fail + 1)) $skip"
    exit 1
fi

echo "--- results (log: $RESULTS)"
cat "$RESULTS"
echo "EXAMPLES_ALL $suites $pass $fail $skip"
[ "$fail" -eq 0 ]
