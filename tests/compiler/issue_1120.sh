#!/bin/sh
# Regression test for defect #1120.
#
# A one-past pointer selected through a conditional expression must keep its
# one-past fact: dereferencing it is rejected, both through a named pointer
# and directly, while in-range conditional pointers stay accepted.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
T=$(mktemp -d "${TMPDIR:-/tmp}/cplus-issue-1120.XXXXXX")
trap 'rm -rf "$T"' EXIT

if command -v timeout >/dev/null 2>&1; then
  run_timeout() { timeout "$@"; }
else
  run_timeout() { shift; "$@"; }
fi

fail() {
  echo "issue_1120: FAIL ($1)"
  shift
  [ $# -gt 0 ] && tail -8 "$@" 2>/dev/null
  exit 1
}

cd "$T" || fail "setup"

cat > conditional_ptr.cp <<'EOF'
#include <stdio.h>
int main(void) {
  int a[4] = {1, 2, 3, 4};
  int *p = 1 ? &a[4] : &a[0];
  int v = *p;
  printf("read %d\n", v);
  return 0;
}
EOF
if run_timeout 60 "$CPLUS" check --strict conditional_ptr.cp \
    >conditional_ptr.log 2>&1; then
  fail "conditional one-past pointer deref was accepted" conditional_ptr.log
fi
grep -q "CPLUS-BOUNDS.*index 4 reaches past array 'a' via pointer 'p'" \
  conditional_ptr.log || fail "missing conditional one-past diagnostic" \
  conditional_ptr.log

cat > direct_deref.cp <<'EOF'
#include <stdio.h>
int main(void) {
  int a[4] = {1, 2, 3, 4};
  int v = *(1 ? &a[4] : &a[0]);
  printf("read %d\n", v);
  return 0;
}
EOF
if run_timeout 60 "$CPLUS" check --strict direct_deref.cp >direct_deref.log \
    2>&1; then
  fail "direct conditional one-past deref was accepted" direct_deref.log
fi
grep -q "CPLUS-BOUNDS\|CPLUS-SAFE-BOUNDS" direct_deref.log \
  || fail "missing direct conditional diagnostic" direct_deref.log

cat > inrange.cp <<'EOF'
#include <stdio.h>
int main(int argc, char **argv) {
  (void)argv;
  int a[4] = {10, 20, 30, 40};
  int c = argc - 1;
  int *p = c ? &a[1] : &a[2];
  int v = p[0] + p[1];
  int *one = 1 ? &a[4] : &a[1];
  if (one != a + 4) return 1;
  if (!(p >= a && p < a + 4)) return 2;
  printf("%d\n", v);
  return 0;
}
EOF
for flag in "" "--strict"; do
  if ! run_timeout 90 "$CPLUS" $flag --no-werror --sanitize=none inrange.cp \
      -o inrange.bin >inrange.log 2>&1; then
    fail "in-range conditional pointer rejected (${flag:-safe})" inrange.log
  fi
  out=$(./inrange.bin)
  [ "$out" = "70" ] || fail "in-range program printed '$out'" inrange.log
done

echo "issue_1120: PASS"
