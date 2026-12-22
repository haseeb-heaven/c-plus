#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../../.." && pwd)"
CPLUS_BIN="${CPLUS_BIN:-$ROOT/build/c+}"
if [[ ! -x "$CPLUS_BIN" ]]; then
  echo "SKIP: no c+ binary at $CPLUS_BIN"
  exit 0
fi

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo "== source-level function template (issue #286) =="
"$CPLUS_BIN" "$ROOT/tests/compiler/generic_functions/function_template_swap.cp" -o "$TMP/tmpl" >"$TMP/tmpl.build" 2>&1
"$TMP/tmpl" > "$TMP/tmpl.out"
grep -Fxq "i=2,1 d=2.5,1.5" "$TMP/tmpl.out" || {
  echo "FAIL: unexpected output"
  cat "$TMP/tmpl.out"
  exit 1
}
echo "PASS: function template swap compiles and runs"

echo "== generic swap via _Generic (C fallback) =="
"$CPLUS_BIN" "$ROOT/tests/compiler/generic_functions/generic_swap_generic_supported.cp" -o "$TMP/swap" >"$TMP/swap.build" 2>&1
"$TMP/swap" > "$TMP/swap.out"
grep -Fxq "i=2,1 d=2.5,1.5" "$TMP/swap.out" || {
  echo "FAIL: unexpected output"
  cat "$TMP/swap.out"
  exit 1
}
echo "PASS: _Generic swap works"

echo "== CTL array<T, N, stack> template pointer parameter =="
"$CPLUS_BIN" "$ROOT/tests/compiler/generic_functions/function_template_array_swap.cp" -o "$TMP/arr_ptr" >"$TMP/arr_ptr.build" 2>&1
"$TMP/arr_ptr" > "$TMP/arr_ptr.out"
grep -Fxq "5 4 3 2 1" "$TMP/arr_ptr.out" || {
  echo "FAIL: unexpected output for array pointer swap"
  cat "$TMP/arr_ptr.out"
  exit 1
}
echo "PASS: CTL array template pointer swap compiles and runs"

echo "== CTL array<T, N, stack> template reference parameter =="
"$CPLUS_BIN" "$ROOT/tests/compiler/generic_functions/function_template_array_swap_ref.cp" -o "$TMP/arr_ref" >"$TMP/arr_ref.build" 2>&1
"$TMP/arr_ref" > "$TMP/arr_ref.out"
grep -Fxq "5 4 3 2 1" "$TMP/arr_ref.out" || {
  echo "FAIL: unexpected output for array reference swap"
  cat "$TMP/arr_ref.out"
  exit 1
}
echo "PASS: CTL array template reference swap compiles and runs"
