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

echo "== unsupported source-level function template =="
set +e
"$CPLUS_BIN" "$ROOT/tests/compiler/generic_functions/function_template_unsupported.cp" -o "$TMP/tmpl" >"$TMP/tmpl.out" 2>&1
rc=$?
set -e
if [[ $rc -eq 0 ]]; then
  echo "FAIL: function template unexpectedly compiled"
  cat "$TMP/tmpl.out"
  exit 1
fi
grep -Eq "unknown type name 'template'|expected identifier" "$TMP/tmpl.out" || {
  echo "FAIL: missing template diagnostic"
  cat "$TMP/tmpl.out"
  exit 1
}
echo "PASS: function template rejected with diagnostic"

echo "== supported generic swap via _Generic =="
"$CPLUS_BIN" "$ROOT/tests/compiler/generic_functions/generic_swap_generic_supported.cp" -o "$TMP/swap" >"$TMP/swap.build" 2>&1
"$TMP/swap" > "$TMP/swap.out"
grep -Fxq "i=2,1 d=2.5,1.5" "$TMP/swap.out" || {
  echo "FAIL: unexpected output"
  cat "$TMP/swap.out"
  exit 1
}
echo "PASS: _Generic swap works"
