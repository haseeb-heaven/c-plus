#!/bin/sh
# Strict ASan + UBSan (debug -O0 and optimized -O2) + -Wall -Wextra -Werror
# memory-safety and leak-accounting audit for CTL and stdlib/safe/.
# Prints: CPLUS_MEMORY_AUDIT <cases> <pass> <fail>
set -u

ROOT=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
BIN=${CPLUS_BIN:-$ROOT/build/c+}
if [ -x /opt/homebrew/opt/llvm/bin/clang ]; then
  CC=/opt/homebrew/opt/llvm/bin/clang
  CPLUS_SAN="address,undefined"
  set -- -fsanitize=address,undefined -fno-sanitize-recover=all
else
  CC=${CPLUS_CLANG:-/usr/bin/clang}
  CPLUS_SAN="undefined"
  set -- -fsanitize=undefined -fno-sanitize-recover=all
fi
WORK=${TMPDIR:-/tmp}/cplus_mem_audit_$$
mkdir -p "$WORK"
trap 'rm -rf "$WORK"' EXIT

TOTAL=0
PASS=0
FAIL=0

# 1. CTL memory-safety & deterministic fuzzing under ASan+UBSan (debug & release).
for mode in --debug --release; do
  TOTAL=$((TOTAL + 1))
  out_bin="$WORK/ctl_ms_${mode#--}"
  if CPLUS_CLANG="$CC" "$BIN" "$ROOT/tests/cplus_stl/examples/ctl_memory_safety.cp" \
      --sanitize="$CPLUS_SAN" "$mode" -o "$out_bin" >"$WORK/ctl_${mode#--}.log" 2>&1; then
    out=$("$out_bin" 2>&1)
    rc=$?
    if [ $rc -eq 0 ] && printf '%s\n' "$out" | grep -q "CTL_MEMORY_SAFETY_OK"; then
      PASS=$((PASS + 1))
    else
      echo "FAIL run (ctl_memory_safety $mode): rc=$rc"
      printf '%s\n' "$out"
      FAIL=$((FAIL + 1))
    fi
  else
    echo "FAIL compile (ctl_memory_safety $mode)"
    cat "$WORK/ctl_${mode#--}.log"
    FAIL=$((FAIL + 1))
  fi

  TOTAL=$((TOTAL + 1))
  out_nested="$WORK/ctl_nested_${mode#--}"
  if CPLUS_CLANG="$CC" "$BIN" "$ROOT/tests/cplus_stl/examples/template_nested_owning.cp" \
      --sanitize="$CPLUS_SAN" "$mode" -o "$out_nested" >"$WORK/nested_${mode#--}.log" 2>&1; then
    out=$("$out_nested" 2>&1)
    rc=$?
    if [ $rc -eq 0 ] && printf '%s\n' "$out" | grep -q "NESTED_OWNING_OK"; then
      PASS=$((PASS + 1))
    else
      echo "FAIL run (template_nested_owning $mode): rc=$rc"
      printf '%s\n' "$out"
      FAIL=$((FAIL + 1))
    fi
  else
    echo "FAIL compile (template_nested_owning $mode)"
    cat "$WORK/nested_${mode#--}.log"
    FAIL=$((FAIL + 1))
  fi

  TOTAL=$((TOTAL + 1))
  out_tag="$WORK/issue272_output_tag_${mode#--}"
  if CPLUS_CLANG="$CC" "$BIN" "$ROOT/tests/cplus_stl/examples/template_issue272_output_tag.cp" \
      --sanitize="$CPLUS_SAN" "$mode" -o "$out_tag" >"$WORK/output_tag_${mode#--}.log" 2>&1; then
    out=$("$out_tag" 2>&1)
    rc=$?
    if [ $rc -eq 0 ] && printf '%s\n' "$out" | grep -q "ISSUE272_OUTPUT_TAG_OK"; then
      PASS=$((PASS + 1))
    else
      echo "FAIL run (template_issue272_output_tag $mode): rc=$rc"
      printf '%s\n' "$out"
      FAIL=$((FAIL + 1))
    fi
  else
    echo "FAIL compile (template_issue272_output_tag $mode)"
    cat "$WORK/output_tag_${mode#--}.log"
    FAIL=$((FAIL + 1))
  fi
done

# 2. Safe libraries pure-C strict audit under -O0 and -O2 with ASan + UBSan.
LIBC_A="$ROOT/build/libc/libcplus_hardened.a"
SAFE_A="$ROOT/build/safe/libcplus_safecrt.a"
if [ ! -f "$LIBC_A" ]; then
  sh "$ROOT/tests/libc/build_libc.sh" >/dev/null 2>&1 || true
fi
if [ ! -f "$SAFE_A" ]; then
  sh "$ROOT/scripts/build_safecrt.sh" >/dev/null 2>&1 || true
fi
if [ -f "$LIBC_A" ] && [ -f "$SAFE_A" ]; then
  for opt in -O0 -O2; do
    TOTAL=$((TOTAL + 1))
    out_bin="$WORK/safe_audit_${opt}"
    if "$CC" "$opt" -g -Wall -Wextra -Werror "$@" -fno-omit-frame-pointer \
        -I"$ROOT" -I"$ROOT/stdlib/safe" \
        "$ROOT/tests/cplus_stl/test_safe_libs_audit.c" "$SAFE_A" "$LIBC_A" \
        -pthread -lm -o "$out_bin" >"$WORK/safe_${opt}.log" 2>&1; then
      out=$("$out_bin" 2>&1)
      rc=$?
      if [ $rc -eq 0 ] && printf '%s\n' "$out" | grep -q "SAFE_LIBS_AUDIT_OK"; then
        PASS=$((PASS + 1))
      else
        echo "FAIL run (safe_libs_audit $opt): rc=$rc"
        printf '%s\n' "$out"
        FAIL=$((FAIL + 1))
      fi
    else
      echo "FAIL compile (safe_libs_audit $opt)"
      cat "$WORK/safe_${opt}.log"
      FAIL=$((FAIL + 1))
    fi
  done
else
  TOTAL=$((TOTAL + 1))
  echo "FAIL missing $LIBC_A or $SAFE_A"
  FAIL=$((FAIL + 1))
fi

echo "CPLUS_MEMORY_AUDIT $TOTAL $PASS $FAIL"
[ "$FAIL" -eq 0 ]
