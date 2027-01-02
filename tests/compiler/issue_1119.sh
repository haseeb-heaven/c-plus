#!/bin/sh
# Regression test for defect #1119.
#
# `int *p = &m[1][0] + 1;` must fold the trailing arithmetic into the interior
# offset: the static check rejects `p[2]` (element 6 of a 6-element array) and
# a dynamic subscript gets a runtime guard bounded by the remaining elements.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
T=$(mktemp -d "${TMPDIR:-/tmp}/cplus-issue-1119.XXXXXX")
trap 'rm -rf "$T"' EXIT

if command -v timeout >/dev/null 2>&1; then
  run_timeout() { timeout "$@"; }
else
  run_timeout() { shift; "$@"; }
fi

fail() {
  echo "issue_1119: FAIL ($1)"
  shift
  [ $# -gt 0 ] && tail -8 "$@" 2>/dev/null
  exit 1
}

cd "$T" || fail "setup"

cat > static_oob.cp <<'EOF'
#include <stdio.h>
int main(void) {
  int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int *p = &m[1][0] + 1;
  int v = p[2];
  printf("read %d\n", v);
  return 0;
}
EOF
if run_timeout 60 "$CPLUS" check --strict static_oob.cp >static.log 2>&1; then
  fail "p[2] past the end of m was accepted" static.log
fi
grep -q "CPLUS-BOUNDS.*index 6 reaches past array 'm' via pointer 'p'" \
  static.log || fail "missing folded-offset diagnostic" static.log

cat > control_no_plus.cp <<'EOF'
#include <stdio.h>
int main(void) {
  int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int *p = &m[1][0];
  int v = p[3];
  printf("read %d\n", v);
  return 0;
}
EOF
if run_timeout 60 "$CPLUS" check --strict control_no_plus.cp \
    >control.log 2>&1; then
  fail "control without + 1 was accepted" control.log
fi
grep -q "CPLUS-BOUNDS.*index 6 reaches past array 'm' via pointer 'p'" \
  control.log || fail "control diagnostic changed" control.log

cat > dynamic_oob.cp <<'EOF'
#include <stdio.h>
int main(int argc, char **argv) {
  (void)argv;
  int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int *p = &m[1][0] + 1;
  int k = argc + 2;
  printf("read %d\n", p[k]);
  return 0;
}
EOF
if ! run_timeout 90 "$CPLUS" --no-werror --emit-c dynamic_oob.emit.c \
    --sanitize=none dynamic_oob.cp -o dynamic_oob.bin \
    >dynamic_oob.build.log 2>&1; then
  fail "dynamic_oob: --sanitize=none build failed" dynamic_oob.build.log
fi
grep -q "__cplus_bounds_check" dynamic_oob.emit.c \
  || fail "dynamic_oob: emitted C has no __cplus_bounds_check" dynamic_oob.emit.c
rm -f dynamic_oob.exit
{ ./dynamic_oob.bin x >dynamic_oob.stdout 2>dynamic_oob.stderr; \
  echo $? >dynamic_oob.exit; } 2>/dev/null
rc=$(cat dynamic_oob.exit)
[ "$rc" -ne 0 ] || fail "dynamic_oob: OOB access exited 0" dynamic_oob.stderr
grep -q "C+ error: index .* is outside the bounds of" dynamic_oob.stderr \
  || fail "dynamic_oob: missing C+ bounds diagnostic" dynamic_oob.stderr

cat > inrange.cp <<'EOF'
#include <stdio.h>
int main(int argc, char **argv) {
  (void)argv;
  int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int *p = &m[1][0] + 1;
  int *q = &m[1][0];
  int k = argc - 1;
  printf("%d %d %d %d\n", p[k], p[k + 1], q[k], q[k + 2]);
  return 0;
}
EOF
for flag in "" "--strict"; do
  if ! run_timeout 90 "$CPLUS" $flag --no-werror --sanitize=none inrange.cp \
      -o inrange.bin >inrange.log 2>&1; then
    fail "in-range interior pointer rejected (${flag:-safe})" inrange.log
  fi
  out=$(./inrange.bin)
  [ "$out" = "5 6 4 6" ] || fail "in-range program printed '$out'" inrange.log
done

echo "issue_1119: PASS"
