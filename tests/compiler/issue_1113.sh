#!/bin/sh
# Regression test for #1113: an unbraced range-for body that is itself a
# compound control statement (`if`, `if/else`, `while ... break`, `switch`,
# nested `for`) must count as one loop-body statement, so the statement that
# follows the loop stays outside it.  A braced body is the control.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
T=$(mktemp -d "${TMPDIR:-/tmp}/cplus-issue-1113.XXXXXX")
trap 'rm -rf "$T"' EXIT

if command -v timeout >/dev/null 2>&1; then
  run_timeout() { timeout "$@"; }
else
  run_timeout() { shift; "$@"; }
fi

fail() {
  echo "issue_1113: FAIL ($1)"
  shift
  [ $# -gt 0 ] && tail -12 "$@" 2>/dev/null
  exit 1
}

cd "$T" || fail setup

# check <name> <body> <expected output>
# `body` is the range-for statement; a printf after the loop is only reached
# once when the loop body is closed in the right place.
check() {
  name=$1
  body=$2
  want=$3
  cat > "$name.cp" <<EOF
#include <stdio.h>

int main(void) {
    int arr[3] = {1, 2, 3};
    int sum = 0;
    $body
    printf("sum=%d\\n", sum);
    return 0;
}
EOF
  for mode in default strict; do
    if [ "$mode" = strict ]; then
      extra=--strict
    else
      extra=
    fi
    if ! run_timeout 60 "$CPLUS" $extra --no-werror "$name.cp" -O0 \
        --sanitize=none -o "$name.$mode" >"$name.$mode.log" 2>&1; then
      fail "$name ($mode): compilation failed" "$name.$mode.log"
    fi
    out=$(./"$name.$mode") || fail "$name ($mode): program exited nonzero"
    [ "$out" = "$want" ] ||
      fail "$name ($mode): printed '$out', want '$want'"
  done
}

check if_body \
  'for (int x : arr) if (x > 1) { sum += x; }' \
  'sum=5'
check if_else_body \
  'for (int x : arr) if (x > 1) { sum += x; } else { sum += 10; }' \
  'sum=15'
check else_if_body \
  'for (int x : arr) if (x > 2) { sum += 100; } else if (x == 2) { sum += 20; } else { sum += 1; }' \
  'sum=121'
check while_break_body \
  'for (int x : arr) while (x > 1) { sum += x; break; }' \
  'sum=5'
check switch_body \
  'for (int x : arr) switch (x) { case 2: sum += 20; break; default: sum += 1; break; }' \
  'sum=22'
check nested_range_for_body \
  'for (int x : arr) for (int y : arr) sum += x * y;' \
  'sum=36'
check braced_control \
  'for (int x : arr) { if (x > 1) { sum += x; } }' \
  'sum=5'

echo "issue_1113: PASS"
exit 0
