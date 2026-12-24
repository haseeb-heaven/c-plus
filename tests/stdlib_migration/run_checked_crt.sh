#!/bin/sh
# Issue #250 part E - bounded gate for the checked (_s) library boundary.
#
# Verifies:
#   1. runtime/include/cplus/ declares no cplus_*_s symbol;
#   2. all 30 public strict _s entries are declared in the scoped headers;
#   3. examples/stdlib_migration/checked_crt_boundary.cp builds in STRICT mode,
#      runs with deterministic output, and exits 0.
# No source header or struct layout is modified by this gate.
#
# Usage (from any cwd):
#   CPLUS_BIN=/path/to/c+ CPLUS_CLANG=/usr/bin/clang
#     CPLUS_SAFECRT_LIB=/path/to/libcplus_safecrt.a
#     CPLUS_HARDENED_LIB=/path/to/libcplus_hardened.a
#     sh tests/stdlib_migration/run_checked_crt.sh
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
HERE="$ROOT/tests/stdlib_migration"
. "$ROOT/scripts/portable_timeout.sh"
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
CC=${CPLUS_CLANG:-/usr/bin/clang}
SAFE=${CPLUS_SAFECRT_LIB:-"$ROOT/build/safe/libcplus_safecrt.a"}
CORE=${CPLUS_HARDENED_LIB:-"$ROOT/build/libc/libcplus_hardened.a"}
WORK=$(mktemp -d "${TMPDIR:-/tmp}/cplus-checked-crt.XXXXXX") || exit 2
trap 'rm -rf "$WORK"' EXIT HUP INT TERM

fail() { printf 'checked_crt: FAIL %s
' "$1" >&2; exit 1; }
blocked() { printf 'checked_crt: BLOCKED %s
' "$1" >&2; exit 2; }

# 1. Runtime header boundary: zero cplus_*_s declarations.
if grep -REn 'cplus_[A-Za-z0-9_]*_s[[:space:]]*\(' "$ROOT/runtime/include/cplus" >"$WORK/runtime_s.txt"; then
  printf 'runtime header declares a checked _s entry:
' >&2
  cat "$WORK/runtime_s.txt" >&2
  fail 'runtime/include/cplus must expose no cplus_*_s symbol'
fi
printf 'checked_crt: inventory runtime_s=0
'

# 2. Public strict _s inventory (30 names, including two upstream names
#    declared in libc/install-include and reached through safe_c.h).
cat >"$WORK/inventory.txt" <<'LIST'
cplus_memcpy_s
cplus_memmove_s
cplus_memset_s
cplus_memcmp_s
cplus_memzero_s
cplus_strcpy_s
cplus_strncpy_s
cplus_strcat_s
cplus_strncat_s
cplus_strcmp_s
cplus_strnlen_s
cplus_strtok_s
cplus_strerror_s
cplus_snprintf_s
cplus_vsnprintf_s
cplus_printf_s
cplus_fprintf_s
cplus_scanf_s
cplus_fscanf_s
cplus_sscanf_s
cplus_sprintf_s
cplus_vsprintf_s
cplus_fopen_s
cplus_fclose_s
cplus_fread_s
cplus_fwrite_s
cplus_fgets_s
cplus_getenv_s
cplus_sc_upstream_memrchr_s
cplus_sc_upstream_bsearch_s
LIST
cat "$ROOT/stdlib/safe/safe_memory.h" "$ROOT/stdlib/safe/safe_string.h" \
    "$ROOT/stdlib/safe/safe_format.h" "$ROOT/stdlib/safe/safe_io.h" \
    "$ROOT/libc/install-include/cplus_safecrt_upstream.h" >"$WORK/headers.txt"
missing=0
while IFS= read -r name; do
  if ! grep -qE "(^|[^A-Za-z0-9_])${name}[[:space:]]*\(" "$WORK/headers.txt"; then
    printf 'checked_crt: missing declaration %s
' "$name" >&2
    missing=$((missing + 1))
  fi
done <"$WORK/inventory.txt"
[ "$missing" -eq 0 ] || fail "inventory missing=$missing"
printf 'checked_crt: inventory declared=%s
' "$(wc -l <"$WORK/inventory.txt" | tr -d ' ')"

# 3. Archives: build locally when the caller did not supply them.
[ -x "$CPLUS" ] || blocked "compiler missing at $CPLUS"
if [ ! -f "$SAFE" ]; then
  CPLUS_CLANG="$CC" sh "$ROOT/scripts/build_safecrt.sh" >"$WORK/build_safecrt.log" 2>&1 ||
    blocked "cannot build $SAFE (see $WORK/build_safecrt.log)"
fi
if [ ! -f "$CORE" ]; then
  CPLUS_CLANG="$CC" sh "$ROOT/tests/libc/build_libc.sh" >"$WORK/build_libc.log" 2>&1 ||
    blocked "cannot build $CORE (see $WORK/build_libc.log)"
fi

# Bounded build + run. -L/-l spellings keep STRICT's pass-through allow-list.
cd "$WORK" || fail 'cannot enter work dir'
SAFE_LIB="-l$(basename "$SAFE" | sed 's/^lib//; s/\.a$//')"
CORE_LIB="-l$(basename "$CORE" | sed 's/^lib//; s/\.a$//')"
if ! timeout 180 "$CPLUS" \
      "$ROOT/examples/stdlib_migration/checked_crt_boundary.cp" \
      --strict --sanitize=none -I"$ROOT" \
      -L"$(dirname "$SAFE")" "$SAFE_LIB" \
      -L"$(dirname "$CORE")" "$CORE_LIB" \
      -o "$WORK/checked_crt_boundary" >"$WORK/build.log" 2>&1; then
  cat "$WORK/build.log" >&2
  fail 'STRICT build failed'
fi
CHECKED_CRT_TOKEN=issue250 timeout 60 "$WORK/checked_crt_boundary" >"$WORK/stdout" 2>"$WORK/stderr"
rc=$?
if [ "$rc" -ne 0 ]; then
  cat "$WORK/stdout" "$WORK/stderr" >&2
  fail "example exit=$rc"
fi
if ! diff -u "$HERE/checked_crt.expected" "$WORK/stdout"; then
  fail 'output mismatch'
fi
printf 'checked_crt: PASS build=strict checks=19 failures=0
'
exit 0
