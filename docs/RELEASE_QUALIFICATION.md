# Release qualification

What must be true before a C+ alpha tag is published, in the order that makes
a failure cheap to find. Follow it top to bottom; each step names the command
it expects and says what a pass looks like.

This page describes the release path as it exists at `develop`. It is not a
promise about hardware that has not been run: see
[REPRODUCIBLE_BUILDS.md](REPRODUCIBLE_BUILDS.md) for what a build does and
does not reproduce.

## 1. What a release may claim

Every published target carries one of three statuses, and only the first is a
claim that a compiler runs:

| Status | Meaning | Published as |
| --- | --- | --- |
| **VERIFIED** | built on the target, its test suite ran there | compiler tarball (+ packages) |
| **COMPILE-ONLY, NOT TESTED** | the target can compile the code but no binary is built | nothing; the release notes say why |
| **NOT PUBLISHED** | the matrix lists the target, no artifact was produced | nothing; named in the notes with the job conclusion |

The current matrix (`release.yml`) and what each target claims:

| Target | Runner | Status | Artifact |
| --- | --- | --- | --- |
| `linux-x86_64` | `ubuntu-24.04` | VERIFIED | `tar.gz`, SDK `.zip`, `.deb`, `.pkg.tar.zst` |
| `linux-arm64` | `ubuntu-24.04-arm` | VERIFIED | `tar.gz`, SDK `.zip`, `.deb`, `.pkg.tar.zst` |
| `macos-arm64` | `macos-15` | VERIFIED | `tar.gz`, SDK `.zip` |
| `macos-x86_64` | `macos-15-intel` | VERIFIED | `tar.gz`, SDK `.zip` |
| `windows-x86_64` | `windows-2022` | VERIFIED | SDK `.zip` (compiler + SDK), smoke-tested |
| `windows-arm64` | `windows-11-arm` | VERIFIED | SDK `.zip` (compiler + SDK), smoke-tested |

### What "portable" means per platform

* **macOS tarball**: self-contained for the compiler's own libraries. The
  packaged `bin/c+` links the copies of LLVM, z3 and zstd that ship in `lib/`
  through `@rpath`, and the verification step refuses to write an archive if a
  builder-local path survives. It still needs macOS with a matching SDK and
  the Command Line Tools, because the backend is the system `clang`.
* **Windows SDK `.zip`**: built on `windows-2022` against the official
  `clang+llvm` 20.1.8 x86-64 archive (`LLVMConfig.cmake` + static libraries;
  fetched in 8 MiB ranged chunks and cached with `actions/cache`), and on
  `windows-11-arm` against the runner's preinstalled LLVM 22.1.8. The exported
  LLVM targets name a DIA SDK `diaguids.lib` at the path the archive was built
  with (a different Visual Studio edition/generation than the image); the
  install step provisions that path from the image's DIA SDK for the target
  architecture. The release job installs the SDK prefix, compiles and executes
  a plain-C and a C+ program, then packages `cplus-<tag>-<target>.zip` carrying
  `bin/c+.exe`. A failing smoke step stops the job and no Windows asset is
  attached. The hardened libc and safecrt archives are built by POSIX shell
  scripts and are not shipped in the Windows archive.
* **macOS / Linux tarball smoke**: after packaging, the job extracts the
  published `.tar.gz` and compiles and runs a plain-C and a C+ program with the
  packaged compiler (with `DYLD_*`/`LD_LIBRARY_PATH` cleared) before the
  artifact is uploaded.
* **Linux tarball**: no bundled libraries and no embedded builder paths.
  Measured on the published `v0.3.3-alpha` binary with `llvm-readelf --dynamic`:
  `NEEDED` is `libz.so.1`, `libzstd.so.1`, `libtinfo.so.6`, `libstdc++.so.6`,
  `libm.so.6`, `libgcc_s.so.1`, `libc.so.6`, `ld-linux-x86-64.so.2` — no
  `RPATH`/`RUNPATH`, so the loader resolves them from the system.
  The `.deb` declares `Depends: libc6` and `Recommends: clang`; the other
  shared libraries are not declared, so a minimal container may need them
  installed by hand.

## 2. Gates before the tag

Run in this order. Stop at the first failure.

### 2.1 The commit is on `develop` and CI is green

```sh
gh pr checks <pr>                      # every required job green
gh run list --branch develop --limit 3 # the merge commit's run
```

Required checks, from the workflows on this repository:

| Workflow | Jobs |
| --- | --- |
| `compiler.yml` | `macos-arm64-cplus`, `linux-x86-64-cplus`, `linux-arm64-cplus`, `linux-x86-64-api` |
| `libc-crt.yml` | `linux-crt`, `asan-libc-crt`, `stdlib-deep-family-integration` |
| `libc-portability.yml` | `linux-x86-64`, `macos-arm64`, `windows-compile-only` |
| `website-tests.yml` | `test` |

`windows-compile-only` is explicitly a compile-only job; a failure there is
not a release blocker but must be quoted in the release notes.

### 2.2 The suites pass locally on the release commit

```sh
cmake --build build --target c+ --parallel 1        # under nice on a shared machine
CPLUS_BIN="$PWD/build/c+" sh tests/run_tests.sh
CPLUS_BIN="$PWD/build/c+" sh tests/core/run.sh
CPLUS_BIN="$PWD/build/c+" sh tests/cli/diagnostics_json_test.sh
CPLUS_BIN="$PWD/build/c+" bash tests/compiler/abi_gate/run.sh
sh tests/crt/unit/run_unit_tests.sh
sh tests/libc/run_libc_tests.sh
```

Baseline for `develop` at `b673ae26`: `tests/run_tests.sh` reports
**300 passed / 0 failed**. A different count is a finding to explain, not a
number to update here.

### 2.3 The version is one version everywhere

```sh
./build/c+ --version                     # -> "C+ <version>"
sed -n 's/^ *VERSION \([0-9][0-9.]*\).*/\1/p' CMakeLists.txt | head -1
git log --oneline -1
grep -m1 '^## v' CHANGELOG.md
```

The tag, `CMakeLists.txt`, `compiler/LangFeatures.h` (`kLanguageVersion`) and
the top `CHANGELOG.md` heading must name the same version. `c+ --version`
disagreeing with the download link is what `website/tests/playground.test.mjs`
now fails on.

### 2.4 The macOS tarball is relocatable

```sh
cmake --install build --prefix stage
cp build/libc/libcplus_hardened.a build/safe/libcplus_safecrt.a stage/lib/
sh packaging/package-macos.sh stage dist macos-arm64 v<version>-alpha
```

A pass is all four lines below:

```
verify: no builder-local dependency remains; every @rpath entry ships in lib/
verify: ad-hoc signatures valid
verify: packaged compiler ran: C+ <version>
package-macos: dist/cplus-v<version>-alpha-macos-arm64.tar.gz (..., N members)
```

The script fails and writes no archive if any of those checks fails. To check
by hand, on a Mac that has never seen the build tree:

```sh
tar -xzf dist/cplus-*-macos-arm64.tar.gz -C /tmp/t && cd /tmp/t
otool -L bin/c+ | grep -c /opt/homebrew     # must print 0
DYLD_FALLBACK_LIBRARY_PATH= ./bin/c+ --version
printf '#include <stdio.h>\nint main(){printf("ok\\n");return 0;}\n' > h.cp
DYLD_FALLBACK_LIBRARY_PATH= ./bin/c+ h.cp -o h && ./h   # prints ok
```

### 2.5 The publish gate accepts the set and writes honest notes

```sh
sh scripts/release_gate.sh <assets-dir> v<version>-alpha notes.md
echo $?                                     # 0 = publishable, 3 = core missing
```

A pass prints `release_gate: publishable; built targets: ...; missing targets:
...`, and `notes.md` contains the target table, a `Targets missing from this
release` section naming each absent target with its job conclusion, and the
asset table with sizes and SHA-256 sums. Exit status 3 means a core package is
missing and the release must not be created.

### 2.6 Tag and publish

```sh
git tag -a v<version>-alpha -m "C+ v<version>-alpha" <merge-commit>
git push origin v<version>-alpha
```

The tag push runs `release.yml`. To practice the whole path without creating
anything, dispatch it as a dry run instead:

```sh
gh workflow run release.yml --ref develop -f tag=v<version>-alpha -f dry_run=true
```

The dry run builds every target, runs the gate, prints the notes it would
publish and creates no release. Use it after changing anything in
`.github/workflows/release*`, `packaging/`, or `scripts/release_*`.

## 3. Post-release verification

```sh
gh release view v<version>-alpha
gh release download v<version>-alpha --pattern '*.tar.gz' -D /tmp/rel
```

For each downloaded tarball: the size and SHA-256 match the release notes
table, `tar -tzf` contains `./bin/c+` and `./TOOLCHAIN.txt`, and on a machine
you can run it on, `bin/c+ --version` prints the tag's version.

## 4. When a release is wrong

* **An asset is missing or broken**: fix the cause, then re-dispatch
  `release-assets.yml -f tag=v<version>-alpha` to build and `--clobber` the
  affected assets. Do not delete the tag.
* **The notes are wrong**: `gh release edit v<version>-alpha --notes-file ...`.
* **A security or ABI problem is found afterwards**: publish a new tag with a
  higher version. Existing alpha tags are not re-pointed; `git push
  --force` on a release tag is never part of this process.

## 5. Known limitations to carry into every release

These are true today and belong in the release notes until they stop being
true:

* Windows targets are built and smoke-tested by the release workflows and are
  published only from a green job; `v0.3.3-alpha` shipped before that pipeline
  existed and carries no Windows asset.
* The published `c+` is a `Debug` build (no `CMAKE_BUILD_TYPE` is set by the
  release workflows).
* Builds are not bit-for-bit reproducible; see
  [REPRODUCIBLE_BUILDS.md](REPRODUCIBLE_BUILDS.md).
* The macOS jobs use the Homebrew LLVM that ships on the runner image
  (`llvm@22` on `macos-15-intel`, `llvm@18` on `macos-15`): Homebrew has no
  `llvm` bottle for `macos-15-intel`, so installing it builds from source.
  GitHub-hosted macOS runners also occasionally cancel a job before any step
  runs; re-running the failed job recovers it, and a target whose job produced
  no artifact is named in the notes instead of blocking the release.
* The Windows x86-64 job downloads the 939 MB `clang+llvm` 20.1.8 archive on a
  cold `actions/cache`, in 8 MiB ranged chunks on eight parallel connections.
* On Windows the driver's implicit UBSan default is disabled because the
  official LLVM Windows packages ship no linkable UBSan runtime; an explicit
  `--sanitize=` still runs the capability probe.
* The `.deb` does not declare every shared library the driver loads.
