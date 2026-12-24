#!/bin/sh
# Issue #250, checked _s family E2E. Builds a real C+ program with build-alpha/c+
# against the already-built hardened libc + SafeCRT archives, runs it, and
# checks status codes, checked release, checked I/O, and the unmangled C symbol.
# No library or compiler is rebuilt; paths can be overridden with env vars.
set -u

HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 2
ROOT=$(CDPATH= cd -- "$HERE/../.." && pwd) || exit 2
. "$ROOT/scripts/portable_timeout.sh"
BUILD_ROOT=${CPLUS_BUILD_ROOT:-$ROOT}
DEFAULT_DRIVER=$BUILD_ROOT/build/c+
if [ ! -x "$DEFAULT_DRIVER" ] && [ -x "$BUILD_ROOT/build-alpha/c+" ]; then
    DEFAULT_DRIVER=$BUILD_ROOT/build-alpha/c+
fi
DRIVER=${CPLUS_DRIVER:-$DEFAULT_DRIVER}
SAFE_LIB=${CPLUS_SAFE_LIB:-$BUILD_ROOT/build/safe/libcplus_safecrt.a}
HARDENED_LIB=${CPLUS_HARDENED_LIB:-$BUILD_ROOT/build/libc/libcplus_hardened.a}
SRC="$ROOT/examples/stdlib_migration/checked_string.cp"

echo "CHECKED_STRING_RUNNER root=$ROOT build_root=$BUILD_ROOT"
echo "CHECKED_STRING_RUNNER driver=$DRIVER"
echo "CHECKED_STRING_RUNNER libs=$SAFE_LIB $HARDENED_LIB"
echo "CHECKED_STRING_RUNNER cmd=$DRIVER $SRC --strict --sanitize=none -I$ROOT -I$ROOT/stdlib/safe -I$ROOT/libc/install-include -o <bin> -- -L<safe> -lcplus_safecrt -L<libc> -lcplus_hardened -lm -pthread"

for req in "$DRIVER" "$SAFE_LIB" "$HARDENED_LIB" "$SRC"; do
    if [ ! -e "$req" ]; then
        echo "CHECKED_STRING_RUNNER BLOCKED missing $req (set CPLUS_BUILD_ROOT to a checkout with build-alpha and build/)"
        exit 2
    fi
done
if ! command -v timeout >/dev/null 2>&1; then
    echo "CHECKED_STRING_RUNNER BLOCKED no timeout utility; refusing an unbounded run"
    exit 2
fi

WORK=$(mktemp -d "${TMPDIR:-/tmp}/cplus-checked-string.XXXXXX") || exit 2
trap 'rm -rf "$WORK"' EXIT HUP INT TERM
BIN="$WORK/checked_string"

# cd to SRC root so relative include resolution is reproducible.
cd "$ROOT" || exit 2
timeout 120 "$DRIVER" "$SRC" --strict --sanitize=none \
    -I"$ROOT" -I"$ROOT/stdlib/safe" -I"$ROOT/libc/install-include" \
    -o "$BIN" -- \
    -L"$(dirname "$SAFE_LIB")" -lcplus_safecrt \
    -L"$(dirname "$HARDENED_LIB")" -lcplus_hardened -lm -pthread \
    >"$WORK/build.log" 2>&1
build_rc=$?
if [ "$build_rc" -ne 0 ] || [ ! -x "$BIN" ]; then
    echo "CHECKED_STRING_RUNNER FAIL build rc=$build_rc"
    cat "$WORK/build.log"
    exit 1
fi

# C ABI evidence: the legacy-shaped wrapper must stay an unmangled global.
if ! nm -gU "$BIN" | grep -q ' T _legacy_string_copy$'; then
    echo "CHECKED_STRING_RUNNER FAIL no unmangled _legacy_string_copy symbol"
    exit 1
fi
if nm -gU "$BIN" | grep -q '__Z.*legacy_string_copy'; then
    echo "CHECKED_STRING_RUNNER FAIL wrapper symbol was mangled (C ABI changed)"
    exit 1
fi

CHECKED_STRING_TMP="$WORK/data.bin" timeout 30 "$BIN" \
    >"$WORK/out" 2>"$WORK/err"
run_rc=$?
echo "--- captured stdout (rc=$run_rc) ---"
cat "$WORK/out"
echo "--- captured stderr ($(wc -c < "$WORK/err" | tr -d ' ') bytes) ---"
cat "$WORK/err"

if [ "$run_rc" -ne 0 ]; then
    echo "CHECKED_STRING_RUNNER FAIL run rc=$run_rc"
    exit 1
fi
if [ -s "$WORK/err" ]; then
    echo "CHECKED_STRING_RUNNER FAIL unexpected stderr"
    exit 1
fi

grep '^CHK ' "$WORK/out" | awk '{print $2}' | sort > "$WORK/ids"
cat > "$WORK/expected" <<'EOF'
abi_copy
alloc_overflow
alloc_zero
io_reclose
io_roundtrip
live
memcpy_ok
memcpy_refuse
realloc_preserve
release_refuse
strcat_ok
strcpy_refuse
EOF
if ! diff -u "$WORK/expected" "$WORK/ids"; then
    echo "CHECKED_STRING_RUNNER FAIL scenario set differs"
    exit 1
fi
counts=$(awk '$3 == "OK" {ok++} $3 == "REFUSED" {ref++} END {printf "%d %d", ok+0, ref+0}' "$WORK/out")
if [ "$counts" != "7 5" ] || ! grep -qx 'CHECKED_STRING 12 7 5' "$WORK/out"; then
    echo "CHECKED_STRING_RUNNER FAIL status tally $counts, expected 7 5"
    exit 1
fi

echo "CHECKED_STRING_RUNNER PASS 12 7 5"
exit 0
