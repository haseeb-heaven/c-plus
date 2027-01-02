#!/usr/bin/env bash
#
# Rebuild website/playground/cplus-wasm/cplus-runtime.wasmobj from the current
# runtime/cplus_runtime.c and refresh build-manifest.json.
#
#   ./website/playground/cplus-wasm/rebuild-runtime-wasmobj.sh
#
# cplus-runtime.wasmobj is a pinned wasm32-wasi object: build.sh cannot
# regenerate it with Emscripten, but it must be rebuilt whenever the runtime
# sources change or the playground runs a stale liveness guard.  The compile
# mirrors the flags the object ships with:
#
#   clang --target=wasm32-wasi --sysroot=<sysroot.tar> -I runtime/include \
#         -mllvm -wasm-enable-sjlj -O2 -c runtime/cplus_runtime.c
#
# The current source digest is passed in as CPLUS_RUNTIME_BUILD_ID, so the
# compiled object carries it and `build-manifest.mjs check` can verify the
# object on disk matches the runtime source in the tree.  CPLUS_WASM_CLANG
# overrides the clang lookup; the sysroot is extracted fresh from the pinned
# sysroot.tar next to this script.
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo="$(cd "$here/../../.." && pwd)"

clang="${CPLUS_WASM_CLANG:-}"
if [[ -n "$clang" ]]; then
  command -v "$clang" >/dev/null 2>&1 || { echo "CPLUS_WASM_CLANG='$clang' is not executable" >&2; exit 1; }
else
  for candidate in /opt/homebrew/opt/llvm/bin/clang clang; do
    if command -v "$candidate" >/dev/null 2>&1; then
      clang="$candidate"
      break
    fi
  done
fi
[[ -n "$clang" ]] || { echo "clang not found on PATH (set CPLUS_WASM_CLANG)" >&2; exit 1; }

sysroot_dir="$(mktemp -d "${TMPDIR:-/tmp}/cplus-wasm-sysroot.XXXXXX")"
trap 'rm -rf "$sysroot_dir"' EXIT
tar -xf "$here/sysroot.tar" -C "$sysroot_dir"

digest="$(node "$here/bundle-manifest.mjs" digest cplus-runtime.wasmobj)"

# Run from the repository root so the compilation directory recorded in the
# object is the relative source path, matching the committed object.
cd "$repo"
"$clang" \
  --target=wasm32-wasi \
  -Wno-deprecated \
  --sysroot="$sysroot_dir" \
  -resource-dir="$sysroot_dir/lib/clang/20" \
  -I runtime/include \
  -mllvm -wasm-enable-sjlj \
  -O2 \
  -DCPLUS_RUNTIME_BUILD_ID="\"$digest\"" \
  -c runtime/cplus_runtime.c \
  -o "$here/cplus-runtime.wasmobj"

node "$here/bundle-manifest.mjs" write
echo "==> rebuilt cplus-runtime.wasmobj (source digest $digest)"
