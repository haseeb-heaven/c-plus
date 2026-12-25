#!/bin/sh
# WASM/browser gate (issue #441). Runs the committed WASM compiler and sandbox
# tests and verifies the committed bundle still matches the compiler sources.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$ROOT" || exit 2
rc=0
node website/tests/compiler-wasm.test.mjs || rc=1
node website/tests/compiler-wasm-sandbox.test.mjs || rc=1
./website/playground/cplus-wasm/build.sh --check || rc=1
exit "$rc"
