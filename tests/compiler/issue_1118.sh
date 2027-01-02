#!/bin/sh
# Regression test for defect #1118.
#
# `int (*r)[3][4] = &m[0];` must bound the outer row subscript of `r` by the
# remaining rows of `m`, the same way the `= m` initialiser does.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
T=$(mktemp -d "${TMPDIR:-/tmp}/cplus-issue-1118.XXXXXX")
trap 'rm -rf "$T"' EXIT

if command -v timeout >/dev/null 2>&1; then
  run_timeout() { timeout "$@"; }
else
  run_timeout() { shift; "$@"; }
fi

fail() {
  echo "issue_1118: FAIL ($1)"
  shift
  [ $# -gt 0 ] && tail -8 "$@" 2>/dev/null
  exit 1
}

cd "$T" || fail "setup"

expect_oob() {
  name=$1
  if ! run_timeout 90 "$CPLUS" --no-werror --emit-c "$name.emit.c" \
      --sanitize=none "$name.cp" -o "$name.bin" >"$name.build.log" 2>&1; then
    fail "$name: --sanitize=none build failed" "$name.build.log"
  fi
  grep -q "__cplus_bounds_check" "$name.emit.c" \
    || fail "$name: emitted C has no __cplus_bounds_check" "$name.emit.c"
  rm -f "$name.exit"
  { "./$name.bin" x >"$name.stdout" 2>"$name.stderr"; echo $? >"$name.exit"; } \
    2>/dev/null
  rc=$(cat "$name.exit")
  [ "$rc" -ne 0 ] || fail "$name: OOB row access exited 0" "$name.stderr"
  grep -q "C+ error: index .* is outside the bounds of" "$name.stderr" \
    || fail "$name: missing C+ bounds diagnostic" "$name.stderr"
  grep -q "is outside the bounds of .* (length 2)" "$name.stderr" \
    || fail "$name: diagnostic does not bound the row pointer by 2" "$name.stderr"
}

cat > addr_of_row.cp <<'EOF'
#include <stdio.h>
static int m[2][3][4];
int main(int argc, char **argv) {
  (void)argv;
  int (*r)[3][4] = &m[0];
  int i = argc + 1;
  int v = r[i][0][0];
  printf("read %d\n", v);
  return 0;
}
EOF
expect_oob addr_of_row

cat > direct_row.cp <<'EOF'
#include <stdio.h>
static int m[2][3][4];
int main(int argc, char **argv) {
  (void)argv;
  int (*r)[3][4] = m;
  int i = argc + 1;
  int v = r[i][0][0];
  printf("read %d\n", v);
  return 0;
}
EOF
expect_oob direct_row

cat > inrange.cp <<'EOF'
#include <stdio.h>
int main(int argc, char **argv) {
  (void)argv;
  static int m[2][3][4];
  m[0][2][3] = 9;
  int (*r)[3][4] = &m[0];
  int i = argc - 1;
  int (*r2)[3][4] = &m[1];
  int j = argc - 1;
  printf("%d %d\n", r[i][2][3], r2[j][0][0]);
  return 0;
}
EOF
for flag in "" "--strict"; do
  if ! run_timeout 90 "$CPLUS" $flag --no-werror --sanitize=none inrange.cp \
      -o inrange.bin >inrange.log 2>&1; then
    fail "in-range row pointer rejected (${flag:-safe})" inrange.log
  fi
  out=$(./inrange.bin)
  [ "$out" = "9 0" ] || fail "in-range program printed '$out'" inrange.log
done

cat > tail_row.cp <<'EOF'
#include <stdio.h>
static int m[2][3][4];
int main(int argc, char **argv) {
  (void)argv;
  int (*r)[3][4] = &m[1];
  int i = argc - 1;
  int v = r[i][0][0];
  printf("read %d\n", v);
  return 0;
}
EOF
if ! run_timeout 90 "$CPLUS" --no-werror --emit-c tail_row.emit.c \
    --sanitize=none tail_row.cp -o tail_row.bin >tail_row.build.log 2>&1; then
  fail "tail_row build failed" tail_row.build.log
fi
grep -q "__cplus_bounds_check" tail_row.emit.c \
  || fail "tail_row: emitted C has no __cplus_bounds_check" tail_row.emit.c
rm -f tail_row.exit
{ ./tail_row.bin x >tail_row.stdout 2>tail_row.stderr; echo $? >tail_row.exit; } \
  2>/dev/null
rc=$(cat tail_row.exit)
[ "$rc" -ne 0 ] || fail "tail_row: OOB row access exited 0" tail_row.stderr
grep -q "is outside the bounds of .* (length 1)" tail_row.stderr \
  || fail "tail_row: diagnostic does not bound the row pointer by 1" tail_row.stderr

echo "issue_1118: PASS"
