#!/bin/sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
CPLUS=${CPLUS_BIN:-$ROOT/build/c+}
case "$CPLUS" in
  /*) ;;
  *) CPLUS="$(CDPATH= cd -- "$(dirname -- "$CPLUS")" && pwd)/$(basename -- "$CPLUS")" ;;
esac
TMP=$(mktemp -d "${TMPDIR:-/tmp}/cplus-cli.XXXXXX")
trap 'rm -rf "$TMP"' EXIT

cat > "$TMP/hello.c" <<'SRC'
#include <stdio.h>
int main(void) { printf("hi\n"); return 0; }
SRC
cat > "$TMP/hello.cp" <<'SRC'
int main(void) { return 0; }
SRC

# gcc/g++ style: no subcommand, flags before or after the source file.
"$CPLUS" "$TMP/hello.c" -o "$TMP/a1"
"$CPLUS" -o "$TMP/a2" "$TMP/hello.c"
"$CPLUS" -w -o "$TMP/a3" "$TMP/hello.c"
"$CPLUS" -O2 -g "$TMP/hello.c" -o "$TMP/a4"
"$CPLUS" -o "$TMP/a5" "$TMP/hello.cp"
for exe in "$TMP/a1" "$TMP/a2" "$TMP/a3" "$TMP/a4" "$TMP/a5"; do
  [ -x "$exe" ] || { echo "FAIL: $exe not created"; exit 1; }
done
[ "$("$TMP/a1")" = "hi" ] || { echo "FAIL: a1 output"; exit 1; }
[ "$("$TMP/a4")" = "hi" ] || { echo "FAIL: a4 output"; exit 1; }

# -O levels map onto the driver's debug/release modes.
"$CPLUS" -O0 "$TMP/hello.c" -o "$TMP/o0"
"$CPLUS" -O1 "$TMP/hello.c" -o "$TMP/o1"
"$CPLUS" -O3 "$TMP/hello.c" -o "$TMP/o3"
for exe in "$TMP/o0" "$TMP/o1" "$TMP/o3"; do
  [ -x "$exe" ] || { echo "FAIL: $exe not created"; exit 1; }
done

# gcc compile-only / preprocess / assembly modes.
"$CPLUS" -c "$TMP/hello.c" -o "$TMP/hello.o"
[ -f "$TMP/hello.o" ] || { echo "FAIL: -c"; exit 1; }
(cd "$TMP" && "$CPLUS" -c hello.cp && [ -f ./hello.o ]) \
  || { echo "FAIL: -c default object name"; exit 1; }
"$CPLUS" -E "$TMP/hello.c" -o "$TMP/hello.i"
grep -q 'hello' "$TMP/hello.i" || { echo "FAIL: -E"; exit 1; }
"$CPLUS" -S "$TMP/hello.c" -o "$TMP/hello.s"
[ -s "$TMP/hello.s" ] || { echo "FAIL: -S"; exit 1; }

# gcc/g++ long-form std, two-token -x, extension-less sources and multi-TU.
cat > "$TMP/helper" <<'SRC'
int helper(void) { return 7; }
SRC
cat > "$TMP/main.cpp" <<'SRC'
int helper(void);
int main(void) { return helper() == 7 ? 0 : 1; }
SRC
"$CPLUS" --std=c11 -w "$TMP/helper" "$TMP/main.cpp" -o "$TMP/multi1"
"$CPLUS" -std=c11 -x c "$TMP/helper" "$TMP/main.cpp" -o "$TMP/multi2"
"$CPLUS" -x c++ -w "$TMP/helper" "$TMP/main.cpp" -o "$TMP/multi3"
for exe in "$TMP/multi1" "$TMP/multi2" "$TMP/multi3"; do
  "$exe" || { echo "FAIL: $exe multi-TU"; exit 1; }
done

# Default-output naming is gcc's a.out.
(cd "$TMP" && rm -f a.out && "$CPLUS" hello.c && [ -x ./a.out ] && ./a.out >/dev/null) \
  || { echo "FAIL: default output"; exit 1; }
(cd "$TMP" && rm -f a.out && "$CPLUS" hello.cp && [ -x ./a.out ]) \
  || { echo "FAIL: default output for .cp"; exit 1; }

# -fsyntax-only type-checks without writing an artifact.
(cd "$TMP" && rm -f a.out && "$CPLUS" -fsyntax-only hello.cp && [ ! -e ./a.out ]) \
  || { echo "FAIL: -fsyntax-only"; exit 1; }

# Unknown options are rejected up front, not silently forwarded.
if "$CPLUS" --definitely-not-a-flag "$TMP/hello.cp" >"$TMP/unknown.log" 2>&1; then
  echo "FAIL: unknown flag accepted"; exit 1
fi
grep -q "unknown option" "$TMP/unknown.log" \
  || { echo "FAIL: unknown flag diagnostic"; exit 1; }

# --help documents the gcc-style driver.
"$CPLUS" --help > "$TMP/help.txt"
grep -q 'usage: c+ \[options\] file' "$TMP/help.txt" \
  || { echo "FAIL: --help usage line"; exit 1; }
grep -q -- '-fsyntax-only' "$TMP/help.txt" \
  || { echo "FAIL: --help missing -fsyntax-only"; exit 1; }

echo "cli compatibility tests: ok"
