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
TSAN_LOG="$OUT/alloc_meta_sync_tsan.run.log"
TSAN_BUILD_LOG="$OUT/alloc_meta_sync_tsan.build.log"
if [ -x "$ALT" ]; then
    # Build first; a build failure is the only "not tested" case.
    if run_bounded 180 env CPLUS_CLANG="$ALT" "$CPLUS" build "$SRC" \
          --sanitize=thread --no-werror -I. -o "$OUT/alloc_meta_sync_tsan" -pthread \
          >"$TSAN_BUILD_LOG" 2>&1; then
        # Run without short-circuiting on the exit code: a detected data race
        # makes TSan abort with a NONZERO exit and writes the report to the log,
        # so the log must be inspected for every outcome.  A nonzero exit with
        # no race report (e.g. the host sanitizer runtime aborts at startup)
        # is the only "not tested" case.
        : > "$TSAN_LOG"
        run_bounded 240 "$OUT/alloc_meta_sync_tsan" >"$TSAN_LOG" 2>&1
        trc=$?
        if grep -qiE 'WARNING: ThreadSanitizer|data race' "$TSAN_LOG"; then
            printf 'ALLOC_META_SYNC FAIL tsan race (exit %d; see %s)\n' \
                "$trc" "$TSAN_LOG"
            exit 1
        fi
        if [ "$trc" -eq 0 ]; then
            SAN_NOTE="tsan clean"
        elif grep -qiE 'CHECK failed|Interceptors are not working|loaded too late|Sanitizer' "$TSAN_LOG"; then
            SAN_NOTE="tsan NOT_TESTED (runtime unavailable/host-blocked, exit $trc)"
        else
            # Nonzero exit with no race and no runtime error: a real failure.
            printf 'ALLOC_META_SYNC FAIL tsan run exited %d with no race report (see %s)\n' \
                "$trc" "$TSAN_LOG"
            exit 1
        fi
    else
        SAN_NOTE="tsan NOT_TESTED (build failed/host-blocked)"
    fi
fi

printf 'ALLOC_META_SYNC PASS %s; %s\n' "$SUM" "$SAN_NOTE"
exit 0
