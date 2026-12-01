#!/bin/sh
# Issue #251 gate: RAII scope-guard header/example builds, runs, matches its
# golden, keeps int-only (ABI-neutral) guards, and uses no allocator call.
# POSIX sh only. Prints: DEFER <cases> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE=examples/cplus_samples/50_defer.cp
GOLDEN="$SCRIPT_DIR/expected_defer/50_defer.out"
HEADER=stdlib/advanced_defer.hp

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
  echo "DEFER FAIL compiler not found: $COMPILER" >&2
  echo "DEFER 1 0 1"
  exit 1
fi

WORK_DIR=${TMPDIR:-/tmp}/cplus_defer_gate_$$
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
  echo "DEFER FAIL example build/run/golden" >&2
  head -10 "$WORK_DIR/build.log" >&2
  diff -u "$GOLDEN" "$WORK_DIR/out.txt" >&2 || true
fi

total=$((total + 1))
if grep -nE '(^|[^A-Za-z_])(malloc|calloc|realloc|free|cplus_alloc)[[:space:]]*\(' \
    "$HEADER" "$SOURCE" >"$WORK_DIR/heap_hits.txt" 2>&1; then
  fail=$((fail + 1))
  echo "DEFER FAIL allocator call site in new files" >&2
  head -5 "$WORK_DIR/heap_hits.txt" >&2
else
  pass=$((pass + 1))
fi

total=$((total + 1))
if grep -nE '[A-Za-z_][A-Za-z0-9_]*[[:space:]]*\*[[:space:]]*[A-Za-z_]' "$HEADER" \
    >"$WORK_DIR/pointer_hits.txt" 2>&1; then
  fail=$((fail + 1))
  echo "DEFER FAIL pointer field in RAII guard" >&2
  head -5 "$WORK_DIR/pointer_hits.txt" >&2
else
  pass=$((pass + 1))
fi

echo "DEFER $total $pass $fail"
[ "$fail" -eq 0 ]
