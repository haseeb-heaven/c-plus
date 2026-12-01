#!/bin/sh
# Issue #252 data-stack regression: scope reclamation + stable handles.
#
# This test needs the hardened libc archive: stdlib/cplus_stack.hp binds the
# thread data stack to _stdlib_tls_datastack, which lives there.  A caller that
# ran only `cmake --build --target c+` (the compiler CI jobs do exactly that)
# has no build/libc tree, so build the archive here when it is absent instead
# of failing the test on a missing input.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
cd "$ROOT" || exit 2
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
unset SDKROOT
unset CPLUS_CLANG
D=tests/compiler/issue252_datastack
CPLUS=${CPLUS_BIN:-./build/c+}

# Portable timeout: coreutils timeout when available (Linux, and Homebrew
# coreutils as gtimeout), otherwise a background watchdog.  macOS ships no
# `timeout` at all, so relying on it failed this test outright there.
TIMEOUT_BIN=$(command -v timeout 2>/dev/null || command -v gtimeout 2>/dev/null || true)
run_with_timeout() {
    secs=$1
    shift
    if [ -n "$TIMEOUT_BIN" ]; then
        "$TIMEOUT_BIN" "$secs" "$@"
        return $?
    fi
    "$@" &
    _pid=$!
    ( sleep "$secs"; kill -TERM "$_pid" 2>/dev/null; sleep 2
      kill -KILL "$_pid" 2>/dev/null ) &
    _watchdog=$!
    wait "$_pid"
    _rc=$?
    kill -TERM "$_watchdog" 2>/dev/null
    wait "$_watchdog" 2>/dev/null
    return $_rc
}

# CTest runs tests in parallel, so another test may be building the same
# archive at the same time.  Build it under a lock and re-check inside it.
HARDENED=build/libc/libcplus_hardened.a
if [ ! -f "$HARDENED" ]; then
    mkdir -p build/libc
    if command -v flock >/dev/null 2>&1; then
        ( flock 9
          [ -f "$HARDENED" ] ||
              sh tests/libc/build_libc.sh >"$D/hardened-build.log" 2>&1
        ) 9>build/libc/.hardened.lock || _build_ok=1
    else
        sh tests/libc/build_libc.sh >"$D/hardened-build.log" 2>&1 || _build_ok=1
    fi
    if [ "${_build_ok:-0}" -ne 0 ] || [ ! -f "$HARDENED" ]; then
        echo "ISSUE252_TEST FAIL hardened-lib"
        tail -8 "$D/hardened-build.log" 2>/dev/null
        exit 1
    fi
fi

if ! run_with_timeout 300 "$CPLUS" build "$D/test.cp" --default --no-werror \
      --sanitize=none -I. -o "$D/test" -- "$HARDENED" \
      >"$D/build.log" 2>&1; then
    echo "ISSUE252_TEST FAIL build"
    tail -8 "$D/build.log"
    exit 1
fi
if ! run_with_timeout 30 "$D/test" >"$D/out" 2>"$D/err"; then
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
