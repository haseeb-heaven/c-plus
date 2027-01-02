#!/bin/sh
# Regression test for defect #1117.
#
# Dereferencing a tracked one-past pointer must be rejected in both the `*p`
# and the parenthesized `*(p)` spelling; a valid interior pointer stays
# accepted.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
T=$(mktemp -d "${TMPDIR:-/tmp}/cplus-issue-1117.XXXXXX")
trap 'rm -rf "$T"' EXIT

if command -v timeout >/dev/null 2>&1; then
  run_timeout() { timeout "$@"; }
else
  run_timeout() { shift; "$@"; }
fi

fail() {
  echo "issue_1117: FAIL ($1)"
  shift
  [ $# -gt 0 ] && tail -8 "$@" 2>/dev/null
  exit 1
}

cd "$T" || fail "setup"

for form in "int v = *p;" "int v = *(p);"; do
  tag=bare
  [ "$form" = "int v = *(p);" ] && tag=paren
  cat > "oob_$tag.cp" <<EOF
#include <stdio.h>
int main(void) {
  int a[4] = {1, 2, 3, 4};
  int *p = &a[4];
  $form
  printf("read %d\n", v);
  return 0;
}
EOF
  if run_timeout 60 "$CPLUS" check --strict "oob_$tag.cp" \
      >"oob_$tag.log" 2>&1; then
    fail "$tag: one-past dereference was accepted" "oob_$tag.log"
  fi
  grep -q "CPLUS-BOUNDS.*index 4 reaches past array 'a' via pointer 'p'" \
    "oob_$tag.log" \
    || fail "$tag: missing one-past diagnostic" "oob_$tag.log"
done

cat > inrange.cp <<'EOF'
#include <stdio.h>
int main(void) {
  int a[4] = {1, 2, 3, 4};
  int *p = &a[2];
  int v = *p + *(p);
  int *one = &a[4];
  if (one != a + 4) return 1;
  printf("%d\n", v);
  return 0;
}
EOF
if ! run_timeout 60 "$CPLUS" check --strict inrange.cp >check.log 2>&1; then
  fail "valid parenthesized deref rejected by check --strict" check.log
fi
if ! run_timeout 90 "$CPLUS" --strict --no-werror --sanitize=none \
    inrange.cp -o inrange.bin >build.log 2>&1; then
  fail "valid parenthesized deref rejected by strict build" build.log
fi
out=$(./inrange.bin)
[ "$out" = "6" ] || fail "valid program printed '$out'"

echo "issue_1117: PASS"
