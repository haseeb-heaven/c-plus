#!/bin/sh
# Issue #251 layout-inspection gate: the advanced-type layout example must
# build with the real C+ compiler, pass its compile-time _Static_assert checks,
# run cleanly, and match the exact golden sizeof/alignof/offsetof values.
# POSIX sh only.  Prints: LAYOUT_INSPECTION <cases> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE=examples/cplus_samples/49_layout_inspection.cp
GOLDEN="$SCRIPT_DIR/expected_layout/49_layout_inspection.out"

if [ -n "${CPLUS_BIN:-}" ]; then
  COMPILER=$CPLUS_BIN
elif [ -x "$ROOT_DIR/build/c+" ]; then
  # build/c+ is the documented layout (README, CI, SDK install);
  # build-alpha/c+ remains only as a legacy fallback.
  COMPILER=$ROOT_DIR/build/c+
elif [ -x "$ROOT_DIR/build-alpha/c+" ]; then
  COMPILER=$ROOT_DIR/build-alpha/c+
else
  COMPILER=$ROOT_DIR/build/c+
fi
if [ ! -x "$COMPILER" ]; then
  echo "LAYOUT_INSPECTION FAIL compiler not found: $COMPILER" >&2
  echo "LAYOUT_INSPECTION 1 0 1"
  exit 1
fi

WORK_DIR=${TMPDIR:-/tmp}/cplus_layout_inspection_$$
mkdir -p "$WORK_DIR" || exit 2
trap 'rm -rf "$WORK_DIR"' EXIT HUP INT TERM

cd "$ROOT_DIR" || exit 2
total=0; pass=0; fail=0

total=$((total + 1))
if "$COMPILER" -I. "$SOURCE" -o "$WORK_DIR/demo" >"$WORK_DIR/build.log" 2>&1; then
  pass=$((pass + 1))
else
  fail=$((fail + 1))
  echo "LAYOUT_INSPECTION FAIL example build / compile-time asserts" >&2
  head -20 "$WORK_DIR/build.log" >&2
fi

total=$((total + 1))
if [ -x "$WORK_DIR/demo" ] &&
   "$WORK_DIR/demo" >"$WORK_DIR/out.txt" 2>"$WORK_DIR/err.txt" &&
   [ ! -s "$WORK_DIR/err.txt" ] &&
   cmp -s "$WORK_DIR/out.txt" "$GOLDEN"; then
  pass=$((pass + 1))
else
  fail=$((fail + 1))
  echo "LAYOUT_INSPECTION FAIL run / golden mismatch" >&2
  diff -u "$GOLDEN" "$WORK_DIR/out.txt" 2>/dev/null | head -20 >&2
  head -10 "$WORK_DIR/err.txt" >&2
fi

total=$((total + 1))
if [ "$(grep -c '^_Static_assert(' "$SOURCE")" -ge 14 ]; then
  pass=$((pass + 1))
else
  fail=$((fail + 1))
  echo "LAYOUT_INSPECTION FAIL fewer than 14 compile-time layout assertions" >&2
fi

echo "LAYOUT_INSPECTION $total $pass $fail"
[ "$fail" -eq 0 ]
