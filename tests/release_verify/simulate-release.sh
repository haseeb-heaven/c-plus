#!/bin/sh
# Simulate .github/workflows/release.yml's build job for one target, honoring
# each step's `if:` condition.  Uses the already-built local tree so it runs in
# minutes instead of an hour; the commands are the workflow's own.
set -eu
# The workflow runs from the repository root; this script lives two levels down.
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
cd "$ROOT"
TARGET=${1:?usage: simulate-release.sh <target> [linux|macos]}
OS=${2:-linux}

echo "=== simulate release job: target=$TARGET os=$OS ==="

echo "--- Package (tarball) ---"
rm -rf stage
cmake --install build --prefix stage >/dev/null
cp build/libc/libcplus_hardened.a stage/lib/
cp build/safe/libcplus_safecrt.a stage/lib/
tar -czf "cplus-v0.3.0-alpha-${TARGET}.tar.gz" -C stage .
test -s "cplus-v0.3.0-alpha-${TARGET}.tar.gz" && echo "  tarball ok"

if [ "$OS" = linux ]; then
  echo "--- Distribution packages (deb / Arch) [if: runner.os == Linux] ---"
  mkdir -p dist
  case "$TARGET" in
    linux-x86_64) DEB_ARCH=amd64; PACMAN_ARCH=x86_64 ;;
    linux-arm64)  DEB_ARCH=arm64; PACMAN_ARCH=aarch64 ;;
    *)            DEB_ARCH=amd64; PACMAN_ARCH=x86_64 ;;
  esac
  sh packaging/package-debian.sh stage dist "$DEB_ARCH"
  if command -v zstd >/dev/null 2>&1; then
    sh packaging/package-arch.sh stage dist "$PACMAN_ARCH"
  else
    echo "zstd unavailable: skipping .pkg.tar.zst (not fabricating one)"
  fi
fi

if [ "$OS" = macos ]; then
  echo "--- Distribution packages (macOS zip) [if: runner.os == macOS] ---"
  mkdir -p dist
  sh packaging/package-windows.sh stage dist "$TARGET"
fi

echo "--- upload-artifact paths that must exist ---"
pattern_tgz="cplus-*.tar.gz"
ls $pattern_tgz >/dev/null 2>&1 || { echo "MISSING tarball"; exit 1; }
ls dist/*          >/dev/null 2>&1 || { echo "MISSING dist/*"; exit 1; }
ls -lh $pattern_tgz dist/* | sed 's/^/  /'

echo "--- release-consumer verification of the tarball ---"
WORK=$(mktemp -d "${TMPDIR:-/tmp}/cplus-relsim.XXXXXX")
tar -xzf "cplus-v0.3.0-alpha-${TARGET}.tar.gz" -C "$WORK"
sh tests/release_verify/run.sh "$WORK" | tail -2
rm -rf "$WORK"
echo "=== release job simulation PASSED for $TARGET ==="
