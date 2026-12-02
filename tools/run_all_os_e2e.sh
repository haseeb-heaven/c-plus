#!/usr/bin/env bash
# Unified automated verification: C+ core, migration, samples, GUI, ABI, e2e, OpenQodex.
# Sets a deterministic PATH and CPLUS_CLANG/CPLUS_BIN for the current session.
set -uo pipefail
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd) || exit 2
cd "$ROOT" || exit 2

# Deterministic toolchain PATH (no host-specific hard-coded compiler paths).
export PATH="/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:$HOME/.cargo/bin:$HOME/.local/bin:$PATH"
export CPLUS_CLANG=${CPLUS_CLANG:-/usr/bin/clang}

# C+ compiler: build/c+ is the documented layout (README/CI/SDK install);
# build-alpha/c+ remains only as a legacy fallback in local checkouts.
if [ -n "${CPLUS_BIN:-}" ]; then
  :
elif [ -x "$ROOT/build/c+" ]; then
  export CPLUS_BIN="$ROOT/build/c+"
elif [ -x "$ROOT/build-alpha/c+" ]; then
  export CPLUS_BIN="$ROOT/build-alpha/c+"
else
  export CPLUS_BIN="$ROOT/build/c+"
fi

# CTest trees that exist, newest layout first.
if [ -x "$ROOT/build/c+" ]; then
  export CPLUS_CTEST_DIR="$ROOT/build"
elif [ -x "$ROOT/build-alpha/c+" ]; then
  export CPLUS_CTEST_DIR="$ROOT/build-alpha"
else
  export CPLUS_CTEST_DIR="$ROOT/build"
fi
export OPENQODEX_BIN=${OPENQODEX_BIN:-$HOME/.openqodex/runtime/0.25.0/dist/bin.js}
unset SDKROOT

run_gate() {
  local label=$1; shift
  local out="$ROOT/build/all-os/$label.log"
  mkdir -p "$(dirname "$out")"
  printf "%-26s " "$label"
  if timeout 900 "$@" >"$out" 2>&1; then
    tail -1 "$out"
  else
    local rc=$?
    printf "FAIL rc=%s\n" "$rc"
    tail -6 "$out"
  fi
}

echo "=== C+ automated E2E (head $(git rev-parse --short HEAD)) ==="
run_gate core            sh tests/run_tests.sh
run_gate ctest           ctest --test-dir "$CPLUS_CTEST_DIR" --output-on-failure
run_gate crt             sh tests/crt/run_all_crt.sh
run_gate methods         sh tests/methods/run_methods.sh
run_gate family          sh tests/family_gaps/run_family_tests.sh
run_gate deep            sh tests/stdlib/run_deep_tests.sh
run_gate runtime         sh tests/runtime/run_runtime_tests.sh
run_gate memory          sh tests/memory_model/run.sh
run_gate migration       sh tests/stdlib_migration/run_all.sh
run_gate samples         sh tests/cplus_samples/run.sh
run_gate raylib          sh examples/raylib_demos/run.sh
run_gate nuklear         sh examples/nuklear_gui/run.sh
run_gate microui         sh examples/microui/run.sh
run_gate olive           sh examples/modern_c_ports/olive_demo/run.sh

if [ -f "$OPENQODEX_BIN" ]; then
  echo "OpenQodex available: $OPENQODEX_BIN (run separately with --timeout 1800)"
else
  echo "OpenQodex NOT FOUND: $OPENQODEX_BIN"
fi
