#!/bin/sh
# package-arch.sh -- build an Arch Linux package (.pkg.tar.zst) from a C+ stage.
#
#   sh packaging/package-arch.sh <stage-dir> <output-dir> [arch]
#
# An Arch package is a tar archive of the filesystem payload plus `.PKGINFO`
# (and optionally `.BUILDINFO` / `.MTREE`).  `makepkg` is the normal producer,
# but it insists on running inside a PKGBUILD directory with a source tree;
# here the payload already exists, so the archive is assembled directly.  The
# result has the same shape pacman expects: `.PKGINFO` first, payload after,
# filename `<pkgname>-<pkgver>-<arch>.pkg.tar.zst`.
#
# A PKGBUILD is also written next to the output so a user can rebuild the
# package from the released SDK tarball with `makepkg -p`.
set -eu

STAGE=${1:?usage: package-arch.sh <stage-dir> <output-dir> [arch]}
OUT=${2:?usage: package-arch.sh <stage-dir> <output-dir> [arch]}
ARCH=${3:-$(uname -m)}

VERSION=$(sed -n 's/^ *VERSION \([0-9][0-9.]*\).*/\1/p' "$(dirname "$0")/../CMakeLists.txt" | head -1)
[ -n "$VERSION" ] || VERSION=0.0.0
PKGVER="${VERSION}_alpha"
PKGNAME=cplus

# Resolve both paths to absolute form first: the archive is written after a
# `cd` into a scratch directory, so a relative <output-dir> (CI passes `dist`)
# would otherwise be created relative to that scratch tree.
case $STAGE in /*) ;; *) STAGE=$PWD/$STAGE ;; esac
case $OUT in /*) ;; *) OUT=$PWD/$OUT ;; esac
[ -d "$STAGE" ] || { echo "package-arch: no stage dir: $STAGE" >&2; exit 2; }
[ -x "$STAGE/bin/c+" ] || { echo "package-arch: stage is missing bin/c+" >&2; exit 2; }
mkdir -p "$OUT"

if ! command -v zstd >/dev/null 2>&1; then
  echo "package-arch: zstd is required to write a .pkg.tar.zst" >&2
  exit 2
fi

WORK=$(mktemp -d "${TMPDIR:-/tmp}/cplus-arch.XXXXXX")
trap 'rm -rf "$WORK"' EXIT HUP INT TERM
DATA="$WORK/data"
mkdir -p "$DATA"

cp -R "$STAGE"/. "$DATA"/
chmod 0755 "$DATA/bin/c+"

# Move the SDK data trees under share/cplus, and point the installed metadata
# at that location so the package owns no /stdlib or /third_party.
mkdir -p "$DATA/share/cplus"
if [ -d "$DATA/stdlib" ]; then
  mv "$DATA/stdlib" "$DATA/share/cplus/stdlib"
fi
if [ -d "$DATA/third_party" ]; then
  mv "$DATA/third_party" "$DATA/share/cplus/third_party"
fi
PC="$DATA/lib/pkgconfig/cplus.pc"
if [ -f "$PC" ]; then
  sed 's|^stdlibdir=${prefix}/stdlib$|stdlibdir=${prefix}/share/cplus/stdlib|' \
    "$PC" >"$PC.tmp" && mv "$PC.tmp" "$PC"
fi
CMAKE_CFG="$DATA/lib/cmake/cplus/cplus-config.cmake"
if [ -f "$CMAKE_CFG" ]; then
  sed 's|set(CPLUS_STDLIB_DIR "${CPLUS_PREFIX}/stdlib")|set(CPLUS_STDLIB_DIR "${CPLUS_PREFIX}/share/cplus/stdlib")|' \
    "$CMAKE_CFG" >"$CMAKE_CFG.tmp" && mv "$CMAKE_CFG.tmp" "$CMAKE_CFG"
fi

# `du -sb` is GNU-only; `du -sk` is portable across BSD and Linux.
SIZE=$(du -sk "$DATA" | awk '{print $1 * 1024}')

cat >"$DATA/.PKGINFO" <<EOF
pkgname = $PKGNAME
pkgbase = $PKGNAME
pkgver = $PKGVER
pkgdesc = C+ compiler and SDK (alpha): C-compatible safety-checking toolchain
url = https://github.com/haseeb-heaven/c-plus
builddate = $(date -u +%s)
packager = Haseeb Heaven <haseeb_heaven@yahoo.com>
size = $SIZE
arch = $ARCH
license = MIT
depend = glibc
depend = clang
EOF

# A committed PKGBUILD keeps the package reproducible without this script.
cat >"$OUT/PKGBUILD" <<EOF
# Maintainer: Haseeb Heaven <haseeb_heaven@yahoo.com>
pkgname=$PKGNAME
pkgver=$PKGVER
pkgrel=1
pkgdesc='C+ compiler and SDK (alpha): C-compatible safety-checking toolchain'
arch=('$ARCH')
url='https://github.com/haseeb-heaven/c-plus'
license=('MIT')
depends=('glibc' 'clang')
options=('!strip')
# The release tarball already contains an installed tree; repackage it and
# place the SDK data trees under share/cplus like package-arch.sh does.
package() {
  cp -R "\$srcdir"/cplus-v${VERSION}-alpha-*/. "\$pkgdir"/
  mkdir -p "\$pkgdir/share/cplus"
  if [ -d "\$pkgdir/stdlib" ]; then
    mv "\$pkgdir/stdlib" "\$pkgdir/share/cplus/stdlib"
  fi
  if [ -d "\$pkgdir/third_party" ]; then
    mv "\$pkgdir/third_party" "\$pkgdir/share/cplus/third_party"
  fi
  pc="\$pkgdir/lib/pkgconfig/cplus.pc"
  if [ -f "\$pc" ]; then
    sed -i 's|^stdlibdir=\${prefix}/stdlib$|stdlibdir=\${prefix}/share/cplus/stdlib|' "\$pc"
  fi
  cfg="\$pkgdir/lib/cmake/cplus/cplus-config.cmake"
  if [ -f "\$cfg" ]; then
    sed -i 's|set(CPLUS_STDLIB_DIR "\${CPLUS_PREFIX}/stdlib")|set(CPLUS_STDLIB_DIR "\${CPLUS_PREFIX}/share/cplus/stdlib")|' "\$cfg"
  fi
}
EOF

TARBALL="$OUT/${PKGNAME}-${PKGVER}-${ARCH}.pkg.tar.zst"
# pacman reads the archive members in order, so .PKGINFO is written first.
# `.PKGINFO` is matched twice by the two globs below; `tar -T -` with the
# de-duplicated list keeps exactly one entry.
( cd "$DATA" && printf '%s\n' .PKGINFO .[!.]* * | sort -u | tar --zstd -cf "$TARBALL" -T - )

# Fail closed: .PKGINFO must be the FIRST member so pacman reads it.
# Capture the listing rather than piping into `head`/`grep -q`: closing the
# pipe early makes tar die on SIGPIPE and prints a spurious
# "tar: stdout: write error".
LISTING=$(tar --zstd -tf "$TARBALL")
FIRST=$(printf '%s\n' "$LISTING" | sed -n '1p')
[ "$FIRST" = ".PKGINFO" ] || {
  echo "package-arch: first member is '$FIRST', expected .PKGINFO" >&2
  exit 1
}
printf '%s\n' "$LISTING" | grep -qx '\.PKGINFO' || {
  echo "package-arch: .PKGINFO missing from archive" >&2
  exit 1
}

echo "package-arch: $TARBALL ($(du -h "$TARBALL" | awk '{print $1}'))"
