#!/bin/sh
# Issue #250 stdlib migration gate for the modern C+ string example.
# Uses build-alpha/c+ (override with CPLUS_BIN) and the hardened libc archive
# (override with CPLUS_LIB).  Prints MODERN_STRING_TEST <cases> <pass> <fail>.
# No Python, bounded timeouts, deterministic checksum, no timing claims.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$ROOT" || exit 2
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
unset SDKROOT
unset CPLUS_CLANG
. "$ROOT/scripts/portable_timeout.sh"
DEFAULT_BIN=./build/c+
if [ ! -x "$DEFAULT_BIN" ] && [ -x ./build-alpha/c+ ]; then
    DEFAULT_BIN=./build-alpha/c+
fi
CPLUS_BIN=${CPLUS_BIN:-$DEFAULT_BIN}
CPLUS_LIB=${CPLUS_LIB:-build/libc/libcplus_hardened.a}
SRC=examples/stdlib_migration/modern_string.cp
OUT=tests/stdlib_migration/out
EXPECTED='MODERN_STRING rounds=128 checksum=7039638585770518173 failures=0'
mkdir -p "$OUT" || exit 2
pass=0; fail=0; cases=0

# Gate 1: the alpha compiler accepts the example under the no-heap policy.
cases=$((cases + 1))
if timeout 300 "$CPLUS_BIN" "$SRC" --default --no-werror --sanitize=none \
      -DCPLUS_NO_HEAP -I. -o "$OUT/modern_string" -- "$CPLUS_LIB" \
      >"$OUT/build.log" 2>&1; then
    pass=$((pass + 1))
else
    fail=$((fail + 1))
    echo "MODERN_STRING_TEST FAIL build"
    tail -12 "$OUT/build.log"
fi

# Gate 2: bounded run prints the exact checksum and nothing on stderr.
cases=$((cases + 1))
if [ -x "$OUT/modern_string" ] \
   && timeout 30 "$OUT/modern_string" >"$OUT/run1.out" 2>"$OUT/run1.err" \
   && [ ! -s "$OUT/run1.err" ] \
   && grep -qxF "$EXPECTED" "$OUT/run1.out"; then
    pass=$((pass + 1))
else
    fail=$((fail + 1))
    echo "MODERN_STRING_TEST FAIL run/checksum"
    cat "$OUT/run1.out" "$OUT/run1.err" 2>/dev/null
fi

# Gate 3: a second bounded run is byte-identical (no address-dependent output).
cases=$((cases + 1))
if [ -x "$OUT/modern_string" ] \
   && timeout 30 "$OUT/modern_string" >"$OUT/run2.out" 2>"$OUT/run2.err" \
   && [ ! -s "$OUT/run2.err" ] \
   && cmp -s "$OUT/run1.out" "$OUT/run2.out"; then
    pass=$((pass + 1))
else
    fail=$((fail + 1))
    echo "MODERN_STRING_TEST FAIL determinism"
    diff -u "$OUT/run1.out" "$OUT/run2.out" 2>/dev/null | head -12
fi

printf 'MODERN_STRING_TEST %d %d %d\n' "$cases" "$pass" "$fail"
[ "$fail" -eq 0 ]
