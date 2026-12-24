#!/bin/sh
# package-debian.sh -- build a Debian (.deb) package from an installed C+ stage.
#
#   sh packaging/package-debian.sh <stage-dir> <output-dir> [arch]
#
# <stage-dir> is exactly what `cmake --install build --prefix <stage-dir>`
# produces plus the hardened/safecrt archives; the layout is
#   bin/c+  include/**  stdlib/**  third_party/ctl/**  lib/*.a  share/cplus/**
#
# The package installs that tree under /usr, moving the SDK data trees
# (stdlib/, third_party/) to /usr/share/cplus so the package owns no
# /usr/stdlib or /usr/third_party.  The driver resolves share/cplus relative
# to bin/c+ and the pkg-config/CMake metadata is updated to match.
#
# A .deb is an `ar` archive whose first member is `debian-binary`, followed by
# `control.tar.gz` and `data.tar.gz`.  `dpkg-deb` builds it in one step when
# present; otherwise this script assembles the same three members with `ar`,
# which is what makes the result a real .deb rather than a renamed tarball.
set -eu

STAGE=${1:?usage: package-debian.sh <stage-dir> <output-dir> [arch]}
OUT=${2:?usage: package-debian.sh <stage-dir> <output-dir> [arch]}
ARCH=${3:-$(dpkg --print-architecture 2>/dev/null || echo amd64)}

VERSION=$(sed -n 's/^ *VERSION \([0-9][0-9.]*\).*/\1/p' "$(dirname "$0")/../CMakeLists.txt" | head -1)
[ -n "$VERSION" ] || VERSION=0.0.0
# Debian versions may not contain the upstream alpha suffix in the numeric
# field; keep it in the revision so the filename and metadata agree.
DEB_VERSION="${VERSION}-alpha"
PKG=cplus
# Repository licence, for the package's copyright file.
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)

# Resolve both paths to absolute form first: the archive is written after a
# `cd` into a scratch directory, so a relative <output-dir> (CI passes `dist`)
# would otherwise be created relative to that scratch tree.
case $STAGE in /*) ;; *) STAGE=$PWD/$STAGE ;; esac
case $OUT in /*) ;; *) OUT=$PWD/$OUT ;; esac
[ -d "$STAGE" ] || { echo "package-debian: no stage dir: $STAGE" >&2; exit 2; }
[ -x "$STAGE/bin/c+" ] || { echo "package-debian: stage is missing bin/c+" >&2; exit 2; }
mkdir -p "$OUT"

WORK=$(mktemp -d "${TMPDIR:-/tmp}/cplus-deb.XXXXXX")
trap 'rm -rf "$WORK"' EXIT HUP INT TERM
DATA="$WORK/data"
# dpkg-deb --build expects the control tree INSIDE the payload root, as
# <root>/DEBIAN/{control,md5sums,...}; the `ar` fallback below packs the same
# directory as control.tar.gz.  One location therefore serves both producers.
mkdir -p "$DATA/usr" "$DATA/DEBIAN"

# --- payload: the whole stage under /usr ------------------------------------
cp -R "$STAGE"/. "$DATA/usr/"
chmod 0755 "$DATA/usr/bin/c+"

# Move the SDK data trees under share/cplus, and point the installed metadata
# at that location so cplus_stdlibdir matches the package payload.
mkdir -p "$DATA/usr/share/cplus"
if [ -d "$DATA/usr/stdlib" ]; then
  mv "$DATA/usr/stdlib" "$DATA/usr/share/cplus/stdlib"
fi
if [ -d "$DATA/usr/third_party" ]; then
  mv "$DATA/usr/third_party" "$DATA/usr/share/cplus/third_party"
fi
PC="$DATA/usr/lib/pkgconfig/cplus.pc"
if [ -f "$PC" ]; then
  sed 's|^stdlibdir=${prefix}/stdlib$|stdlibdir=${prefix}/share/cplus/stdlib|' \
    "$PC" >"$PC.tmp" && mv "$PC.tmp" "$PC"
fi
CMAKE_CFG="$DATA/usr/lib/cmake/cplus/cplus-config.cmake"
if [ -f "$CMAKE_CFG" ]; then
  sed 's|set(CPLUS_STDLIB_DIR "${CPLUS_PREFIX}/stdlib")|set(CPLUS_STDLIB_DIR "${CPLUS_PREFIX}/share/cplus/stdlib")|' \
    "$CMAKE_CFG" >"$CMAKE_CFG.tmp" && mv "$CMAKE_CFG.tmp" "$CMAKE_CFG"
fi

INSTALLED_KB=$(du -sk "$DATA" | awk '{print $1}')

# Depends names every shared library the driver loads itself, read from the
# built binary with `llvm-readelf --dynamic` (NEEDED: libz, libzstd, libtinfo,
# libstdc++, libm, libgcc_s, libc).  Declaring only libc6 let dpkg install a
# driver that could not start on a minimal system.  clang stays a Recommends
# because the driver's backend is a separate, optional toolchain choice.
cat >"$DATA/DEBIAN/control" <<EOF
Package: $PKG
Version: $DEB_VERSION
Section: devel
Priority: optional
Architecture: $ARCH
Maintainer: Haseeb Heaven <haseeb_heaven@yahoo.com>
Installed-Size: $INSTALLED_KB
Depends: libc6, libzstd1, zlib1g, libtinfo6, libstdc++6
Recommends: clang
Homepage: https://github.com/haseeb-heaven/c-plus
Description: C+ compiler and SDK (alpha)
 C+ is a C-compatible language adding compiler-assisted safety checks,
 deterministic RAII and optional heap-free C++-style stdlib containers.
 This package ships the c+ driver, the runtime archive, the optional
 hardened/SafeCRT archives, the C headers and the optional C+ stdlib sources.
 The original C standard libraries and the C ABI are unchanged and usable
 without any C+ stdlib header.
EOF

mkdir -p "$DATA/usr/share/doc/$PKG"
cp "$ROOT/LICENSE" "$DATA/usr/share/doc/$PKG/copyright"
chmod 0644 "$DATA/usr/share/doc/$PKG/copyright"

TARBALL="$OUT/cplus_${DEB_VERSION}_${ARCH}.deb"

if command -v dpkg-deb >/dev/null 2>&1; then
  # dpkg-deb reads <root>/DEBIAN and excludes it from the payload for us.
  dpkg-deb --root-owner-group -Zgzip --build "$DATA" "$TARBALL" >/dev/null
else
  # Same three members, assembled by hand.  `DEBIAN/` is the control tree;
  # dpkg looks for `control` at its top level, so name the tarball accordingly.
  ( cd "$DATA" && tar -czf "$WORK/data.tar.gz" --owner=0 --group=0 \
      --exclude=./DEBIAN . )
  ( cd "$DATA/DEBIAN" && tar -czf "$WORK/control.tar.gz" --owner=0 --group=0 . )
  printf '2.0\n' >"$WORK/debian-binary"
  ( cd "$WORK" && ar rc "$TARBALL" debian-binary control.tar.gz data.tar.gz )
fi

# Fail closed if the archive is not shaped like a Debian package.
AR_MAGIC=$(head -c 8 "$TARBALL")
[ "$AR_MAGIC" = '!<arch>' ] || { echo "package-debian: not an ar archive" >&2; exit 1; }
MEMBERS=$(ar t "$TARBALL" 2>/dev/null | tr '\n' ' ')
case "$MEMBERS" in
  'debian-binary control.tar.gz data.tar.gz '*) ;;
  *) echo "package-debian: unexpected members: $MEMBERS" >&2; exit 1 ;;
esac

echo "package-debian: $TARBALL ($(du -h "$TARBALL" | awk '{print $1}'))"
