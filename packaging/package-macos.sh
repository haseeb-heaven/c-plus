#!/bin/sh
# package-macos.sh -- assemble a relocatable macOS C+ toolchain tarball and SDK zip.
#
#   sh packaging/package-macos.sh <stage-dir> <output-dir> [target] [release-tag]
#
# <stage-dir> is a `cmake --install` tree (bin/c+, lib/, include/, stdlib/,
# third_party/, share/).  The installed `c+` links Homebrew's LLVM, z3 and zstd
# by absolute path (/opt/homebrew/opt/...), so a tarball built on a CI runner
# only ran on that runner.  This script makes the tree self-contained at package
# time, without touching how the compiler itself is built:
#
#   1. discover every non-system dylib every shipped Mach-O image (transitively)
#      needs;
#   2. copy each one into <stage>/lib, keep its licence text in
#      <stage>/share/licenses and record source path, hash and version in
#      <stage>/share/licenses/BUNDLED_DYLIBS.tsv;
#   3. rewrite the copies' install name and every image's load commands from
#      the builder's absolute path to @rpath/<basename>, and strip any absolute
#      builder LC_RPATH;
#   4. add LC_RPATH @executable_path/../lib to executables and @loader_path to
#      bundled dylibs, so the copies resolve inside the unpacked tree;
#   5. re-sign each modified Mach-O ad-hoc.  install_name_tool invalidates the
#      existing signature and Apple silicon refuses to load an invalidly signed
#      image, so skipping this would ship a compiler that cannot start.
#
# Then it verifies what it produced instead of asserting success: no
# non-system absolute dependency or rpath may remain in any shipped Mach-O
# image, every image must verify, and tests/packaging/check_macos_sdk.sh moves
# the tree to an unrelated path and runs `c+` with the environment stripped.
# Any failed check exits non-zero and no archive is written.
#
# Only the dynamic dependencies are bundled.  The C+ backend is the *system*
# clang (/usr/bin/clang) and Apple's frameworks come from the OS, so the
# resulting tree needs a macOS version with a matching SDK, not Homebrew.
set -eu

STAGE=${1:?usage: package-macos.sh <stage-dir> <output-dir> [target] [release-tag]}
OUT=${2:?usage: package-macos.sh <stage-dir> <output-dir> [target] [release-tag]}
TARGET=${3:-macos-arm64}
TAG=${4:-}

VERSION=$(sed -n 's/^ *VERSION \([0-9][0-9.]*\).*/\1/p' "$(dirname "$0")/../CMakeLists.txt" | head -1)
[ -n "$VERSION" ] || VERSION=0.0.0

# <output-dir> is used after a `cd` into the stage tree below, so make both
# arguments absolute first (the same bug that once produced a .deb outside the
# upload directory).
case $STAGE in /*) ;; *) STAGE=$PWD/$STAGE ;; esac
case $OUT in /*) ;; *) OUT=$PWD/$OUT ;; esac
[ -d "$STAGE" ] || { echo "package-macos: no stage dir: $STAGE" >&2; exit 2; }
[ -x "$STAGE/bin/c+" ] || { echo "package-macos: no compiler at $STAGE/bin/c+" >&2; exit 2; }
mkdir -p "$OUT"
mkdir -p "$STAGE/lib" "$STAGE/share/licenses"

die() {
  printf 'package-macos: FAIL: %s\n' "$*" >&2
  exit 1
}

# A dependency that ships with the OS or that resolves through an @rpath /
# @loader_path / @executable_path placeholder is relocatable.  An absolute path
# outside those prefixes is a builder-local dependency and must be bundled (or,
# for an LC_RPATH, removed).
is_relocatable_dep() {
  case $1 in
    /usr/lib/*|/System/*) return 0 ;;
    @rpath|@rpath/*|@loader_path|@loader_path/*|@executable_path|@executable_path/*)
      return 0 ;;
    *) return 1 ;;
  esac
}

# Every Mach-O image the stage ships (executables, dylibs, helpers), in a
# stable order.  Checking only bin/c+ once let a second linked binary ship with
# Homebrew paths.
macho_files() {
  find "$STAGE" -type f \( -perm -u+x -o -name '*.dylib' -o -name '*.so' -o -name '*.so.*' \) -print |
    LC_ALL=C sort | while IFS= read -r f; do
      file -b "$f" 2>/dev/null | grep -q 'Mach-O' && printf '%s\n' "$f"
    done
}

# Print the direct, builder-local dependencies of one Mach-O image.
dynamic_deps() {
  otool -L "$1" 2>/dev/null | tail -n +2 | awk '{print $1}'
}

# Print every LC_RPATH value recorded in one Mach-O image.
image_rpaths() {
  otool -l "$1" 2>/dev/null |
    awk '/cmd LC_RPATH/{f=1; next} f && /^[ \t]*path /{sub(/^[ \t]*path /, ""); sub(/ \(offset.*$/, ""); print; f=0}'
}

# Current binary version recorded in the install name of a dylib.
dylib_current_version() {
  otool -L "$1" 2>/dev/null | sed -n '2p' | sed -n 's/.*current version \([^)]*\)).*/\1/p'
}

# Keep the licence text(s) of a bundled dylib next to the tree's own licence.
# A bundled library whose licence cannot be found must not ship silently.
bundle_licences() {
  dep=$1
  base=$2
  dir=$(dirname "$dep")
  root=""
  depth=0
  while [ "$depth" -lt 5 ]; do
    for cand in LICENSE LICENSE.TXT LICENSE.txt LICENSE.md COPYING COPYING.TXT COPYING.txt COPYING.md COPYING.LIB NOTICE; do
      if [ -f "$dir/$cand" ]; then
        root=$dir
        break
      fi
    done
    [ -n "$root" ] && break
    [ "$dir" = "/" ] && break
    dir=$(dirname "$dir")
    depth=$((depth + 1))
  done
  [ -n "$root" ] || die "no licence text found for bundled $base (source $dep)"
  for lic in "$root"/LICENSE* "$root"/COPYING*; do
    [ -f "$lic" ] || continue
    cp "$lic" "$STAGE/share/licenses/$base.$(basename "$lic")" ||
      die "cannot copy licence $lic for bundled $base"
  done
}

PROVENANCE="$STAGE/share/licenses/BUNDLED_DYLIBS.tsv"
printf '# library\tsource\tsha256\tcurrent-version\tlicences\n' >"$PROVENANCE"

# discover -- recursively collect every non-system dependency of every shipped
# Mach-O image.  Each bundled dylib is copied to lib/<basename>; a name
# collision would make one library shadow another, which is a packaging bug
# worth failing on.
queue=$(macho_files)
seen=""
while [ -n "$queue" ]; do
  set -- $queue
  queue=""
  for image in "$@"; do
    case " $seen " in *" $image "*) continue ;; esac
    seen="$seen $image"
    for dep in $(dynamic_deps "$image"); do
      is_relocatable_dep "$dep" && continue
      base=$(basename "$dep")
      if [ -e "$STAGE/lib/$base" ] && [ "$STAGE/lib/$base" != "$dep" ] &&
         ! cmp -s "$dep" "$STAGE/lib/$base"; then
        die "two different libraries share the name '$base'"
      fi
      if [ ! -f "$STAGE/lib/$base" ]; then
        cp "$dep" "$STAGE/lib/$base" || die "cannot copy $dep"
        chmod u+w "$STAGE/lib/$base"
        bundle_licences "$dep" "$base"
        sha=$(shasum -a 256 "$dep" | awk '{print $1}')
        ver=$(dylib_current_version "$dep")
        printf '%s\t%s\t%s\t%s\t%s\n' "$base" "$dep" "$sha" "$ver" \
          "share/licenses/$base.*" >>"$PROVENANCE"
        printf 'bundled: %s -> lib/%s\n' "$dep" "$base"
      fi
      queue="$queue $dep"
    done
  done
done

# Rewrite the absolute builder paths, strip builder-local rpaths, in every
# Mach-O image that remains in the stage.  Deps are re-read per image rather
# than assuming a dependency set, so the rewrite list is exactly what the
# linker recorded.
for img in $(macho_files); do
  for rp in $(image_rpaths "$img"); do
    is_relocatable_dep "$rp" || install_name_tool -delete_rpath "$rp" "$img"
  done
  for dep in $(dynamic_deps "$img"); do
    is_relocatable_dep "$dep" && continue
    base=$(basename "$dep")
    [ -f "$STAGE/lib/$base" ] || die "dependency $dep of $img was not bundled"
    install_name_tool -change "$dep" "@rpath/$base" "$img"
  done
done

# Give every bundled copy an @rpath install name and a search path relative to
# its own directory, so a dylib's own dependencies (libLLVM needs z3 and zstd)
# resolve from the same lib/ directory.
for f in "$STAGE"/lib/*.dylib; do
  [ -f "$f" ] || continue
  base=$(basename "$f")
  install_name_tool -id "@rpath/$base" "$f"
  image_rpaths "$f" | grep -q '^@loader_path' ||
    install_name_tool -add_rpath @loader_path "$f"
done

for img in $(macho_files); do
  case $img in
    "$STAGE"/lib/*) continue ;;
  esac
  image_rpaths "$img" | grep -qx '@executable_path/../lib' ||
    install_name_tool -add_rpath @executable_path/../lib "$img"
done

# install_name_tool invalidates the signature; re-sign ad-hoc.
for img in $(macho_files); do
  codesign --force --sign - --timestamp=none "$img" >/dev/null 2>&1 ||
    die "codesign failed for $img"
done

# --- verification ---------------------------------------------------------
# 1. No builder-local absolute dependency or rpath may survive, and every
#    @rpath entry must name a file this archive actually contains.
for img in $(macho_files); do
  for dep in $(dynamic_deps "$img"); do
    is_relocatable_dep "$dep" ||
      die "$img still depends on the builder-local path $dep"
    case $dep in
      @rpath/*)
        [ -f "$STAGE/lib/${dep#@rpath/}" ] ||
          die "$img needs $dep, which is not in lib/"
        ;;
    esac
  done
  for rp in $(image_rpaths "$img"); do
    is_relocatable_dep "$rp" ||
      die "$img still has the builder-local rpath $rp"
  done
done
for f in "$STAGE"/lib/*.dylib; do
  [ -f "$f" ] || continue
  id=$(otool -D "$f" | sed -n 2p)
  case $id in
    @rpath/*) ;;
    *) die "$f has the non-relocatable install name '$id'" ;;
  esac
done
printf 'verify: no builder-local dependency or rpath remains; every @rpath entry ships in lib/\n'

# 2. Every image must verify, so Apple silicon will load it.
for img in $(macho_files); do
  codesign --verify --no-strict "$img" >/dev/null 2>&1 ||
    die "$img does not pass codesign --verify"
done
printf 'verify: ad-hoc signatures valid\n'

# 3. Relocate the tree to an unrelated path and run it with Homebrew off PATH
#    and DYLD_* cleared (compiles a C+ program and a C ABI consumer too).
CHECKER=$(dirname "$0")/../tests/packaging/check_macos_sdk.sh
if [ -f "$CHECKER" ]; then
  sh "$CHECKER" "$STAGE" || die "relocatability check failed"
else
  version_out=$(env -u DYLD_LIBRARY_PATH -u DYLD_FALLBACK_LIBRARY_PATH \
    DYLD_FALLBACK_LIBRARY_PATH= "$STAGE/bin/c+" --version 2>&1) ||
    die "packaged bin/c+ --version failed: $version_out"
  printf 'verify: packaged compiler ran: %s\n' "$(printf '%s' "$version_out" | sed -n 1p)"
fi

# --- archives -------------------------------------------------------------
# The archive is built deterministically instead of optimistically: a sorted
# member list, uid/gid 0, empty user/group names, every mtime pinned to one
# instant, gzip -n (no embedded timestamp).  bsdtar (macOS /usr/bin/tar) has no
# --sort/--mtime, so the ordering comes from the sorted -T list and the mtimes
# are normalised in the stage tree first.
RELEASE_TAG=${TAG:-v${VERSION}-alpha}
TARBALL="$OUT/cplus-${RELEASE_TAG}-${TARGET}.tar.gz"
EPOCH_TIME=${SOURCE_DATE_EPOCH:-0}
STAMP=$(date -u -r "$EPOCH_TIME" +%Y%m%d%H%M.%S 2>/dev/null || echo 197001010000.00)
( cd "$STAGE" && TZ=UTC find . -exec touch -h -t "$STAMP" {} + 2>/dev/null ) ||
  die "cannot normalise mtimes in the stage tree"
( cd "$STAGE" && find . -print | LC_ALL=C sort >"$OUT/.filelist" ) ||
  die "cannot list the stage tree"
tar --no-recursion --format ustar --uid 0 --gid 0 --uname "" --gname "" \
  -cf "$OUT/.stage.tar" -C "$STAGE" -T "$OUT/.filelist" ||
  die "tar failed"
gzip -n -9 -c "$OUT/.stage.tar" >"$TARBALL" || die "gzip failed"
rm -f "$OUT/.stage.tar" "$OUT/.filelist"
[ -s "$TARBALL" ] || die "tarball was not created"
# A tarball that does not contain the compiler is not a release artifact; the
# size check alone once let an empty gzip through.
tar -tzf "$TARBALL" | grep -qx './bin/c+' ||
  die "tarball does not contain ./bin/c+"
printf 'package-macos: %s (%s, %s members)\n' "$TARBALL" \
  "$(du -h "$TARBALL" | awk '{print $1}')" "$(tar -tzf "$TARBALL" | wc -l | tr -d ' ')"

# The SDK .zip is the same tree in the archive format Windows/macOS users
# expect on extraction.  package-windows.sh already owns the zip layout and the
# PLATFORM_STATUS.txt honesty note, so call it rather than duplicating it.
if [ -f "$(dirname "$0")/package-windows.sh" ]; then
  sh "$(dirname "$0")/package-windows.sh" "$STAGE" "$OUT" "$TARGET" "$RELEASE_TAG"
fi

printf 'package-macos: bundled dylibs: %s\n' \
  "$(sed -n '/^#/d; s/^\([^\t]*\)\t.*/\1/p' "$PROVENANCE" | tr '\n' ' ')"
