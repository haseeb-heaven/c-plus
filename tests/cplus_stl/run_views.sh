#!/bin/sh
# C+ STL views gate: builds and runs the four examples/cplus_stl snippets under
# the no-heap policy with the hardened libc archive, compares stdout to the
# checked-in goldens byte-for-byte, and rejects cplus_new in user source.
# POSIX sh only; bounded timeouts; no failure is masked.
# Prints: CPLUS_STL_VIEWS <cases> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SOURCE_REL=examples/cplus_stl
GOLDEN_DIR="$SCRIPT_DIR/expected"

if [ -n "${CPLUS_BIN:-}" ]; then
  COMPILER=$CPLUS_BIN
elif [ -n "${CPLUS_BUILD_ROOT:-}" ]; then
  COMPILER=$CPLUS_BUILD_ROOT/build-alpha/c+
elif [ -x "$ROOT_DIR/build/c+" ]; then
  COMPILER=$ROOT_DIR/build/c+
else
  COMPILER=$ROOT_DIR/build-alpha/c+
fi
CPLUS_LIB=${CPLUS_LIB:-$ROOT_DIR/build/libc/libcplus_hardened.a}

total=16
if [ ! -x "$COMPILER" ] || [ ! -f "$CPLUS_LIB" ]; then
  echo "CPLUS_STL_VIEWS FAIL prerequisite compiler=$COMPILER lib=$CPLUS_LIB" >&2
  echo "CPLUS_STL_VIEWS $total 0 $total"
  exit 1
fi
case "$COMPILER" in
  /*) ;;
  *) COMPILER=$(CDPATH= cd -- "$(dirname -- "$COMPILER")" && pwd)/$(basename -- "$COMPILER") ;;
esac

WORK_DIR=${TMPDIR:-/tmp}/cplus_stl_views_$$
mkdir -p "$WORK_DIR" || exit 2
trap 'rm -rf "$WORK_DIR"' EXIT HUP INT TERM

cd "$ROOT_DIR" || exit 2
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
. "$ROOT_DIR/scripts/portable_timeout.sh"
unset SDKROOT
unset CPLUS_CLANG
LC_ALL=C; export LC_ALL

pass=0; fail=0
note() { echo "CPLUS_STL_VIEWS note $*" >&2; }
ck() {
  if [ "$1" -eq 0 ]; then pass=$((pass + 1)); else fail=$((fail + 1)); fi
}

for name in string_arena string_methods string_view_methods string_span_borrow; do
  src="$SOURCE_REL/$name.cp"
  exp="$GOLDEN_DIR/$name.out"
  bin="$WORK_DIR/$name.bin"
  out="$WORK_DIR/$name.out"
  err="$WORK_DIR/$name.err"
  log="$WORK_DIR/$name.log"

  if [ ! -f "$src" ] || [ ! -f "$exp" ]; then
    note "$name missing source or golden"
    ck 1; ck 1; ck 1; ck 1
    continue
  fi

  # Gate 1: no-heap build must succeed with a completely quiet diagnostic log.
  if timeout 300 "$COMPILER" "$src" --default --no-werror \
        --sanitize=none -DCPLUS_NO_HEAP -I. -o "$bin" -- "$CPLUS_LIB" \
        >"$log" 2>&1; then
    if [ -s "$log" ]; then
      note "$name build emitted diagnostics"
      head -8 "$log" >&2
      ck 1
    else
      ck 0
    fi
  else
    note "$name build failed"
    tail -12 "$log" >&2
    ck 1
  fi

  # Gate 2: bounded run, clean stderr.
  rc=125
  if [ -x "$bin" ]; then
    timeout 30 "$bin" >"$out" 2>"$err"
    rc=$?
  fi
  if [ "$rc" -eq 0 ] && [ ! -s "$err" ]; then
    ck 0
  else
    note "$name run failed rc=$rc"
    head -8 "$err" >&2
    ck 1
  fi

  # Gate 3: byte-for-byte golden comparison.
  if [ "$rc" -eq 0 ] && cmp -s "$out" "$exp"; then
    ck 0
  else
    note "$name golden mismatch"
    diff "$exp" "$out" >&2 || :
    ck 1
  fi

  # Gate 4: user source must not use the internal allocation primitive.
  if grep -q 'cplus_new' "$src"; then
    note "$name uses cplus_new in user source"
    ck 1
  else
    ck 0
  fi
done

printf 'CPLUS_STL_VIEWS %d %d %d\n' "$total" "$pass" "$fail"
[ "$fail" -eq 0 ]
