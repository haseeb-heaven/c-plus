#!/bin/sh
# package-windows.sh -- assemble a C+ SDK archive (.zip) for any target.
#
#   sh packaging/package-windows.sh <stage-dir> <output-dir> [target] [release-tag]
#
# <stage-dir> is an installed C+ tree (bin/c+ or bin/c+.exe, include/**,
# stdlib/**, third_party/ctl/**, lib/**, share/cplus/**).  A .zip is the SDK
# archive shipped next to the relocatable tarball on every release target.
# package-macos.sh already calls this script for its SDK .zip, and the Linux
# and Windows release jobs call it directly.
#
# This script only packages what it is given.  It never fabricates a compiler
# binary: if the target's compiler executable is absent the SDK-source archive
# is still produced and the missing compiler is reported, so the artifact set
# stays honest about what a CI run actually built.
set -eu

STAGE=${1:?usage: package-windows.sh <stage-dir> <output-dir> [target] [release-tag]}
OUT=${2:?usage: package-windows.sh <stage-dir> <output-dir> [target] [release-tag]}
TARGET=${3:-windows-x86_64}
TAG=${4:-}

VERSION=$(sed -n 's/^ *VERSION \([0-9][0-9.]*\).*/\1/p' "$(dirname "$0")/../CMakeLists.txt" | head -1)
[ -n "$VERSION" ] || VERSION=0.0.0
TAG=${TAG:-v${VERSION}-alpha}

# Resolve both paths to absolute form first: the archive is written after a
# `cd` into a scratch directory, so a relative <output-dir> (CI passes `dist`)
# would otherwise be created relative to that scratch tree.
case $STAGE in /*) ;; *) STAGE=$PWD/$STAGE ;; esac
case $OUT in /*) ;; *) OUT=$PWD/$OUT ;; esac
[ -d "$STAGE" ] || { echo "package-windows: no stage dir: $STAGE" >&2; exit 2; }
mkdir -p "$OUT"

WORK=$(mktemp -d "${TMPDIR:-/tmp}/cplus-win.XXXXXX")
trap 'rm -rf "$WORK"' EXIT HUP INT TERM
DATA="$WORK/cplus-${TAG}-${TARGET}"
mkdir -p "$DATA"
cp -R "$STAGE"/. "$DATA"/

COMPILER=missing
case "$TARGET" in
  windows-*)
    # The Windows compiler executable is bin/c+.exe; a bare bin/c+ is a
    # non-Windows binary and does not make this archive runnable on Windows.
    if [ -f "$DATA/bin/c+.exe" ]; then
      COMPILER=present
    fi
    ;;
  *)
    if [ -f "$DATA/bin/c+" ]; then
      COMPILER=present
    fi
    ;;
esac

cat >"$DATA/PLATFORM_STATUS.txt" <<EOF
C+ v${VERSION}-alpha SDK for $TARGET

compiler_binary: $COMPILER
  present  = a runnable compiler binary for $TARGET is in this archive
  missing  = this archive carries the SDK only, no usable compiler binary

Standard libraries: unchanged C stdlib and C ABI; the C+ stdlib (stdlib/,
third_party/ctl) is optional.  See SDK_README.md.
EOF

ARCHIVE="$OUT/cplus-${TAG}-${TARGET}.zip"
if command -v zip >/dev/null 2>&1; then
  ( cd "$WORK" && zip -q -r -X "$ARCHIVE" "cplus-${TAG}-${TARGET}" )
else
  # Fall back to Python's zipfile, which is available on every runner.
  python3 - "$WORK" "$ARCHIVE" "cplus-${TAG}-${TARGET}" <<'PY'
import os, sys, zipfile
root, archive, top = sys.argv[1], sys.argv[2], sys.argv[3]
base = os.path.join(root, top)
with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
    for dirpath, _, names in os.walk(base):
        for n in names:
            full = os.path.join(dirpath, n)
            z.write(full, os.path.relpath(full, root))
PY
fi

[ -s "$ARCHIVE" ] || { echo "package-windows: archive was not created" >&2; exit 1; }
echo "package-windows: $ARCHIVE ($(du -h "$ARCHIVE" | awk '{print $1}')) compiler=$COMPILER"
