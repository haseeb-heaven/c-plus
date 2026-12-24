#!/bin/sh
# Bounded gate for the issue #250 container + RAII-JSON migration example.
# Uses the prebuilt alpha compiler and the existing vendored yyjson archive;
# no network, no Python, no new keywords. Prints one summary line:
#   STDLIB_MIGRATION_JSON <cases> <pass> <fail>
set -u
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$ROOT" || exit 2
export PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin
unset SDKROOT
unset CPLUS_CLANG
. "$ROOT/scripts/portable_timeout.sh"

DEFAULT_CPLUS=$ROOT/build/c+
if [ ! -x "$DEFAULT_CPLUS" ] && [ -x "$ROOT/build-alpha/c+" ]; then
    DEFAULT_CPLUS=$ROOT/build-alpha/c+
fi
CPLUS=${CPLUS_BIN:-$DEFAULT_CPLUS}
OUT=$ROOT/build/stdlib_migration
SRC=$ROOT/examples/stdlib_migration/containers_json.cp
YYJSON_INC=$ROOT/third_party/yyjson
YYJSON_LIB=$ROOT/build/ext/libyyjson.a
BIN=$OUT/containers_json
cases=0; pass=0; fail=0

record() { # record <status> <detail>
    cases=$((cases + 1))
    if [ "$1" = ok ]; then
        pass=$((pass + 1))
    else
        fail=$((fail + 1))
        printf 'STDLIB_MIGRATION_JSON FAIL %s\n' "$2"
    fi
}

mkdir -p "$OUT" || exit 2
if [ ! -x "$CPLUS" ] || [ ! -f "$YYJSON_LIB" ] || [ ! -f "$SRC" ]; then
    printf 'STDLIB_MIGRATION_JSON FAIL prerequisites\n'
    printf 'compiler=%s yyjson=%s source=%s\n' "$CPLUS" "$YYJSON_LIB" "$SRC"
    exit 1
fi

# --strict keeps warnings as errors; sanitizer off keeps the runtime bounded.
if timeout 180 "$CPLUS" "$SRC" --strict --sanitize=none \
        -I"$YYJSON_INC" -L"$ROOT/build/ext" -lyyjson \
        -o "$BIN" >"$OUT/build.log" 2>&1; then
    record ok build
else
    record fail build
    tail -12 "$OUT/build.log"
    printf 'STDLIB_MIGRATION_JSON %d %d %d\n' "$cases" "$pass" "$fail"
    exit 1
fi

if timeout 30 "$BIN" >"$OUT/stdout" 2>"$OUT/stderr" && [ ! -s "$OUT/stderr" ]; then
    record ok run
else
    record fail run
    tail -12 "$OUT/stderr" "$OUT/stdout"
    printf 'STDLIB_MIGRATION_JSON %d %d %d\n' "$cases" "$pass" "$fail"
    exit 1
fi

cat >"$OUT/expected" <<'EOF'
STDLIB_MIGRATION containers_json
string cplus-stdlib len=12
vector size=4 values= 1 4 9 16
json id=42 name=cplus ok=1
json vals 1 2 3
built {"id":42,"name":"cplus","ok":true}
STDLIB_MIGRATION_OK 27 0
EOF

if diff -u "$OUT/expected" "$OUT/stdout" >"$OUT/diff" 2>&1; then
    record ok output
else
    record fail output
    cat "$OUT/diff"
fi

printf 'STDLIB_MIGRATION_JSON %d %d %d\n' "$cases" "$pass" "$fail"
[ "$fail" -eq 0 ]
