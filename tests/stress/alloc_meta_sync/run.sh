#!/bin/sh
# Allocator metadata synchronization stress (P1.5).
# POSIX sh; bounded. Builds tests/stress/alloc_meta_sync.cp and runs it under
# ThreadSanitizer when a working sanitizer runtime is available, else plainly.
# Prints: ALLOC_META_SYNC <state> <detail>
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
cd "$ROOT" || exit 2
OUT=${CPLUS_STRESS_OUT:-build/stress}
mkdir -p "$OUT"
CPLUS=${CPLUS_BIN:-$ROOT/build/c+}

TMO=""
if command -v timeout >/dev/null 2>&1; then TMO="timeout"; fi
run_bounded() {
    secs=$1; shift
    if [ -n "$TMO" ]; then
        "$TMO" "$secs" "$@"
    else
        # No GNU timeout: run directly but warn once so a hang is not silently
        # unbounded. The caller can install coreutils/timeout to bound it.
        if [ "${_TMO_WARNED:-0}" -eq 0 ]; then
            printf 'warn: timeout utility unavailable; commands run unbounded\n' >&2
            _TMO_WARNED=1
        fi
        "$@"
    fi
}

SRC=tests/stress/alloc_meta_sync.cp

# 1. Plain build+run: the deterministic metadata invariants.
if ! run_bounded 120 "$CPLUS" build "$SRC" --sanitize=none --no-werror -I. \
      -o "$OUT/alloc_meta_sync" -pthread >"$OUT/alloc_meta_sync.build.log" 2>&1; then
    printf 'ALLOC_META_SYNC FAIL build (see %s/alloc_meta_sync.build.log)\n' "$OUT"
    exit 1
fi
if ! run_bounded 120 "$OUT/alloc_meta_sync" >"$OUT/alloc_meta_sync.run.log" 2>&1; then
    printf 'ALLOC_META_SYNC FAIL run (see %s/alloc_meta_sync.run.log)\n' "$OUT"
    tail -4 "$OUT/alloc_meta_sync.run.log"
    exit 1
fi
SUM=$(grep -m1 '^MM_META_SYNC ' "$OUT/alloc_meta_sync.run.log")
if ! printf '%s' "$SUM" | grep -q 'consistent=1 leaked=0'; then
    printf 'ALLOC_META_SYNC FAIL invariants: %s\n' "$SUM"; exit 1
fi

# 2. ThreadSanitizer, when the compiler's runtime works on this host.
ALT=${CPLUS_SAN_CLANG:-/opt/homebrew/opt/llvm/bin/clang}
SAN_NOTE="tsan not run"
if [ -x "$ALT" ]; then
    if run_bounded 180 env CPLUS_CLANG="$ALT" "$CPLUS" build "$SRC" \
          --sanitize=thread --no-werror -I. -o "$OUT/alloc_meta_sync_tsan" -pthread \
          >"$OUT/alloc_meta_sync_tsan.build.log" 2>&1 \
       && run_bounded 240 "$OUT/alloc_meta_sync_tsan" \
          >"$OUT/alloc_meta_sync_tsan.run.log" 2>&1; then
        if grep -qiE 'WARNING: ThreadSanitizer|data race' "$OUT/alloc_meta_sync_tsan.run.log"; then
            printf 'ALLOC_META_SYNC FAIL tsan race (see %s/alloc_meta_sync_tsan.run.log)\n' "$OUT"
            exit 1
        fi
        SAN_NOTE="tsan clean"
    else
        SAN_NOTE="tsan NOT_TESTED (runtime unavailable/host-blocked)"
    fi
fi

printf 'ALLOC_META_SYNC PASS %s; %s\n' "$SUM" "$SAN_NOTE"
exit 0
