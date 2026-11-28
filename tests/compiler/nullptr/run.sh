#!/bin/sh
# Focused regression suite for the C+ null-pointer keywords.
#
# Covers:
#   * `int *p = nullptr;` and `int *p = NULL;`
#   * pointer comparison against nullptr and NULL
#   * passing nullptr / NULL to a nullable pointer parameter
#   * nullptr accepted inside a stdlib `.hp` facade header
#   * lowered C uses the C null pointer constant and keeps NULL unchanged
#   * null-assignment/dereference diagnostics are still emitted
#   * both modern C+ and --legacy-C build and run every positive fixture
#
# Usage: CPLUS_BIN=/path/to/c+ sh tests/compiler/nullptr/run.sh
set -u

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
HERE="$ROOT/tests/compiler/nullptr"
BUILD=${CPLUS_BUILD:-}
if [ -z "$BUILD" ]; then
  for candidate in "$ROOT/build-nullptr" "$ROOT/build-local" \
                   "$ROOT/build-verify" "$ROOT/build-final" "$ROOT/build"; do
    if [ -x "$candidate/c+" ]; then BUILD=$candidate; break; fi
  done
fi
[ -n "$BUILD" ] || BUILD=$ROOT/build
CPLUS=${CPLUS_BIN:-$BUILD/c+}
[ -x "$CPLUS" ] || { echo "FATAL: C+ compiler not found at $CPLUS" >&2; exit 2; }

WORK=${TMPDIR:-/tmp}/cplus-nullptr-$$
mkdir -p "$WORK" || exit 2
trap 'rm -rf "$WORK"' EXIT INT TERM
CP="env -u SDKROOT"
fail() { echo "FAIL: $*" >&2; exit 1; }

# --- positive fixtures: modern C+ and --legacy-C --------------------------
for src in "$HERE"/0[1-5]_*.c "$HERE"/0[1-5]_*.cp; do
  [ -e "$src" ] || continue
  name=$(basename "$src"); name=${name%.c}; name=${name%.cp}
  expected="$HERE/$name.expected"
  [ -f "$expected" ] || fail "$name: missing .expected file"

  $CP "$CPLUS" build --no-werror --sanitize=none "$src" \
      -o "$WORK/$name.modern" >"$WORK/$name.modern.build.log" 2>&1 ||
      { cat "$WORK/$name.modern.build.log" >&2; fail "$name: modern build failed"; }
  "$WORK/$name.modern" >"$WORK/$name.modern.out" 2>"$WORK/$name.modern.err" ||
      fail "$name: modern run failed"
  diff -u "$expected" "$WORK/$name.modern.out" >"$WORK/$name.modern.diff" 2>&1 ||
      fail "$name: modern stdout mismatch"

  $CP "$CPLUS" build --legacy-c --sanitize=none "$src" \
      -o "$WORK/$name.legacy" >"$WORK/$name.legacy.build.log" 2>&1 ||
      { cat "$WORK/$name.legacy.build.log" >&2; fail "$name: --legacy-C build failed"; }
  "$WORK/$name.legacy" >"$WORK/$name.legacy.out" 2>"$WORK/$name.legacy.err" ||
      fail "$name: --legacy-C run failed"
  diff -u "$expected" "$WORK/$name.legacy.out" >"$WORK/$name.legacy.diff" 2>&1 ||
      fail "$name: --legacy-C stdout mismatch"
  echo "  ok   $name (modern C+ and --legacy-C)"
done

# --- lowering: nullptr -> C null pointer constant, NULL untouched ---------
$CP "$CPLUS" build --no-werror --sanitize=none --emit-c "$WORK/lowered.c" \
    "$HERE/01_decl_nullptr.c" -o "$WORK/lowered.bin" \
    >"$WORK/lowered.build.log" 2>&1 ||
    { cat "$WORK/lowered.build.log" >&2; fail "lowering build failed"; }
grep -Fq 'int *p = ((void*)0);' "$WORK/lowered.c" ||
    fail "nullptr was not lowered to the C null pointer constant"
grep -Fq 'p == NULL' "$WORK/lowered.c" ||
    fail "NULL from <stddef.h> was not preserved"
# Ignore #line directives: the fixture path itself contains "nullptr".
if grep -v '^#line ' "$WORK/lowered.c" | grep -Fq 'nullptr'; then
  fail "raw nullptr leaked into generated C"
fi
echo "  ok   lowering emits ((void*)0) and preserves NULL"

# --- exact task probe ------------------------------------------------------
PROBE="$HERE/07_probe.c"
$CP "$CPLUS" build --no-werror --sanitize=none "$PROBE" \
    -o "$WORK/probe.bin" >"$WORK/probe.build.log" 2>&1 ||
    { cat "$WORK/probe.build.log" >&2; fail "probe build failed"; }
"$WORK/probe.bin" || fail "probe returned non-zero"
echo "  ok   nullptr/NULL probe builds and runs"

# --- null-assignment diagnostics are still available ----------------------
NEG="$HERE/06_null_deref.c"
if $CP "$CPLUS" check --strict "$NEG" >"$WORK/neg.log" 2>&1; then
  cat "$WORK/neg.log" >&2
  fail "null assignment / dereference fixture was accepted"
fi
needle=$(cat "$HERE/06_null_deref.err")
grep -Fq "$needle" "$WORK/neg.log" ||
    fail "expected diagnostic '$needle' is missing"
echo "  ok   null assignment diagnostic still emitted under --strict"

echo "nullptr keyword regression: PASS"
