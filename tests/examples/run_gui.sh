#!/bin/sh
# Supported-runner test for the OpenGL GUI example suites.
#
# The hosted macOS CI runner is headless and has no OpenGL 3.2 core context,
# so tests/examples/run_all.sh reports these suites as explicit SKIPs there.
# This script is the positive test for a runner that does support OpenGL
# (a logged-in macOS GUI session or a GUI-capable self-hosted runner, see the
# workflow_dispatch examples-gui job in .github/workflows/examples.yml).
#
#   sh tests/examples/run_gui.sh
#
# Prints: EXAMPLES_GUI <suites> <pass> <fail>
# Exits 0 only when every OpenGL suite passed; exits 2 with a SKIP line when
# the probe proves this runner cannot provide an OpenGL context.
set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 2
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd) || exit 2
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
cd "$ROOT" || exit 2
[ -x "$CPLUS" ] || { echo "EXAMPLES_GUI FAIL compiler not found: $CPLUS"; exit 1; }
case "$CPLUS" in /*) ;; *) CPLUS=$(CDPATH= cd -- "$(dirname -- "$CPLUS")" && pwd)/$(basename -- "$CPLUS") ;; esac
export CPLUS_BIN="$CPLUS" CPLUS="$CPLUS"

LOG=${CPLUS_EXAMPLES_LOG:-"$ROOT/build/examples_gui"}
mkdir -p "$LOG" || exit 2
RESULTS="$LOG/results.txt"
: >"$RESULTS"

. "$ROOT/examples/bounded.sh"

gl_probe_out=$(sh "$ROOT/tests/examples/gl_probe.sh" 2>&1) || true
printf '%s\n' "$gl_probe_out" >"$LOG/gl_probe.log"
case "$gl_probe_out" in
    *"GL_PROBE available"*) ;;
    *)
        reason=$(printf '%s\n' "$gl_probe_out" | sed -n '1p' | sed 's/^GL_PROBE unavailable //')
        [ -n "$reason" ] || reason="probe-failed"
        echo "EXAMPLES_GUI SKIP  reason=$reason"
        exit 2
        ;;
esac

suites=0; pass=0; fail=0
record() { echo "$1" | tee -a "$RESULTS"; }
finish() { # name ok log
    suites=$((suites + 1))
    if [ "$2" = 1 ]; then
        pass=$((pass + 1))
        record "PASS  $1"
    else
        fail=$((fail + 1))
        record "FAIL  $1  (see $3)"
        tail -8 "$3" 2>/dev/null | sed 's/^/      /'
    fi
}

# --- Sokol OpenGL demos -----------------------------------------------------
log="$LOG/sokol-demos.log"
ok=0
if bounded 1200 sh "$ROOT/examples/sokol_demos/run.sh" >"$log" 2>&1 \
   && grep -q 'SOKOL_TRIANGLE png=' "$log" \
   && grep -q 'SOKOL_CUBE png=' "$log"; then
    ok=1
fi
finish sokol-demos "$ok" "$log"

# --- maze3d_gui (raylib) ----------------------------------------------------
log="$LOG/apps-maze3d.log"
ok=0
if sh "$ROOT/examples/apps/build.sh" maze3d_gui >"$log" 2>&1 \
   && bounded 300 env RAYLIB_PROOF=1 "$ROOT/examples/apps/out/maze3d_gui" >>"$log" 2>&1 \
   && grep -q 'MAZE3D_GUI frames= 420' "$log"; then
    ok=1
fi
finish apps-maze3d "$ok" "$log"

# --- Pac-Man + Retro Maze 3D games -----------------------------------------
log="$LOG/games.log"
ok=0
if bounded 1800 sh "$ROOT/examples/games/verify.sh" >"$log" 2>&1 \
   && grep -Eq 'GAMES_TEST [0-9]+ [0-9]+ 0$' "$log"; then
    ok=1
fi
finish games "$ok" "$log"

echo "--- results (log: $RESULTS)"
cat "$RESULTS"
echo "EXAMPLES_GUI $suites $pass $fail"
[ "$fail" -eq 0 ]
