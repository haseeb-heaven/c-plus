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
