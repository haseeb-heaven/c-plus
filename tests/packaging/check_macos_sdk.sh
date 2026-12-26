#!/bin/sh
# check_macos_sdk.sh <stage-dir>
#
# Regression check for the macOS C+ SDK shipping path.  It fails loudly on
# anything that would make the extracted tree depend on the builder's machine:
#
#   1. any non-system absolute dylib dependency or LC_RPATH in any shipped
#      Mach-O image (for example /opt/homebrew/opt/llvm/lib/...);
#   2. any @rpath dependency, or bundled dylib install name, that is not
#      shipped in lib/;
#   3. a bundled dylib without a provenance entry and licence text;
#   4. after moving the tree to an unrelated path: `c+ --version`, compiling
#      and running a C+ program, and building/running a C ABI consumer with
#      Homebrew off PATH and DYLD_* cleared, with DYLD_PRINT_LIBRARIES proving
#      no Homebrew library is loaded.
#
# An unpackaged `cmake --install` tree fails check 1; that is deliberate.
set -eu

SDK=${1:?usage: check_macos_sdk.sh <stage-dir>}
case $SDK in /*) ;; *) SDK=$PWD/$SDK ;; esac
[ -d "$SDK" ] || { echo "check_macos_sdk: no SDK dir: $SDK" >&2; exit 2; }

if [ "$(uname -s)" != Darwin ]; then
  echo "check_macos_sdk: skipped (macOS-only check)"
  exit 0
fi
[ -x "$SDK/bin/c+" ] || { echo "check_macos_sdk: no compiler at $SDK/bin/c+" >&2; exit 2; }

fail() {
  printf 'check_macos_sdk: FAIL: %s\n' "$*" >&2
  exit 1
}

is_relocatable() {
  case $1 in
    /usr/lib/*|/System/*) return 0 ;;
    @rpath|@rpath/*|@loader_path|@loader_path/*|@executable_path|@executable_path/*)
      return 0 ;;
    *) return 1 ;;
  esac
}

WORK=$(mktemp -d "${TMPDIR:-/tmp}/cplus-sdk-check.XXXXXX") ||
  { echo "check_macos_sdk: cannot create work dir" >&2; exit 2; }
# Canonicalise: TMPDIR on macOS ends with '/', and dyld prints normalized
# paths in DYLD_PRINT_LIBRARIES, so an unnormalised prefix would not match.
WORK=$(cd "$WORK" && pwd -P)
trap 'rm -rf "$WORK"' EXIT HUP INT TERM

# --- 1/2. load commands of every Mach-O image in the tree -------------------
IMAGES="$WORK/images"
find "$SDK" -type f \( -perm -u+x -o -name '*.dylib' -o -name '*.so' -o -name '*.so.*' \) -print |
  LC_ALL=C sort | while IFS= read -r f; do
    file -b "$f" 2>/dev/null | grep -q 'Mach-O' && printf '%s\n' "$f"
  done >"$IMAGES"
[ -s "$IMAGES" ] || fail "no Mach-O images found under $SDK"

while IFS= read -r img; do
  otool -L "$img" | tail -n +2 | awk '{print $1}' >"$WORK/deps"
  while IFS= read -r dep; do
    [ -n "$dep" ] || continue
    is_relocatable "$dep" ||
      fail "$img links the builder-local dependency $dep"
    case $dep in
      @rpath/*)
        [ -f "$SDK/lib/${dep#@rpath/}" ] ||
          fail "$img needs $dep, which is not shipped in lib/"
        ;;
    esac
  done <"$WORK/deps"

  otool -l "$img" |
    awk '/cmd LC_RPATH/{f=1; next} f && /^[ \t]*path /{sub(/^[ \t]*path /, ""); sub(/ \(offset.*$/, ""); print; f=0}' >"$WORK/rpaths"
  while IFS= read -r rp; do
    [ -n "$rp" ] || continue
    is_relocatable "$rp" ||
      fail "$img has the builder-local LC_RPATH $rp"
  done <"$WORK/rpaths"
done <"$IMAGES"
echo "check_macos_sdk: no builder-local dependency or rpath"

# --- 3. bundled dylibs keep provenance and licence text ---------------------
MANIFEST="$SDK/share/licenses/BUNDLED_DYLIBS.tsv"
[ -f "$MANIFEST" ] || fail "missing bundled-dylib provenance manifest: $MANIFEST"
for f in "$SDK"/lib/*.dylib; do
  [ -f "$f" ] || continue
  base=$(basename "$f")
  id=$(otool -D "$f" | sed -n 2p)
  case $id in
    @rpath/*) ;;
    *) fail "$f has the non-relocatable install name '$id'" ;;
  esac
  awk -F '\t' -v b="$base" '$1 == b { found = 1 } END { exit !found }' "$MANIFEST" ||
    fail "bundled $base has no provenance entry in $MANIFEST"
  awk -F '\t' -v b="$base" '$1 == b && $2 != "" && $3 != "" { found = 1 } END { exit !found }' "$MANIFEST" ||
    fail "provenance entry for $base lacks source or sha256"
  ls "$SDK/share/licenses/$base".* >/dev/null 2>&1 ||
    fail "bundled $base has no licence text under share/licenses/"
done
echo "check_macos_sdk: bundled dylib provenance and licences present"

# --- 4. relocate and run with a stripped environment ------------------------
RELOC="$WORK/elsewhere/relocated-sdk"
mkdir -p "$WORK/elsewhere" "$WORK/home"
cp -R "$SDK" "$RELOC"

run_clean() {
  env -i HOME="$WORK/home" TMPDIR="$WORK" PATH=/usr/bin:/bin \
    DYLD_PRINT_LIBRARIES=1 "$@"
}

assert_no_homebrew_loaded() {
  if grep -E '/(opt/homebrew|usr/local)/(opt/|Cellar/|lib/)' "$1" >/dev/null 2>&1; then
    grep -E '/(opt/homebrew|usr/local)/(opt/|Cellar/|lib/)' "$1" >&2
    fail "a builder-local (Homebrew) library was loaded at run time"
  fi
}

version_out=$(run_clean "$RELOC/bin/c+" --version 2>"$WORK/version.err") ||
  fail "relocated c+ --version failed: $(sed -n 1p "$WORK/version.err")"
[ -n "$version_out" ] || fail "relocated c+ --version printed nothing"
assert_no_homebrew_loaded "$WORK/version.err"
if ls "$RELOC"/lib/*.dylib >/dev/null 2>&1; then
  grep -q "$RELOC/lib/" "$WORK/version.err" ||
    fail "relocated c+ did not load its bundled libraries from $RELOC/lib"
fi
echo "check_macos_sdk: relocated c+ --version ran: $(printf '%s' "$version_out" | sed -n 1p)"

cat >"$WORK/smoke.cp" <<'EOF'
#include <stdio.h>
int main(void) {
    printf("sdk-relocated-ok\n");
    return 0;
}
EOF
if ! run_clean "$RELOC/bin/c+" "$WORK/smoke.cp" -o "$WORK/smoke" \
     >"$WORK/compile.out" 2>"$WORK/compile.err"; then
  cat "$WORK/compile.out" "$WORK/compile.err" >&2
  fail "relocated c+ could not compile a C+ program"
fi
assert_no_homebrew_loaded "$WORK/compile.err"
smoke_out=$(run_clean "$WORK/smoke" 2>"$WORK/smoke.err") ||
  fail "compiled C+ program did not run"
assert_no_homebrew_loaded "$WORK/smoke.err"
[ "$smoke_out" = "sdk-relocated-ok" ] ||
  fail "compiled C+ program printed '$smoke_out'"
echo "check_macos_sdk: relocated c+ compiled and ran a C+ program"

cat >"$WORK/consumer.c" <<'EOF'
#include "cplus/cplus.h"
int main(void) {
    void *p = cplus_alloc(sizeof(int));
    if (!p) return 1;
    cplus_release(p);
    return 0;
}
EOF
if ! run_clean cc -I"$RELOC/include" "$WORK/consumer.c" \
     "$RELOC/lib/libcplus_runtime.a" -o "$WORK/consumer" \
     >"$WORK/cc.out" 2>"$WORK/cc.err"; then
  cat "$WORK/cc.out" "$WORK/cc.err" >&2
  fail "C ABI consumer did not build against the relocated SDK"
fi
run_clean "$WORK/consumer" 2>"$WORK/consumer.err" ||
  fail "C ABI consumer failed against the relocated SDK"
assert_no_homebrew_loaded "$WORK/consumer.err"
echo "check_macos_sdk: relocated SDK C ABI consumer built and ran"

echo "check_macos_sdk: PASS ($SDK)"
