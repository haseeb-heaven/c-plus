# Reproducible builds

This page records, per release target, exactly which toolchain produced the
binaries, how to rebuild a release yourself, and — measured rather than
assumed — how close two builds of the same commit are to each other.

Nothing here is a guarantee. Every number below came from a command on one
machine (macOS arm64, Homebrew LLVM 23.1.8) and says so.

## 1. What every artifact records

Each release artifact contains `TOOLCHAIN.txt` at its root, written by
[scripts/release_toolchain.sh](../scripts/release_toolchain.sh) on the runner
that built it. The same record is downloaded with the artifacts and listed in
the release notes.

```
$ CPLUS_CXX=clang++ CPLUS_BUILD_TYPE=Debug CPLUS_SOURCE_COMMIT=$(git rev-parse --short HEAD) \
    sh scripts/release_toolchain.sh
host: Darwin arm64
host_uname: 27.2.0
os_version: 27.2.1
macos_sdk: 27.3
linker: @(#)PROGRAM:ld PROJECT:ld-27200
build_compiler: clang++
build_compiler_version: Homebrew clang version 23.1.8
cmake: cmake version 4.5.1
ninja: 1.13.2
builder: unknown
llvm_config: /opt/homebrew/opt/llvm/bin/llvm-config
llvm_version: 23.1.8
llvm_host_target: arm64-apple-darwin27.2.0
build_type: Debug
source_commit: c48dfdfe
brew_llvm: llvm 23.1.8
brew_z3: z3 5.5.0
brew_zstd: zstd 1.6.0
```

Fields that could not be read print `unknown` instead of disappearing, so the
record never looks more complete than it is.

Two facts this record exposes that earlier release notes did not:

* **The release build type is `Debug`.** `CMakeLists.txt` defaults
  `CMAKE_BUILD_TYPE` to `Debug` when the caller sets nothing, and neither
  release workflow sets it. The shipped `c+` is therefore an unoptimised
  build with debug info.
* **On Linux the backend is the distribution clang.** The `.deb` only
  `Recommends: clang`; the driver looks for `CPLUS_CLANG` or `clang` on
  `PATH`.

## 2. Rebuilding a release locally

```sh
PREFIX="$(brew --prefix llvm)"                       # macOS
cmake -S . -B build -G Ninja \
  -DLLVM_DIR="$PREFIX/lib/cmake/llvm" -DClang_DIR="$PREFIX/lib/cmake/clang"
cmake --build build --target c+ cplus_runtime --parallel
CPLUS_CLANG=clang sh tests/libc/build_libc.sh
CPLUS_CLANG=clang sh scripts/build_safecrt.sh
cmake --install build --prefix stage
cp build/libc/libcplus_hardened.a build/safe/libcplus_safecrt.a stage/lib/
sh packaging/package-macos.sh stage dist macos-arm64 "v$(sed -n 's/^ *VERSION \([0-9][0-9.]*\).*/\1/p' CMakeLists.txt | head -1)-alpha"
```

The workflow steps that do this are the only release path; there is no local
script that produces different bytes.

## 3. What is bit-reproducible today (measured)

Two independent builds of commit `9fee628e`, from two source exports at
different paths (`/tmp/rep1`, `/tmp/rep2`), same toolchain, `--parallel 1`:

| Property | Result |
| --- | --- |
| `bin/c+` size | identical: 91,366,160 bytes both |
| `bin/c+` SHA-256 | **different** |
| differing bytes | 565 of 91,366,160 (0.0006 %) |
| differing bytes inside `__TEXT,__text` | **0** |
| differing bytes in `__TEXT,__cstring` | 4 (the four embedded build paths) |
| `<LC_UUID>` | **different** (linker-assigned, random per link) |
| bytes inside `LC_CODE_SIGNATURE` | 512 (the signature covers the image hash) |
| tarballs | different (they contain the differing binary) |

So: **the generated code is identical; the image is not.** The differences are
the Mach-O UUID, the absolute build path baked into four strings, and the code
signature that hashes both.

The same stage tree packaged twice with the same `SOURCE_DATE_EPOCH` is
byte-identical, because the archive step is deterministic (sorted member list,
uid/gid 0, all mtimes pinned to `SOURCE_DATE_EPOCH`, `gzip -n`). Archive
determinism is a property of the packaging step only; it cannot make two
different binaries identical.

### Why the paths and the UUID differ, precisely

* `CMakeLists.txt` passes `CPLUS_SOURCE_DIR`, `CPLUS_INCLUDE_DIR`,
  `CPLUS_RUNTIME_LIB` and `CPLUS_CONTRACT_PATH` as compile definitions, so the
  build directory is a string inside the binary. `strings build/c+ | grep
  '/tmp/rep1'` returns four hits (source root, `build/libcplus_runtime.a`,
  `compiler/Analysis/libc_contracts.json`, `compiler/Driver/Driver.cpp` from
  `__FILE__`).
* `ld` assigns a fresh `LC_UUID` on every link.
* The ad-hoc signature is computed over the finished image, so any difference
  propagates into it.

## 4. What is *not* claimed

* **No bit-for-bit reproducible release.** Two builds of one commit do not
  produce the same SHA-256, so a checksum identifies an artifact, not a build
  recipe.
* **No reproducibility across toolchains.** Only the versions in
  `TOOLCHAIN.txt` are known to produce the numbers above; a different LLVM
  may generate different code, and nothing here measures that.
* **No cross-machine comparison.** Both builds ran on one machine, at two
  paths. A second machine would add OS and SDK differences that are not
  measured here.
* **No Linux archive determinism measurement.** The Linux tarball uses the
  same flags (`--sort=name --mtime=@$SOURCE_DATE_EPOCH --owner=0 --group=0
  --numeric-owner`, `gzip -n`) but was not compared byte-for-byte in this
  pass.

## 5. If you need closer reproducibility

Not attempted, and therefore not claimed to work: `-ffile-prefix-map` for the
absolute paths, `-Wl,-no_uuid` for the Mach-O UUID, and installing into a
fixed path inside the build. Each is a build-configuration change with its own
risk (and `-no_uuid` support varies by linker), so it belongs in a change that
measures the result, not in this page.
