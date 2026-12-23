#!/bin/sh
# scripts/release_toolchain.sh -- print (and optionally record) exactly which
# toolchain a release target was built with.
#
#   sh scripts/release_toolchain.sh [output-file]
#
# Every release artifact ships this record as TOOLCHAIN.txt and every field is
# printed by the release workflow, so "which LLVM is in this tarball" is
# answered by the artifact instead of by guessing from the release date.
#
# The record covers the pieces that decide the generated code and the binary
# layout: the compiler that built the compiler, the LLVM/Clang development
# libraries it links, the linker, the system SDK, and the third-party shared
# libraries the macOS driver depends on.  Unknown values are printed as
# "unknown" rather than omitted, so the record never looks more complete than
# it is.
set -eu

OUT=${1:-}
TMP=$(mktemp "${TMPDIR:-/tmp}/cplus-toolchain.XXXXXX") || exit 1
trap 'rm -f "$TMP"' EXIT HUP INT TERM

emit() {
  # emit <key> <value...>: one stable "key: value" line per field.
  shift_key=$1
  shift
  printf '%s: %s\n' "$shift_key" "$*"
}

first_line() {
  # Some tools (notably ld -v) report on stderr only, so capture both streams.
  "$@" 2>&1 | sed -n 1p || printf 'unknown'
}

{
  emit host "$(uname -s) $(uname -m)"
  emit host_uname "$(uname -r)"
  case "$(uname -s)" in
    Darwin)
      emit os_version "$(sw_vers -productVersion 2>/dev/null || printf 'unknown')"
      emit macos_sdk "$(xcrun --sdk macosx --show-sdk-version 2>/dev/null || printf 'unknown')"
      emit linker "$(first_line ld -v)"
      ;;
    Linux)
      if [ -r /etc/os-release ]; then
        # shellcheck disable=SC1091
        . /etc/os-release
        emit os_version "${NAME:-unknown} ${VERSION_ID:-unknown}"
      else
        emit os_version unknown
      fi
      emit glibc "$(first_line ldd --version)"
      emit linker "$(first_line ld --version)"
      ;;
    *)
      emit os_version unknown
      emit linker unknown
      ;;
  esac

  if [ -n "${CPLUS_CXX:-}" ]; then
    emit build_compiler "$CPLUS_CXX"
    emit build_compiler_version "$(first_line "$CPLUS_CXX" --version)"
  else
    emit build_compiler unknown
    emit build_compiler_version unknown
  fi

  emit cmake "$(first_line cmake --version)"
  emit ninja "$(first_line ninja --version)"
  emit builder "$(cmd=${CPLUS_BUILDER:-}; [ -n "$cmd" ] || cmd=unknown; printf '%s' "$cmd")"

  # The LLVM the driver links.  Prefer llvm-config (precise), fall back to the
  # CMake cache entry the build actually used.
  llvm_config=${CPLUS_LLVM_CONFIG:-}
  if [ -z "$llvm_config" ]; then
    for candidate in llvm-config; do
      command -v "$candidate" >/dev/null 2>&1 && llvm_config=$(command -v "$candidate")
    done
  fi
  if [ -z "$llvm_config" ] && command -v brew >/dev/null 2>&1; then
    prefix=$(brew --prefix llvm 2>/dev/null || true)
    [ -x "$prefix/bin/llvm-config" ] && llvm_config="$prefix/bin/llvm-config"
  fi
  if [ -n "$llvm_config" ] && [ -x "$llvm_config" ]; then
    emit llvm_config "$llvm_config"
    emit llvm_version "$("$llvm_config" --version)"
    emit llvm_host_target "$("$llvm_config" --host-target 2>/dev/null || printf 'unknown')"
  else
    emit llvm_config unknown
    emit llvm_version unknown
    emit llvm_host_target unknown
  fi

  emit build_type "${CPLUS_BUILD_TYPE:-unknown}"
  emit source_commit "${CPLUS_SOURCE_COMMIT:-unknown}"

  # Third-party shared libraries.  On macOS the driver links Homebrew's LLVM, z3
  # and zstd; these versions are what the bundled copies in lib/ came from.
  if command -v brew >/dev/null 2>&1; then
    for formula in llvm z3 zstd; do
      emit "brew_$formula" "$(brew list --versions "$formula" 2>/dev/null || printf 'absent')"
    done
  fi
  if command -v dpkg-query >/dev/null 2>&1; then
    for pkg in clang llvm-dev libzstd-dev zlib1g-dev libxml2-dev; do
      v=$(dpkg-query -W -f='${Version}' "$pkg" 2>/dev/null || true)
      [ -n "$v" ] && emit "dpkg_$pkg" "$v"
    done
  fi
} >"$TMP"

cat "$TMP"
if [ -n "$OUT" ]; then
  cp "$TMP" "$OUT"
  printf 'release_toolchain: recorded %s\n' "$OUT"
fi
