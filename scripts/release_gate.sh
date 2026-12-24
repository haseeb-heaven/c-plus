#!/bin/sh
# scripts/release_gate.sh -- decide what a release may publish, and write its notes.
#
#   sh scripts/release_gate.sh <assets-dir> <release-tag> [notes-out]
#
# Inputs
#   <assets-dir>   directory holding the downloaded CI artifacts (searched
#                  recursively; every build artifact contributes a tarball at
#                  its root and distribution packages under dist/)
#   <release-tag>  the tag being released, e.g. v0.3.3-alpha
#   [notes-out]    optional path to write the Markdown release body to
#
# Environment (optional)
#   BUILD_STATUSES  space-separated "<target>=<conclusion>" pairs from the
#                   workflow's build jobs (success, failure, cancelled,
#                   timed_out, skipped).  A missing target names its cause
#                   instead of guessing.
#   SOURCE_DATE_EPOCH  recorded in the notes when set.
#   ASSET_LIST_OUT  optional path to write the publishable asset paths to,
#                   one per line, for the workflow's upload step.
#
# Exit status
#   0  the asset set may be published as-is
#   3  a core package is missing -- publish must not happen
#
# The gate is deliberately not all-or-nothing: a target whose runner never
# produced an artifact is named in the notes and left out, because the
# alternative (refusing to publish anything) turned one broken runner into a
# release that had to be assembled by hand.  The set that must never ship is
# the one without the core Linux packages, and that still exits 3.
set -eu

ASSETS=${1:?usage: release_gate.sh <assets-dir> <release-tag> [notes-out]}
TAG=${2:?usage: release_gate.sh <assets-dir> <release-tag> [notes-out]}
NOTES=${3:-}

[ -d "$ASSETS" ] || { echo "release_gate: no asset directory: $ASSETS" >&2; exit 2; }

EXPECTED_TARGETS="linux-x86_64 linux-arm64 macos-arm64 macos-x86_64 windows-x86_64 windows-arm64"

# --- collect ---------------------------------------------------------------
# Only regular files, and only real artifact types: the artifact download
# leaves directories behind, and the Python* packaging helpers leave a PKGBUILD
# under dist/ that is part of the package build, not a release asset.
asset_list=$(find "$ASSETS" -type f | LC_ALL=C sort |
  grep -E '\.(tar\.gz|deb|pkg\.tar\.zst|zip)$')
[ -n "$asset_list" ] || { echo "release_gate: no assets under $ASSETS" >&2; exit 3; }

# status_for <target>: the build job conclusion recorded by the workflow, or
# "unknown" when it could not be read.
status_for() {
  for pair in ${BUILD_STATUSES:-}; do
    case $pair in
      "$1="*) printf '%s' "${pair#*=}"; return 0 ;;
    esac
  done
  printf 'unknown'
}

has_asset() {
  # shellcheck disable=SC2086  # deliberate word splitting of the file list
  printf '%s\n' $asset_list | grep -q "/$1\$"
}
has_suffix() {
  # shellcheck disable=SC2086
  printf '%s\n' $asset_list | grep -q "$1\$"
}

# A target counts as built when its compiler artifact is present: the Unix
# compiler tarball, or the SDK .zip that carries bin/c+.exe on Windows.
# Presence is what CI verifies (both are created by cmake --install from the
# jobs that ran a build and smoke test), so a failed job has nothing here.
target_built() {
  has_asset "cplus-${TAG}-$1.tar.gz" || has_asset "cplus-${TAG}-$1.zip"
}

# Every target also ships the SDK .zip; on Windows it is the compiler archive
# as well, on Unix it is the same installed tree in zip form.
sdk_archived() {
  has_asset "cplus-${TAG}-$1.zip"
}

missing_targets=""
built_targets=""
for target in $EXPECTED_TARGETS; do
  if target_built "$target"; then
    built_targets="$built_targets $target"
  else
    missing_targets="$missing_targets $target"
  fi
done

# --- core gate -------------------------------------------------------------
# The core set is the platform set every release must contain: the two Linux
# compiler tarballs plus at least one Debian and one Arch package.  macOS is
# explicitly not core: its runners are the ones that broke, and shipping
# without macOS is an honest partial release while shipping without Linux is
# not a release at all.
core_missing=""
target_built linux-x86_64 || core_missing="$core_missing linux-x86_64-tarball"
target_built linux-arm64 || core_missing="$core_missing linux-arm64-tarball"
has_suffix '\.deb' || core_missing="$core_missing debian-package"
has_suffix '\.pkg\.tar\.zst' || core_missing="$core_missing arch-package"

# --- notes -----------------------------------------------------------------
{
  printf '## Compiler artifacts in this release\n\n'
  printf '| Target | Compiler binary | SDK archive (.zip) |\n| --- | --- | --- |\n'
  for target in $EXPECTED_TARGETS; do
    if target_built "$target"; then
      compiler=included
    else
      compiler='**not published**'
    fi
    if sdk_archived "$target"; then
      sdk=included
    else
      sdk='**missing**'
    fi
    printf '| `%s` | %s | %s |\n' "$target" "$compiler" "$sdk"
  done
  printf '\n'

  if [ -n "$missing_targets" ]; then
    printf '### Targets missing from this release\n\n'
    printf 'These targets are in the release matrix and did not produce an artifact.\n'
    printf 'Nothing is fabricated for them: no binary, no placeholder, no recycled build.\n\n'
    for target in $missing_targets; do
      printf -- '- `%s`: the build job concluded `%s`; no artifact was downloaded.\n' \
        "$target" "$(status_for "$target")"
    done
    printf '\n'
  fi

  printf '### Assets\n\n'
  printf '| Asset | Bytes | SHA-256 |\n| --- | --- | --- |\n'
  # shellcheck disable=SC2086
  for f in $asset_list; do
    name=$(basename "$f")
    size=$(wc -c <"$f" | tr -d ' ')
    sum=$(shasum -a 256 "$f" 2>/dev/null | cut -d' ' -f1 || sha256sum "$f" | cut -d' ' -f1)
    printf '| `%s` | %s | `%s` |\n' "$name" "$size" "$sum"
  done
  printf '\n'

  if [ -n "${SOURCE_DATE_EPOCH:-}" ]; then
    printf 'Archives were written with `SOURCE_DATE_EPOCH=%s`.\n\n' "$SOURCE_DATE_EPOCH"
  fi
} >"${NOTES:-/dev/stdout}"

if [ -n "$NOTES" ]; then
  cat "$NOTES"
fi

if [ -n "${ASSET_LIST_OUT:-}" ]; then
  # shellcheck disable=SC2086  # deliberate word splitting of the file list
  printf '%s\n' $asset_list >"$ASSET_LIST_OUT"
fi

if [ -n "$core_missing" ]; then
  printf 'release_gate: REFUSING to publish, core package(s) missing:%s\n' "$core_missing" >&2
  exit 3
fi

printf 'release_gate: publishable; built targets:%s; missing targets:%s\n' \
  "${built_targets:- none}" "${missing_targets:- none}"
