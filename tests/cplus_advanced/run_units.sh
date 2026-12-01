#!/bin/sh
# Issue #251 gate: dimensional value types build, run, match golden output,
# reject zero divisors, reject implicit unit mixing, and use no allocator.
# POSIX sh only. Prints: CPLUS_ADVANCED_UNITS <cases> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE=examples/cplus_samples/52_units.cp
GOLDEN="$SCRIPT_DIR/expected_units/52_units.out"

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
  echo "CPLUS_ADVANCED_UNITS FAIL compiler not found: $COMPILER" >&2
  echo "CPLUS_ADVANCED_UNITS 1 0 1"
  exit 1
fi

WORK_DIR=${TMPDIR:-/tmp}/cplus_advanced_units_$$
mkdir -p "$WORK_DIR" || exit 2
trap 'rm -rf "$WORK_DIR"' EXIT HUP INT TERM

cd "$ROOT_DIR" || exit 2
total=0; pass=0; fail=0

# 1. Example builds, runs cleanly, and matches the checked golden output.
total=$((total + 1))
if "$COMPILER" -I. "$SOURCE" -o "$WORK_DIR/demo" >"$WORK_DIR/build.log" 2>&1 &&
   "$WORK_DIR/demo" >"$WORK_DIR/out.txt" 2>"$WORK_DIR/err.txt" &&
   [ ! -s "$WORK_DIR/err.txt" ] && cmp -s "$WORK_DIR/out.txt" "$GOLDEN"; then
  pass=$((pass + 1))
else
  fail=$((fail + 1))
  echo "CPLUS_ADVANCED_UNITS FAIL example build/run/golden" >&2
  head -10 "$WORK_DIR/build.log" >&2
fi

# 2. Golden proves checked division rejects a zero divisor:
#    line 2 must be "ZERO  0  7" (status 0, output value untouched).
total=$((total + 1))
if grep -qE '^ZERO[[:space:]]+0[[:space:]]+7$' "$GOLDEN"; then
  pass=$((pass + 1))
else
  fail=$((fail + 1))
  echo "CPLUS_ADVANCED_UNITS FAIL golden zero-divisor case" >&2
fi

# 3. Incompatible units must not mix implicitly.
total=$((total + 1))
cat >"$WORK_DIR/bad_mix.cp" <<'MIX_EOF'
#include "cplus/cplus.h"
#include "stdlib/advanced_units.hp"
int main(void) {
    Meters wrong = Seconds(1.0);
    println(wrong.value());
    return 0;
}
MIX_EOF
if "$COMPILER" -I. "$WORK_DIR/bad_mix.cp" -o "$WORK_DIR/bad_mix" \
     >"$WORK_DIR/mix.log" 2>&1; then
  fail=$((fail + 1))
  echo "CPLUS_ADVANCED_UNITS FAIL implicit unit mixing was accepted" >&2
else
  pass=$((pass + 1))
fi

# 4. No allocator call sites in the new header.
total=$((total + 1))
if grep -nE '(^|[^A-Za-z_])(malloc|calloc|realloc|free|cplus_alloc)[[:space:]]*\(' \
    stdlib/advanced_units.hp >"$WORK_DIR/heap_hits.txt" 2>&1; then
  fail=$((fail + 1))
  echo "CPLUS_ADVANCED_UNITS FAIL allocator call in new header" >&2
  head -5 "$WORK_DIR/heap_hits.txt" >&2
else
  pass=$((pass + 1))
fi

# 5. Every dimensional type must remain one double (ABI guard).
total=$((total + 1))
if [ "$(grep -c '_Static_assert(sizeof(' stdlib/advanced_units.hp)" -ge 5 ]; then
  pass=$((pass + 1))
else
  fail=$((fail + 1))
  echo "CPLUS_ADVANCED_UNITS FAIL missing sizeof guards" >&2
fi

echo "CPLUS_ADVANCED_UNITS $total $pass $fail"
[ "$fail" -eq 0 ]
