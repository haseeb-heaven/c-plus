#!/bin/sh
# STL ABI compatibility gate.  Reuses the existing tests/abi helpers to prove
# that plain C structs/unions/pointers keep their size, alignment and byte
# representation, and that the C+ boundary exports only the documented symbol
# set plus explicitly documented cplus_* helpers.  POSIX sh; no Python.
# Prints: CPLUS_STL_ABI <checks> <pass> <fail>
set -u

SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
ROOT=$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)
SRC_ROOT=${CPLUS_STL_SOURCE_ROOT:-$ROOT}
BUILD_ROOT=${CPLUS_STL_BUILD_ROOT:-$ROOT/build}
. "$ROOT/scripts/portable_timeout.sh"
OUT="$ROOT/build/cplus_stl"
mkdir -p "$OUT" || exit 2
WORK=${TMPDIR:-/tmp}/cplus_stl_abi_$$
mkdir -p "$WORK" || exit 2
trap 'rm -rf "$WORK"' EXIT HUP INT TERM

checks=0; pass=0; fail=0
note() { echo "CPLUS_STL_ABI note $*" >&2; }
ok() { checks=$((checks + 1)); pass=$((pass + 1)); echo "PASS $1"; }
bad() { checks=$((checks + 1)); fail=$((fail + 1)); echo "FAIL $1: $2" >&2; }

# --- real toolchain --------------------------------------------------------
if [ -n "${CC:-}" ]; then CC_BIN=$CC
elif [ -x /usr/bin/clang ]; then CC_BIN=/usr/bin/clang
elif command -v clang >/dev/null 2>&1; then CC_BIN=$(command -v clang)
elif command -v cc >/dev/null 2>&1; then CC_BIN=$(command -v cc)
else CC_BIN=; fi
if [ -n "${NM:-}" ]; then NM_BIN=$NM
elif [ -x /usr/bin/nm ]; then NM_BIN=/usr/bin/nm
elif command -v nm >/dev/null 2>&1; then NM_BIN=$(command -v nm)
else NM_BIN=; fi
CPLUS_BIN=${CPLUS_BIN:-}
if [ -z "$CPLUS_BIN" ] || [ ! -x "$CPLUS_BIN" ]; then
  for cand in "$ROOT/build/c+" "$ROOT/build-alpha/c+"; do
    if [ -x "$cand" ]; then CPLUS_BIN=$cand; break; fi
  done
fi
case "$CPLUS_BIN" in
  /*) ;;
  *) CPLUS_BIN=$(CDPATH= cd -- "$(dirname -- "$CPLUS_BIN")" 2>/dev/null && pwd)/$(basename -- "$CPLUS_BIN") ;;
esac
if [ -z "$CC_BIN" ] || [ -z "$NM_BIN" ] || [ -z "$CPLUS_BIN" ] || [ ! -x "$CPLUS_BIN" ]; then
  echo "CPLUS_STL_ABI FAIL missing toolchain (CC / NM / CPLUS_BIN)" >&2
  echo "CPLUS_STL_ABI 1 0 1"
  exit 1
fi
ok "toolchain:cc=$CC_BIN nm=$NM_BIN c+=$CPLUS_BIN"

INC="-I$ROOT/libc -I$ROOT/libc/include -I$ROOT/libc/install-include \
-I$ROOT/stdlib/safe -I$ROOT/third_party/safeclib/include \
-I$ROOT/third_party/intel-safestringlib/include -I$ROOT/tests/abi"
BASE="$ROOT/tests/cplus_stl/abi_baseline_symbols.txt"
ALLOW="$ROOT/tests/cplus_stl/documented_cplus_symbols.txt"
if [ -f "$BASE" ]; then ok "baseline_symbols_file"; else bad "baseline_symbols_file" "missing $BASE"; fi
if [ -f "$ALLOW" ]; then ok "documented_symbols_file"; else bad "documented_symbols_file" "missing $ALLOW"; fi

# --- 1. pointer ABI via the existing real-C probe --------------------------
if "$CC_BIN" -O1 -std=c99 -Wall -Wextra -pedantic \
     tests/abi/abi_compat_pointers.c -o "$WORK/pointers" >"$WORK/pointers.log" 2>&1; then
  ok "pointer_probe_compile"
else
  bad "pointer_probe_compile" "clang rejected existing probe"
  tail -8 "$WORK/pointers.log" >&2
fi
if timeout 60 "$WORK/pointers" >"$WORK/pointers.out" 2>"$WORK/pointers.err"; then
  ok "pointer_probe_run"
else
  bad "pointer_probe_run" "probe exited nonzero"
  cat "$WORK/pointers.err" >&2
fi
if grep -qF 'pointer ABI checks match' "$WORK/pointers.out" 2>/dev/null; then
  ok "pointer_probe_summary:$(grep 'pointer ABI checks match' "$WORK/pointers.out" | tail -1)"
else
  bad "pointer_probe_summary" "zero-failure pointer summary missing"
fi

# --- 2. existing header-neutrality probe, plain vs C+ forced includes ------
EXTRA=
for d in "$SRC_ROOT/cplus/stl" "$SRC_ROOT/stdlib/cplus/stl"; do
  for h in $(find "$d" -type f -name '*.h' 2>/dev/null | sort); do
    EXTRA="$EXTRA -include $h -I$(dirname "$d")"
  done
done
if "$CC_BIN" -O1 -std=gnu11 -Wall -Wextra $INC \
     tests/abi/abi_compat_header_neutrality.c -o "$WORK/plain" \
     >"$WORK/plain.log" 2>&1; then
  ok "neutrality_compile:plain"
else
  bad "neutrality_compile:plain" "clang build failed"
  tail -8 "$WORK/plain.log" >&2
fi
if "$CC_BIN" -O1 -std=gnu11 -Wall -Wextra $INC \
     -include cplus_libc.h -include cplus_libc_safe.h \
     -I"$ROOT/libc/install-include" $EXTRA \
     tests/abi/abi_compat_header_neutrality.c -o "$WORK/with_cplus" \
     >"$WORK/with_cplus.log" 2>&1; then
  ok "neutrality_compile:with_cplus_headers"
else
  bad "neutrality_compile:with_cplus_headers" "clang build failed"
  tail -8 "$WORK/with_cplus.log" >&2
fi
if [ -x "$WORK/plain" ] && timeout 60 "$WORK/plain" >"$WORK/plain.out" 2>/dev/null; then
  ok "neutrality_run:plain"
else
  bad "neutrality_run:plain" "run failed"
fi
if [ -x "$WORK/with_cplus" ] && timeout 60 "$WORK/with_cplus" >"$WORK/with_cplus.out" 2>/dev/null; then
  ok "neutrality_run:with_cplus_headers"
else
  bad "neutrality_run:with_cplus_headers" "run failed"
fi
if diff -u "$WORK/plain.out" "$WORK/with_cplus.out" >"$OUT/abi_neutrality_diff.txt" 2>&1; then
  ok "neutrality_outputs_identical"
else
  bad "neutrality_outputs_identical" "C+ headers changed plain C layouts"
  head -20 "$OUT/abi_neutrality_diff.txt" >&2
fi
if grep -qF 'LAYOUT void *' "$WORK/plain.out" 2>/dev/null; then
  ok "neutrality_anchor:void_ptr"
else
  bad "neutrality_anchor:void_ptr" "probe produced no pointer layout line"
fi

# --- 3. fresh plain-C struct/union/pointer layout probe --------------------
cat > "$WORK/layout_probe.c" <<'EOF'
#include <stddef.h>
#include <stdio.h>
#ifdef printf
#undef printf
#endif
struct stl_plain { char c; int i; double d; };
union stl_plain_u { char c[16]; int i; double d; void *p; };
int main(void) {
    printf("LAYOUT struct stl_plain %llu %llu\n",
           (unsigned long long)sizeof(struct stl_plain),
           (unsigned long long)__alignof__(struct stl_plain));
    printf("LAYOUT union stl_plain_u %llu %llu\n",
           (unsigned long long)sizeof(union stl_plain_u),
           (unsigned long long)__alignof__(union stl_plain_u));
    printf("LAYOUT void * %llu %llu\n",
           (unsigned long long)sizeof(void *),
           (unsigned long long)__alignof__(void *));
    printf("LAYOUT int * %llu %llu\n",
           (unsigned long long)sizeof(int *),
           (unsigned long long)__alignof__(int *));
    printf("LAYOUT fn * %llu %llu\n",
           (unsigned long long)sizeof(int (*)(int)),
           (unsigned long long)__alignof__(int (*)(int)));
    printf("OFFSET struct stl_plain.i %llu\n",
           (unsigned long long)offsetof(struct stl_plain, i));
    return 0;
}
EOF
for variant in plain with_cplus; do
  extra=
  [ "$variant" = with_cplus ] && extra="-include cplus_libc.h -include cplus_libc_safe.h -I$ROOT/libc/install-include $EXTRA"
  if "$CC_BIN" -O1 -std=gnu11 -Wall -Wextra $INC $extra \
       "$WORK/layout_probe.c" -o "$WORK/layout_$variant" \
       >"$WORK/layout_$variant.log" 2>&1; then
    ok "layout_probe_compile:$variant"
    if timeout 60 "$WORK/layout_$variant" >"$WORK/layout_$variant.out" 2>/dev/null; then
      ok "layout_probe_run:$variant"
    else
      bad "layout_probe_run:$variant" "run failed"
    fi
  else
    bad "layout_probe_compile:$variant" "clang build failed"
    tail -8 "$WORK/layout_$variant.log" >&2
  fi
done
if diff -u "$WORK/layout_plain.out" "$WORK/layout_with_cplus.out" \
     >"$OUT/abi_layout_diff.txt" 2>&1; then
  ok "layout_probe_identical"
else
  bad "layout_probe_identical" "struct/union/pointer layouts changed"
  head -20 "$OUT/abi_layout_diff.txt" >&2
fi
for expect in 'LAYOUT struct stl_plain 16 8' 'LAYOUT union stl_plain_u 16 8' \
              'LAYOUT void * 8 8' 'LAYOUT int * 8 8' 'LAYOUT fn * 8 8' \
              'OFFSET struct stl_plain.i 4'; do
  if grep -qF "$expect" "$WORK/layout_plain.out" 2>/dev/null; then
    ok "layout_constant:$expect"
  else
    bad "layout_constant:$expect" "LP64 layout drift (or unsupported target)"
  fi
done

# --- 4. exported symbols: baseline kept, additions documented --------------
extract_symbols() {
  awk 'NF == 3 && $2 != "U" {print $3}' "$1" | sed 's/^_//' | sort -u
}
audit_symbols() {
  nmfile=$1; label=$2; baseline=$3
  extract_symbols "$nmfile" > "$WORK/syms.tmp"
  if grep -Eq ' T __?Z' "$nmfile"; then
    bad "$label:mangled" "C++-mangled symbol exported"
  else
    ok "$label:no_mangling"
  fi
  if [ "$baseline" = yes ]; then
    while IFS= read -r sym; do
      case "$sym" in ''|'#'*) continue ;; esac
      if grep -Fxq "$sym" "$WORK/syms.tmp"; then
        ok "$label:kept:$sym"
      else
        bad "$label:kept:$sym" "documented export removed or renamed"
      fi
    done < "$BASE"
  fi
  while IFS= read -r sym; do
    [ -n "$sym" ] || continue
    if [ "$baseline" = yes ] && grep -Fxq "$sym" "$BASE"; then continue; fi
    case "$sym" in
      cplus_*)
        allowed=no
        while IFS= read -r prefix; do
          case "$prefix" in ''|'#'*) continue ;; esac
          case "$sym" in $prefix*) allowed=yes ;; esac
        done < "$ALLOW"
        if [ "$allowed" = yes ]; then ok "$label:helper:$sym"
        else bad "$label:helper:$sym" "cplus_* helper not documented in $ALLOW"; fi
        ;;
      *) bad "$label:new_symbol:$sym" "new export is not a cplus_* helper" ;;
    esac
  done < "$WORK/syms.tmp"
}

if "$CPLUS_BIN" --sanitize=none tests/abi/abi_compat_cplus_lib.cp \
     -c -o "$WORK/abi.o" -- "-I$ROOT/libc/install-include" \
     >"$WORK/abi.log" 2>&1; then
  ok "symbol_probe_compile"
else
  bad "symbol_probe_compile" "C+ driver failed"
  tail -8 "$WORK/abi.log" >&2
fi
if [ -f "$WORK/abi.o" ] && "$NM_BIN" -gU "$WORK/abi.o" >"$WORK/abi.nm" 2>"$WORK/abi_nm.err"; then
  ok "symbol_probe_nm"
  audit_symbols "$WORK/abi.nm" abi_cplus_boundary yes
else
  bad "symbol_probe_nm" "nm failed"
  cat "$WORK/abi_nm.err" >&2
fi

find "$BUILD_ROOT/cplus_stl" -type f -name '*.a' 2>/dev/null | sort > "$WORK/stl_libs.txt"
if [ -s "$WORK/stl_libs.txt" ]; then
  while IFS= read -r lib; do
    if "$NM_BIN" -gU "$lib" >"$WORK/stl.nm" 2>"$WORK/stl_nm.err"; then
      ok "stl_archive_nm:$(basename "$lib")"
      audit_symbols "$WORK/stl.nm" "stl:$(basename "$lib")" no
    else
      bad "stl_archive_nm:$(basename "$lib")" "nm failed"
    fi
  done < "$WORK/stl_libs.txt"
else
  note "no cplus_stl archives under $BUILD_ROOT yet; boundary probe audited"
fi

echo "CPLUS_STL_ABI $checks $pass $fail"
[ "$fail" -eq 0 ]
