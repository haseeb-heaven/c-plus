#!/bin/sh
# C+ syntax gate for vector_string, the C+ spelling of vector<string>.
# POSIX sh only; no Python.  Builds C+_064_SplitWhitespace.cp with the C+
# driver under the default warnings policy, runs it, and compares stdout to
# the golden file in expected_split_words/.  No warning is suppressed.
# Prints: CPLUS_SYNTAX_SPLIT_WORDS <cases> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE_REL=examples/cplus_syntax
GOLDEN_DIR="$SCRIPT_DIR/expected_split_words"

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
  echo "CPLUS_SYNTAX_SPLIT_WORDS FAIL compiler not found: $COMPILER" >&2
  echo "CPLUS_SYNTAX_SPLIT_WORDS 1 0 1"
  exit 1
fi
case "$COMPILER" in
  /*) ;;
  *) COMPILER=$(CDPATH= cd -- "$(dirname -- "$COMPILER")" && pwd)/$(basename -- "$COMPILER") ;;
esac

WORK_DIR=${TMPDIR:-/tmp}/cplus_syntax_split_words_$$
mkdir -p "$WORK_DIR" || exit 2
trap 'rm -rf "$WORK_DIR"' EXIT HUP INT TERM

cd "$ROOT_DIR" || exit 2

total=0
pass=0
fail=0
note() { echo "CPLUS_SYNTAX_SPLIT_WORDS note $*" >&2; }

name=064_SplitWhitespace
total=$((total + 1))
src="$SOURCE_REL/C+_$name.cp"
exp="$GOLDEN_DIR/C+_$name.out"
bin="$WORK_DIR/$name.bin"
out="$WORK_DIR/$name.out"
log="$WORK_DIR/$name.log"

if [ ! -f "$src" ] || [ ! -f "$exp" ]; then
  note "$name missing source or golden"
  fail=$((fail + 1))
else
  if ! "$COMPILER" "$src" --default --sanitize=none -I. \
        -o "$bin" >"$log" 2>&1; then
    note "$name build failed"
    tail -6 "$log" >&2
    fail=$((fail + 1))
  else
    "$bin" >"$out" 2>"$log"
    rc=$?
    if [ "$rc" -ne 0 ] || [ -s "$log" ]; then
      note "$name run failed rc=$rc"
      tail -6 "$log" >&2
      fail=$((fail + 1))
    elif cmp -s "$out" "$exp"; then
      pass=$((pass + 1))
    else
      note "$name golden mismatch"
      diff "$exp" "$out" >&2 || :
      fail=$((fail + 1))
    fi
  fi
fi

echo "CPLUS_SYNTAX_SPLIT_WORDS $total $pass $fail"
[ "$fail" -eq 0 ]
