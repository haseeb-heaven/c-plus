#!/bin/sh
# C+ safety diagnostics and modes gate: examples/cplus_syntax C+_041* - C+_050*.
# POSIX sh only; no Python. Check-only cases compare exact checker output (.err)
# and assert the expected [CPLUS-...] tag; the runtime case compares stdout (.out).
# Prints: CPLUS_SYNTAX_41_50 <cases> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE_REL=examples/cplus_syntax
GOLDEN_DIR="$SCRIPT_DIR/expected_41_50"

if [ -n "${CPLUS_BIN:-}" ]; then
  COMPILER=$CPLUS_BIN
elif [ -n "${CPLUS_BUILD_ROOT:-}" ]; then
  if [ -x "$CPLUS_BUILD_ROOT/build/c+" ]; then
    COMPILER=$CPLUS_BUILD_ROOT/build/c+
  else
    COMPILER=$CPLUS_BUILD_ROOT/build-alpha/c+
  fi
elif [ -x "$ROOT_DIR/build/c+" ]; then
  # build/c+ is the documented layout (README, CI, SDK install).
  COMPILER=$ROOT_DIR/build/c+
else
  COMPILER=$ROOT_DIR/build-alpha/c+
fi
if [ ! -x "$COMPILER" ]; then
  echo "CPLUS_SYNTAX_41_50 FAIL compiler not found: $COMPILER" >&2
  echo "CPLUS_SYNTAX_41_50 10 0 10"
  exit 1
fi
case "$COMPILER" in
  /*) ;;
  *) COMPILER=$(CDPATH= cd -- "$(dirname -- "$COMPILER")" && pwd)/$(basename -- "$COMPILER") ;;
esac

WORK_DIR=${TMPDIR:-/tmp}/cplus_syntax_41_50_$$
mkdir -p "$WORK_DIR" || exit 2
trap 'rm -rf "$WORK_DIR"' EXIT HUP INT TERM

cd "$ROOT_DIR" || exit 2

total=0
pass=0
fail=0
note() { echo "CPLUS_SYNTAX_41_50 note $*" >&2; }

# check_diag <name> <mode> <tag>: rejected check with one .err golden.
check_diag() {
  diag_name=$1
  diag_mode=$2
  diag_tag=$3
  total=$((total + 1))
  diag_src="$SOURCE_REL/C+_$diag_name.cp"
  diag_gold="$GOLDEN_DIR/C+_$diag_name.err"
  diag_out="$WORK_DIR/$diag_name.err"
  if [ ! -f "$diag_src" ] || [ ! -f "$diag_gold" ]; then
    note "$diag_name missing source or golden"
    fail=$((fail + 1))
    return
  fi
  "$COMPILER" -fsyntax-only "$diag_mode" --sanitize=none "$diag_src" >"$diag_out" 2>&1
  diag_rc=$?
  if [ "$diag_rc" -eq 0 ]; then
    note "$diag_name was accepted; expected rejection rc!=0"
    fail=$((fail + 1))
    return
  fi
  if ! cmp -s "$diag_out" "$diag_gold"; then
    note "$diag_name diagnostic golden mismatch"
    diff "$diag_gold" "$diag_out" >&2 || :
    fail=$((fail + 1))
    return
  fi
  if ! grep -Fq "$diag_tag" "$diag_out"; then
    note "$diag_name missing expected tag $diag_tag"
    fail=$((fail + 1))
    return
  fi
  pass=$((pass + 1))
}

# check_runtime: build and run the runtime bounds example, compare stdout.
check_runtime() {
  total=$((total + 1))
  run_src="$SOURCE_REL/C+_042_RuntimeBounds.cp"
  run_gold="$GOLDEN_DIR/C+_042_RuntimeBounds.out"
  run_bin="$WORK_DIR/042.bin"
  run_out="$WORK_DIR/042.out"
  run_log="$WORK_DIR/042.log"
  if [ ! -f "$run_src" ] || [ ! -f "$run_gold" ]; then
    note "042 missing source or golden"
    fail=$((fail + 1))
    return
  fi
  if ! "$COMPILER" "$run_src" --default --sanitize=none -o "$run_bin" >"$run_log" 2>&1; then
    note "042 build failed"
    tail -6 "$run_log" >&2
    fail=$((fail + 1))
    return
  fi
  "$run_bin" >"$run_out" 2>"$run_log"
  run_rc=$?
  if [ "$run_rc" -ne 0 ] || [ -s "$run_log" ]; then
    note "042 run failed rc=$run_rc"
    tail -6 "$run_log" >&2
    fail=$((fail + 1))
    return
  fi
  if ! cmp -s "$run_out" "$run_gold"; then
    note "042 stdout golden mismatch"
    diff "$run_gold" "$run_out" >&2 || :
    fail=$((fail + 1))
    return
  fi
  pass=$((pass + 1))
}

# check_strict_modes: default warning vs --strict error for one source.
check_strict_modes() {
  total=$((total + 1))
  strict_src="$SOURCE_REL/C+_049_StrictMode.cp"
  strict_default_gold="$GOLDEN_DIR/C+_049_StrictMode.default.err"
  strict_error_gold="$GOLDEN_DIR/C+_049_StrictMode.strict.err"
  strict_default_out="$WORK_DIR/049.default.err"
  strict_error_out="$WORK_DIR/049.strict.err"
  if [ ! -f "$strict_src" ] || [ ! -f "$strict_default_gold" ] ||
     [ ! -f "$strict_error_gold" ]; then
    note "049 missing source or golden"
    fail=$((fail + 1))
    return
  fi
  "$COMPILER" -fsyntax-only --default --sanitize=none "$strict_src" >"$strict_default_out" 2>&1
  strict_default_rc=$?
  "$COMPILER" -fsyntax-only --strict --sanitize=none "$strict_src" >"$strict_error_out" 2>&1
  strict_error_rc=$?
  strict_ok=1
  [ "$strict_default_rc" -ne 0 ] || strict_ok=0
  [ "$strict_error_rc" -ne 0 ] || strict_ok=0
  cmp -s "$strict_default_out" "$strict_default_gold" || strict_ok=0
  cmp -s "$strict_error_out" "$strict_error_gold" || strict_ok=0
  grep -Fq 'warning: [CPLUS-ARITH]' "$strict_default_out" || strict_ok=0
  grep -Fq 'treated as errors (default warning policy)' "$strict_default_out" || strict_ok=0
  grep -Fq 'error: [CPLUS-ARITH]' "$strict_error_out" || strict_ok=0
  if [ "$strict_ok" -eq 1 ]; then
    pass=$((pass + 1))
  else
    note "049 strict/default contrast failed"
    diff "$strict_default_gold" "$strict_default_out" >&2 || :
    diff "$strict_error_gold" "$strict_error_out" >&2 || :
    fail=$((fail + 1))
  fi
}

# check_legacy_modes: default rejects a null argument, --legacy-c accepts it.
check_legacy_modes() {
  total=$((total + 1))
  legacy_src="$SOURCE_REL/C+_050_LegacyCContrast.cp"
  legacy_default_gold="$GOLDEN_DIR/C+_050_LegacyCContrast.default.err"
  legacy_accept_gold="$GOLDEN_DIR/C+_050_LegacyCContrast.legacy.err"
  legacy_default_out="$WORK_DIR/050.default.err"
  legacy_accept_out="$WORK_DIR/050.legacy.err"
  if [ ! -f "$legacy_src" ] || [ ! -f "$legacy_default_gold" ] ||
     [ ! -f "$legacy_accept_gold" ]; then
    note "050 missing source or golden"
    fail=$((fail + 1))
    return
  fi
  "$COMPILER" -fsyntax-only --default --sanitize=none "$legacy_src" >"$legacy_default_out" 2>&1
  legacy_default_rc=$?
  "$COMPILER" -fsyntax-only --legacy-c --sanitize=none "$legacy_src" >"$legacy_accept_out" 2>&1
  legacy_accept_rc=$?
  legacy_ok=1
  [ "$legacy_default_rc" -ne 0 ] || legacy_ok=0
  [ "$legacy_accept_rc" -eq 0 ] || legacy_ok=0
  cmp -s "$legacy_default_out" "$legacy_default_gold" || legacy_ok=0
  cmp -s "$legacy_accept_out" "$legacy_accept_gold" || legacy_ok=0
  grep -Fq '[CPLUS-LIFETIME]' "$legacy_default_out" || legacy_ok=0
  grep -Fq 'treated as errors (default warning policy)' "$legacy_default_out" || legacy_ok=0
  if grep -Fq '[CPLUS-LIFETIME]' "$legacy_accept_out"; then legacy_ok=0; fi
  if [ "$legacy_ok" -eq 1 ]; then
    pass=$((pass + 1))
  else
    note "050 legacy/default contrast failed"
    diff "$legacy_default_gold" "$legacy_default_out" >&2 || :
    diff "$legacy_accept_gold" "$legacy_accept_out" >&2 || :
    fail=$((fail + 1))
  fi
}

check_diag 041_CompileTimeBounds --default '[CPLUS-BOUNDS]'
check_runtime
check_diag 043_UseAfterFree --default '[CPLUS-LIFETIME]'
check_diag 044_DoubleFree --default '[CPLUS-OWNER]'
check_diag 045_NullDeref --default '[CPLUS-LIFETIME]'
check_diag 046_IntegerOverflow --default '[CPLUS-ARITH]'
check_diag 047_ShiftOverflow --default '[CPLUS-FFI]'
check_diag 048_FormatStringSafety --default '[CPLUS-FFI]'
check_strict_modes
check_legacy_modes

echo "CPLUS_SYNTAX_41_50 $total $pass $fail"
[ "$fail" -eq 0 ]
