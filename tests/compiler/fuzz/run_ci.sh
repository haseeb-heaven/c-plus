#!/bin/sh
# Bounded, deterministic compiler fuzzing gate (issue #292).
#
# Runs two independent harnesses against the compiler under test:
#
#   1. the differential fuzzer (fuzz.py): generated legacy-C programs are built
#      with `c+ --legacy-c` and with a reference host compiler, and both
#      executables' stdout/exit status are compared;
#   2. the in-process frontend harness (cplus_frontend_fuzz): seeded mutation
#      of C+ sources against the lexer, the lowering pipeline and the static
#      bounds checker, asserting the invariants those passes must hold.
#
# The retained corpus is replayed at the end so a known input can never
# regress into a hang or a crash.
#
# Determinism: the seed set, the case count and the iteration count are fixed,
# so the same commit produces the same run.  Nothing here is time-boxed — a
# wall-clock cut-off would make the verdict depend on machine speed.
#
# Exit status: 0 = no failure, 1 = at least one reproducible failure.
# Infrastructure problems (missing binary, missing python3) exit 1 with an
# explicit message so they are never mistaken for a clean run.
#
# Environment:
#   CPLUS_BIN        compiler under test (default <repo>/build/c+)
#   FUZZ_BIN         frontend harness (default <repo>/build/cplus_frontend_fuzz)
#   FUZZ_WORKERS     differential worker count (default 4)
#   FUZZ_CASES       cases per seed (default 60)
#   FUZZ_SEEDS       base seeds (default: 0x5EED1234 0xC0FFEE 0x1BADB002)
#   FUZZ_ITERATIONS  iterations per frontend target (default 1500)
#   FUZZ_RESULTS_DIR results directory (default tests/compiler/fuzz/results/ci)
set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$HERE/../../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
FUZZ_BIN=${FUZZ_BIN:-"$ROOT/build/cplus_frontend_fuzz"}
WORKERS=${FUZZ_WORKERS:-4}
CASES=${FUZZ_CASES:-60}
SEEDS=${FUZZ_SEEDS:-"0x5EED1234 0xC0FFEE 0x1BADB002"}
ITERATIONS=${FUZZ_ITERATIONS:-1500}
RESULTS=${FUZZ_RESULTS_DIR:-"$HERE/results/ci"}

if [ ! -x "$CPLUS" ]; then
  echo "error: C+ compiler not found at $CPLUS (set CPLUS_BIN)" >&2
  exit 1
fi
if ! command -v python3 >/dev/null 2>&1; then
  echo "error: python3 is required for the differential fuzzer" >&2
  exit 1
fi

rm -rf "$RESULTS"
mkdir -p "$RESULTS"
rc=0

echo "== differential fuzzing (legacy C vs reference compiler)"
for seed in $SEEDS; do
  echo "-- seed $seed, $CASES cases"
  FUZZ_STRICT=1 \
  FUZZ_SEED="$seed" \
  FUZZ_CASES="$CASES" \
  FUZZ_WORKERS="$WORKERS" \
  CPLUS_BIN="$CPLUS" \
  FUZZ_RESULTS_DIR="$RESULTS/diff-$seed" \
    python3 "$HERE/fuzz.py" || rc=1
done

echo ""
echo "== frontend invariants (lexer, lowering pipeline, static bounds)"
if [ ! -x "$FUZZ_BIN" ]; then
  echo "UNSUPPORTED: frontend harness not built at $FUZZ_BIN" >&2
  echo "  build it with: cmake --build build --target cplus_frontend_fuzz" >&2
  rc=1
else
  for target in lexer pipeline pipeline-strict bounds; do
    echo "-- target $target, $ITERATIONS iterations"
    # --max-seconds is set out of reach on purpose: the iteration count, not
    # the clock, decides how much of the input space is covered.
    "$FUZZ_BIN" --target "$target" \
      --corpus "$HERE/seeds" --corpus "$HERE/corpus" \
      --iterations "$ITERATIONS" --seed 1 --max-seconds 100000 \
      --results "$RESULTS/frontend-$target" || rc=1
  done
fi

echo ""
echo "== retained corpus replay"
CPLUS_BIN="$CPLUS" sh "$HERE/check_corpus.sh" || rc=1

echo ""
if [ "$rc" -eq 0 ]; then
  echo "fuzz gate: PASS"
else
  echo "fuzz gate: FAIL (see reports above)"
fi
exit "$rc"
