#!/bin/sh
# Fuzz smoke gate wrapper (issue #441). Every harness referenced by the gate
# must exist; a missing harness is UNSUPPORTED (exit 4), never a silent pass.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
for bin in "${FUZZ_BIN:-$ROOT/build/cplus_frontend_fuzz}" \
           "${TYPE_FUZZ_BIN:-$ROOT/build/cplus_typechecker_fuzz}" \
           "${SAN_FUZZ_BIN:-$ROOT/build-fuzz-asan/cplus_frontend_fuzz}"; do
  if [ ! -x "$bin" ]; then
    echo "UNSUPPORTED: required fuzz harness not built: $bin"
    exit 4
  fi
done
CPLUS_BIN="${CPLUS_BIN:-$ROOT/build/c+}" sh "$ROOT/tests/compiler/fuzz/run_ci.sh"
