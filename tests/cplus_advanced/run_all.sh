#!/bin/sh
# Aggregate gate for issue #251 advanced types. POSIX sh only.
# Prints: CPLUS_ADVANCED_ALL <gates> <ok> <fail>
set -u
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT_DIR=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
if [ -z "${CPLUS_BIN:-}" ]; then
  # build/c+ is the documented layout (README, CI, SDK install);
  # build-alpha/c+ remains only as a legacy fallback.
  if [ -x "$ROOT_DIR/build/c+" ]; then
    CPLUS_BIN=$ROOT_DIR/build/c+
  elif [ -x "$ROOT_DIR/build-alpha/c+" ]; then
    CPLUS_BIN=$ROOT_DIR/build-alpha/c+
  else
    CPLUS_BIN=$ROOT_DIR/build/c+
  fi
  export CPLUS_BIN
fi
gates="run.sh run_wideint.sh run_simd.sh run_bitset.sh run_variant.sh run_layout.sh run_defer.sh run_atomic.sh run_units.sh run_color.sh run_soa.sh"
total=0; ok=0; fail=0
for gate in $gates; do
  total=$((total + 1))
  if sh "$SCRIPT_DIR/$gate" >/dev/null 2>&1; then
    ok=$((ok + 1))
  else
    fail=$((fail + 1))
    echo "CPLUS_ADVANCED_ALL FAIL $gate" >&2
  fi
done
echo "CPLUS_ADVANCED_ALL $total $ok $fail"
[ "$fail" -eq 0 ]
