#!/bin/sh
# Regression test for defect #1116.
#
# The runtime bounds guard must be bound to the object a subscript actually
# names: a pointer shadowing an outer array of the same name, or a struct
# member array sharing the name, must use its own extent instead of borrowing
# the same-named outer array's length.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
T=$(mktemp -d "${TMPDIR:-/tmp}/cplus-issue-1116.XXXXXX")
trap 'rm -rf "$T"' EXIT

if command -v timeout >/dev/null 2>&1; then
  run_timeout() { timeout "$@"; }
else
  run_timeout() { shift; "$@"; }
fi

fail() {
  echo "issue_1116: FAIL ($1)"
  shift
  [ $# -gt 0 ] && tail -8 "$@" 2>/dev/null
  exit 1
}

cd "$T" || fail "setup"

expect_oob() {
  name=$1
  want=$2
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
  [ "$rc" -ne 0 ] || fail "$name: OOB access exited 0" "$name.stderr"
  grep -q "C+ error: index .* is outside the bounds of" "$name.stderr" \
    || fail "$name: missing C+ bounds diagnostic" "$name.stderr"
  grep -q "$want" "$name.stderr" \
    || fail "$name: diagnostic does not contain '$want'" "$name.stderr"
}

cat > shadow_pointer.cp <<'EOF'
#include <stdio.h>
struct Box { int slot[2]; };
int main(int argc, char **argv) {
  (void)argv;
  int slot[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  {
    struct Box box = {{11, 22}};
    int *slot = box.slot;
    int i = argc + 3;
    int v = slot[i];
    printf("read %d\n", v);
  }
  return 0;
}
EOF
expect_oob shadow_pointer "'slot' (length 2)"

cat > member_access.cp <<'EOF'
#include <stdio.h>
struct Box { int slot[2]; };
int main(int argc, char **argv) {
  (void)argv;
  int slot[8] = {0};
  struct Box box = {{11, 22}};
  int i = argc + 3;
  printf("%d\n", box.slot[i]);
  return 0;
}
EOF
expect_oob member_access "'slot' (length 2)"

cat > outer_array.cp <<'EOF'
#include <stdio.h>
int main(int argc, char **argv) {
  (void)argv;
  int slot[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  int i = argc + 7;
  printf("%d\n", slot[i]);
  return 0;
}
EOF
expect_oob outer_array "'slot' (length 8)"

cat > inrange.cp <<'EOF'
#include <stdio.h>
struct Box { int slot[2]; };
int main(int argc, char **argv) {
  (void)argv;
  int slot[8] = {1, 2, 3, 4, 5, 6, 7, 8};
  struct Box box = {{11, 22}};
  int i = argc + 3;
  int v = slot[i];
  {
    int *slot = box.slot;
    int j = argc - 1;
    v += slot[j];
  }
  printf("%d %d\n", v, box.slot[argc - 1]);
  return 0;
}
EOF
for flag in "" "--strict"; do
  if ! run_timeout 90 "$CPLUS" $flag --no-werror --sanitize=none inrange.cp \
      -o inrange.bin >inrange.log 2>&1; then
    fail "in-range program rejected (${flag:-safe})" inrange.log
  fi
  out=$(./inrange.bin)
  [ "$out" = "16 11" ] || fail "in-range program printed '$out'" inrange.log
done

echo "issue_1116: PASS"
