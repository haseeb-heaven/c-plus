#!/bin/sh
# Issue #252 data-stack regression: scope reclamation + stable handles.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
cd "$ROOT" || exit 2
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
unset SDKROOT
unset CPLUS_CLANG
D=tests/compiler/issue252_datastack
CPLUS=${CPLUS_BIN:-./build/c+}

if ! timeout 300 "$CPLUS" build "$D/test.cp" --default --no-werror \
      --sanitize=none -I. -o "$D/test" -- build/libc/libcplus_hardened.a \
      >"$D/build.log" 2>&1; then
    echo "ISSUE252_TEST FAIL build"
    tail -8 "$D/build.log"
    exit 1
fi
if ! timeout 30 "$D/test" >"$D/out" 2>"$D/err"; then
    echo "ISSUE252_TEST FAIL run"
    cat "$D/out" "$D/err"
    exit 1
fi
if grep -qF 'ISSUE252 0' "$D/out" && [ ! -s "$D/err" ]; then
    echo "ISSUE252_TEST 1 1 0"
    exit 0
fi
echo "ISSUE252_TEST 1 0 1"
cat "$D/out" "$D/err"
exit 1
