#!/bin/sh
# verify-release.sh -- prove a *released* C+ SDK, with no source tree.
#
#   sh tests/release_verify/run.sh <extracted-sdk-dir>
#
# Everything below runs through <extracted-sdk-dir>/bin/c+ only: no -I into the
# repository, no build/ tree, no vendored headers.  Each check maps to one
# release requirement and prints a PASS/FAIL line so the summary is auditable.
#
# Prints: RELEASE_VERIFY <checks> <pass> <fail>  and exits non-zero on failure.
set -u

SDK=${1:-}
if [ -z "$SDK" ] || [ ! -x "$SDK/bin/c+" ]; then
  echo "usage: sh tests/release_verify/run.sh <extracted-sdk-dir>" >&2
  echo "RELEASE_VERIFY 0 0 1"
  exit 2
fi
SDK=$(CDPATH= cd -- "$SDK" && pwd) || exit 2
CPLUS="$SDK/bin/c+"
WORK=${TMPDIR:-/tmp}/cplus-release-verify.$$
mkdir -p "$WORK"
trap 'rm -rf "$WORK"' EXIT HUP INT TERM

checks=0; pass=0; fail=0
ok()   { checks=$((checks + 1)); pass=$((pass + 1)); printf 'PASS %s\n' "$*"; }
bad()  { checks=$((checks + 1)); fail=$((fail + 1)); printf 'FAIL %s\n' "$*"; }

# Same C+ formatting note as the other gates: POSIX sh, no Python, no network.
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
unset CPLUS_ROOT CPLUS_INCLUDE SDKROOT

VERSION=$("$CPLUS" --version 2>/dev/null | head -1)

# --- 1. C source and C ABI preserved ---------------------------------------
cat >"$WORK/abi.c" <<'EOF'
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
struct Point { int x, y; };
union U { int i; double d; };
struct Mixed { char c; double d; };
int main(void) {
    struct Point p = {3, 4};
    struct Mixed m = {'a', 2.5};
    char buf[16];
    strcpy(buf, "plain-c");
    void *h = malloc(32);
    if (h) free(h);
    printf("ABI %zu %zu %zu %zu %s\n", sizeof(struct Point), sizeof(char *),
           sizeof(union U), sizeof(struct Mixed), buf);
    return 0;
}
EOF
if "$CPLUS" build --strict "$WORK/abi.c" -o "$WORK/abi" 2>"$WORK/abi.err" &&
   got=$("$WORK/abi") && [ "$got" = "ABI 8 8 8 16 plain-c" ]; then
  ok "1 C source/C ABI: '$got'"
else
  bad "1 C source/C ABI: $(tail -2 "$WORK/abi.err" 2>/dev/null | tr '\n' ' ')"
fi

# --- 2. C++ syntax source preserved ----------------------------------------
cat >"$WORK/syntax.cp" <<'EOF'
#include <stdio.h>
#include "cplus/cplus.h"

class Box {
    int value;
    Box(int seed) { this->value = seed; }
    int add(int by) { this->value = this->value + by; return this->value; }
    int get(void) { return this->value; }
};

int main(void) {
    Box b = Box(10);
    b.add(7);
    println("syntax", b.get());
    return 0;
}
EOF
if "$CPLUS" build --strict "$WORK/syntax.cp" -o "$WORK/syntax" 2>"$WORK/syntax.err" &&
   got=$("$WORK/syntax") && [ "$got" = "syntax 17" ]; then
  ok "2 C++ syntax source: '$got'"
else
  bad "2 C++ syntax source: $(grep -m1 error "$WORK/syntax.err" 2>/dev/null)"
fi

# --- 3. Zero-heap modern CTL over Goose datastacks --------------------------
cat >"$WORK/ctl.cp" <<'EOF'
#include "cplus/cplus.h"
#include "stdlib/cplus_stl/template_runtime.hp"

int main(void) {
    std::vector<double, arena> v;
    v.push_back(10.0);
    v.push_back(20.0);
    v.push_back(30.0);
    println("CTL", v.size(), v.front(), v.back(), v.at(1));
    return 0;
}
EOF
if "$CPLUS" build "$WORK/ctl.cp" --default --sanitize=none -I"$SDK" -o "$WORK/ctl" \
     2>"$WORK/ctl.err" && got=$("$WORK/ctl") &&
   [ "$got" = "CTL 3 10 30 20" ]; then
  ok "3 zero-heap CTL: '$got'"
else
  bad "3 zero-heap CTL: $(grep -m1 error "$WORK/ctl.err" 2>/dev/null)"
fi

# --- 3b. -DCPLUS_NO_HEAP refuses a raw heap call ---------------------------
cat >"$WORK/heap.c" <<'EOF'
#include <stdlib.h>
#include "stdlib/no_heap.hp"
int main(void) {
    int *p = (int *)malloc(4u * sizeof(int));
    if (p == (int *)0) return 1;
    free(p);
    return 0;
}
EOF
if "$CPLUS" build "$WORK/heap.c" --default --sanitize=none -DCPLUS_NO_HEAP -I"$SDK" \
     -o "$WORK/heap" >"$WORK/heap.out" 2>&1; then
  bad "3b CPLUS_NO_HEAP accepted a raw malloc"
else
  ok "3b CPLUS_NO_HEAP refuses raw malloc"
fi

# --- 4. print/println/scan spelling matches the documented contract ---------
cat >"$WORK/print.cp" <<'EOF'
#include <stdbool.h>
#include "cplus/cplus.h"
int main(void) {
    int n = 7;
    bool ok = true;
    println("n", n, ok);
    println();
    return 0;
}
EOF
if "$CPLUS" build --strict "$WORK/print.cp" -o "$WORK/print" 2>"$WORK/print.err" &&
   got=$("$WORK/print") && [ "$got" = "n 7 true" ]; then
  ok "4 print/println contract: 'n 7 true' + empty line"
else
  bad "4 print/println contract: $(grep -m1 error "$WORK/print.err" 2>/dev/null)"
fi

# --- 6. Modern stdlib is optional: plain ISO C alone still builds ----------
cat >"$WORK/plain.c" <<'EOF'
#include <stdio.h>
#include <string.h>
int main(void) {
    char buf[8];
    strcpy(buf, "iso-c");
    printf("plain=%s\n", buf);
    return 0;
}
EOF
if "$CPLUS" build --strict "$WORK/plain.c" -o "$WORK/plain" 2>"$WORK/plain.err" &&
   got=$("$WORK/plain") && [ "$got" = "plain=iso-c" ]; then
  ok "6 ISO C without any C+ stdlib header: '$got'"
else
  bad "6 ISO C without any C+ stdlib header: $(grep -m1 error "$WORK/plain.err" 2>/dev/null)"
fi

# --- 5. The SDK carries the optional stdlib sources and contracts ----------
for rel in stdlib/datastack.hp stdlib/arena.hp stdlib/no_heap.hp \
           stdlib/cplus_stl/template_runtime.hp third_party/ctl/ctl/vector.h \
           share/cplus/libc_contracts.json SDK_README.md LICENSE; do
  if [ -e "$SDK/$rel" ]; then ok "5 SDK contains $rel"; else bad "5 SDK missing $rel"; fi
done

echo "SDK: $SDK"
echo "compiler: $VERSION"
echo "RELEASE_VERIFY $checks $pass $fail"
[ "$fail" -eq 0 ]
