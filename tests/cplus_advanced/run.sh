#!/bin/sh
# Issue #251 gate: advanced types example builds, runs, matches golden output,
# and the new headers contain no allocator call sites. POSIX sh only.
# Prints: CPLUS_ADVANCED_TYPES <cases> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE=examples/cplus_samples/35_advanced_types.cp
GOLDEN="$SCRIPT_DIR/expected_advanced_types/35_advanced_types.out"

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
  echo "CPLUS_ADVANCED_TYPES FAIL compiler not found: $COMPILER" >&2
  echo "CPLUS_ADVANCED_TYPES 1 0 1"
  exit 1
fi

WORK_DIR=${TMPDIR:-/tmp}/cplus_advanced_types_$$
mkdir -p "$WORK_DIR" || exit 2
trap 'rm -rf "$WORK_DIR"' EXIT HUP INT TERM

cd "$ROOT_DIR" || exit 2
total=0; pass=0; fail=0

total=$((total + 1))
if "$COMPILER" -I. "$SOURCE" -o "$WORK_DIR/demo" >"$WORK_DIR/build.log" 2>&1 &&
   "$WORK_DIR/demo" >"$WORK_DIR/out.txt" 2>"$WORK_DIR/err.txt" &&
   [ ! -s "$WORK_DIR/err.txt" ] && cmp -s "$WORK_DIR/out.txt" "$GOLDEN"; then
  pass=$((pass + 1))
else
  fail=$((fail + 1))
  echo "CPLUS_ADVANCED_TYPES FAIL example build/run/golden" >&2
  head -10 "$WORK_DIR/build.log" >&2
fi

total=$((total + 1))
if grep -nE '(^|[^A-Za-z_])(malloc|calloc|realloc|free|cplus_alloc)[[:space:]]*\(' \
    stdlib/advanced_types.hp stdlib/advanced_math.hp stdlib/advanced_result.hp \
    >"$WORK_DIR/heap_hits.txt" 2>&1; then
  fail=$((fail + 1))
  echo "CPLUS_ADVANCED_TYPES FAIL allocator call in new header" >&2
  head -5 "$WORK_DIR/heap_hits.txt" >&2
else
  pass=$((pass + 1))
fi

echo "CPLUS_ADVANCED_TYPES $total $pass $fail"
[ "$fail" -eq 0 ]
