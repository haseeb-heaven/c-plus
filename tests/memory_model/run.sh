#!/bin/sh
# Memory-model evidence gate: C+ scoped datastack (no per-object heap) versus
# the dynamic-heap allocation model used by C/Rust/Zig/Goose.
# POSIX sh only, bounded timeouts, no Python. Prints one summary line:
#   MEMORY_MODEL_TEST <cases> <pass> <fail>
# A fresh tree must already provide build-alpha/c+, build/c+ and the hardened
# libc archive, exactly as the other scoped-memory gates expect.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$ROOT" || exit 2
GOOSE_PATH=$PATH
command -v goose >/dev/null 2>&1 || GOOSE_PATH="$GOOSE_PATH:$HOME/.local/bin"
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
unset SDKROOT
unset CPLUS_CLANG

OUT=build/memory_model
mkdir -p "$OUT"
cases=0; pass=0; fail=0

CPLUS_BIN_DEFAULT=build/c+
if [ ! -x "$CPLUS_BIN_DEFAULT" ] && [ -x build-alpha/c+ ]; then
    CPLUS_BIN_DEFAULT=build-alpha/c+
fi
CPLUS=${CPLUS_BIN:-$CPLUS_BIN_DEFAULT}

# 1. C+ scoped-memory facade. Require its own SCOPED_MEM_TEST summary to report
#    zero failures (the runner also exits nonzero when any case fails).
cases=$((cases + 1))
LOG=$OUT/scoped_mem.log
if CPLUS_BIN="$CPLUS" timeout 900 sh tests/stdlib/scoped_mem/run.sh >"$LOG" 2>&1 \
   && grep -Eq '^SCOPED_MEM_TEST [0-9]+ [0-9]+ 0$' "$LOG"; then
    pass=$((pass + 1))
    printf 'SCOPED_MEM_OK %s\n' "$(grep -m1 '^SCOPED_MEM_TEST ' "$LOG")"
else
    fail=$((fail + 1))
    printf 'SCOPED_MEM_FAIL\n'
    tail -12 "$LOG"
fi

# 2. Equivalent coverage for the legacy bump-vs-heap benchmark removed in
#    8e8866ed.  The removed benchmark gated on wall-clock buckets, which are
#    flaky and are not evidence; this deterministic test asserts the same
#    memory-model properties instead: N scoped bump allocations succeed,
#    are distinct/aligned/zero-initialised, the scratch scope releases them in
#    one top-restore, the space is reusable, the heap path works for parity,
#    and an over-large request is refused rather than overflowing.
if [ -f benchmarks/scoped_bump/run.sh ]; then
  cases=$((cases + 1))
  LOG=$OUT/scoped_bump.log
  if timeout 900 sh benchmarks/scoped_bump/run.sh >"$LOG" 2>&1 \
     && grep -Eq '^BENCH_SCOPED [0-9]+ [0-9]+ 0$' "$LOG" \
     && grep -qF 'BENCH_SCOPED PASS BENCH_OK' "$LOG"; then
      pass=$((pass + 1))
      printf 'BENCH_SCOPED_OK %s\n' "$(grep -m1 '^BENCH_SCOPED [0-9]' "$LOG")"
  else
      fail=$((fail + 1))
      printf 'BENCH_SCOPED_FAIL\n'
      tail -12 "$LOG"
  fi
else
  cases=$((cases + 1))
  LOG=$OUT/mm_equivalence.log
  EXE=$OUT/mm_equivalence
  if timeout 300 "$CPLUS" build tests/memory_model/mm_equivalence.cp \
        --default --no-werror --sanitize=none -I. -o "$EXE" -- \
        build/libc/libcplus_hardened.a >"$LOG" 2>&1 \
     && timeout 120 "$EXE" >>"$LOG" 2>&1 \
     && grep -Eq '^MM_PROP [0-9]+ [0-9]+ 0$' "$LOG"; then
      pass=$((pass + 1))
      printf 'BENCH_EQUIV_OK %s (replaces removed benchmark)\n' \
        "$(grep -m1 '^MM_PROP ' "$LOG")"
  else
      fail=$((fail + 1))
      printf 'BENCH_EQUIV_FAIL\n'
      tail -20 "$LOG"
  fi
fi

# 3. Goose arena proof (portable.goose removed with legacy benchmarks in 8e8866ed).
if [ -f benchmarks/six_way/portable.goose ]; then
  cases=$((cases + 1))
  LOG=$OUT/goose_arena.log
  GOOSE_SRC=/tmp/memory_model_portable_scale1_$$.goose
  sed 's/var scale: i64 = 100;/var scale: i64 = 1;/' \
      benchmarks/six_way/portable.goose >"$GOOSE_SRC"
  arena_sum=
  if grep -qF 'var scale: i64 = 1;' "$GOOSE_SRC" \
     && PATH=$GOOSE_PATH timeout 900 goose run "$GOOSE_SRC" >"$LOG" 2>&1; then
      arena_sum=$(awk '/^PHASE arena$/{getline; print; exit}' "$LOG")
  fi
  rm -f "$GOOSE_SRC"
  if printf '%s' "$arena_sum" | grep -Eq '^[0-9]+$'; then
      pass=$((pass + 1))
      printf 'GOOSE_ARENA_OK PHASE arena %s\n' "$arena_sum"
  else
      fail=$((fail + 1))
      printf 'GOOSE_ARENA_FAIL\n'
      tail -20 "$LOG"
  fi
else
  printf 'GOOSE_ARENA_SKIP missing benchmarks/six_way/portable.goose (removed 8e8866ed)\n'
  # Equivalent coverage: the removed goose file computed a deterministic
  # checksum over arena-style memory ("PHASE arena").  This asserts the same
  # property with the real C+ arena API: deterministic checksum, reclaim via
  # reset, and identical checksum on reuse.  No wall-clock gate.
  cases=$((cases + 1))
  LOG=$OUT/arena_equivalence.log
  EXE=$OUT/arena_equivalence
  if timeout 300 "$CPLUS" build tests/memory_model/arena_equivalence.cp \
        --default --no-werror --sanitize=none -I. -o "$EXE" -- \
        build/libc/libcplus_hardened.a >"$LOG" 2>&1 \
     && timeout 120 "$EXE" >>"$LOG" 2>&1 \
     && grep -Eq '^ARENA_PROP [0-9]+ [0-9]+ 0( [0-9]+)?$' "$LOG"; then
      pass=$((pass + 1))
      printf 'ARENA_EQUIV_OK %s (replaces removed arena proof)\n' \
        "$(grep -m1 '^ARENA_PROP ' "$LOG")"
  else
      fail=$((fail + 1))
      printf 'ARENA_EQUIV_FAIL\n'
      tail -20 "$LOG"
  fi
fi

printf 'MEMORY_MODEL_TEST %d %d %d\n' "$cases" "$pass" "$fail"
[ "$fail" -eq 0 ]
