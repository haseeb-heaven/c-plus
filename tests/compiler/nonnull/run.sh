#!/bin/sh
# Deterministic regression suite for the [CPLUS-NONNULL] static diagnostic.
# Negative sources must be rejected in --default and --strict with the tag,
# but stay free of that tag under --legacy-c.  Positive sources (including
# nullable-annotated and plain-C compatibility cases) must be accepted.
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)
CPLUS=${CPLUS_BIN:-"$ROOT/build/c+"}
D="$ROOT/tests/compiler/nonnull"
OUT="$ROOT/build/nonnull_suite.log"

fail() {
  echo "nonnull: FAIL $*"
  exit 1
}

expect_reject() {
  src=$1
  for mode in --default --strict; do
    if "$CPLUS" -fsyntax-only "$mode" --sanitize=none "$src" >"$OUT" 2>&1; then
      fail "$src accepted under $mode"
    fi
    grep -qF "[CPLUS-NONNULL]" "$OUT" ||
      fail "$src missing [CPLUS-NONNULL] under $mode"
  done
  "$CPLUS" -fsyntax-only --legacy-c "$src" >"$OUT" 2>&1 || :
  if grep -qF "[CPLUS-NONNULL]" "$OUT"; then
    fail "$src produced a new diagnostic under --legacy-c"
  fi
}

expect_accept() {
  src=$1
  for mode in --default --strict; do
    if ! "$CPLUS" -fsyntax-only "$mode" --sanitize=none "$src" >"$OUT" 2>&1; then
      cat "$OUT" >&2
      fail "$src rejected under $mode"
    fi
    if grep -qF "[CPLUS-NONNULL]" "$OUT"; then
      fail "$src unexpectedly diagnosed under $mode"
    fi
  done
}

for src in "$D"/neg_*.cp; do
  [ -e "$src" ] || continue
  expect_reject "$src"
done
for src in "$D"/pos_*.cp "$D"/pos_*.c; do
  [ -e "$src" ] || continue
  expect_accept "$src"
done

echo "nonnull static diagnostics: PASS"
exit 0
