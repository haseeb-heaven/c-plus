#!/bin/sh
# Goose-style memory facade proof. Prints: GOOSE_MEM_TEST <cases> <pass> <fail>.
# Additive issue #252 evidence: VM-backed scratch stack + nested one-store scopes.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
cd "$ROOT" || exit 2
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
unset SDKROOT
unset CPLUS_CLANG
D=tests/stdlib/cplus_stack
pass=0; fail=0; cases=0
if ! timeout 300 ./build/c+ build "$D/test.cp" --default --no-werror --sanitize=none \
      -I. -o "$D/test" -- build/libc/libcplus_hardened.a >"$D/build.log" 2>&1; then
    echo "GOOSE_MEM_TEST FAIL build"; tail -6 "$D/build.log"; exit 1
fi
timeout 30 "$D/test" >"$D/out" 2>"$D/err" || { echo "GOOSE_MEM_TEST FAIL run"; cat "$D/out"; exit 1; }
cases=$((cases + 1))
if grep -qF 'GOOSE_MEM 0' "$D/out" && [ ! -s "$D/err" ]; then pass=$((pass + 1));
else fail=$((fail + 1)); echo "GOOSE_MEM_TEST FAIL output"; cat "$D/out"; fi
cases=$((cases + 1))
if timeout 300 ./build/c+ build "$D/vm_scope.cp" --default --no-werror --sanitize=none \
      -I. -o "$D/vm_scope" -- build/libc/libcplus_hardened.a >"$D/vm_scope.build.log" 2>&1 \
      && timeout 30 "$D/vm_scope" >"$D/vm_scope.out" 2>"$D/vm_scope.err" \
      && grep -qF 'VM_SCOPE 0' "$D/vm_scope.out" && [ ! -s "$D/vm_scope.err" ]; then
    pass=$((pass + 1))
else
    fail=$((fail + 1)); echo "GOOSE_MEM_TEST FAIL vm_scope"; tail -6 "$D/vm_scope.build.log"; cat "$D/vm_scope.out" "$D/vm_scope.err" 2>/dev/null
fi
echo "GOOSE_MEM_TEST $cases $pass $fail"
[ "$fail" -eq 0 ]
