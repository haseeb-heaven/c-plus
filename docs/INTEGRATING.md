# Using C+ from another project

How to take a C+ release, put it on a machine, and build a C+ program that lives
in a separate project — with CMake, or with a plain C build driven by
`pkg-config`. Every command below was executed on macOS arm64 with
`CPLUS_PREFIX=/tmp/cplus-sdk` against the released tarball and a
`cmake --install` tree; the quoted output is what those commands printed.

## 1. Install

Pick one of the three layouts. They ship the same tree.

**Release tarball** — extract anywhere, no root needed:

```sh
export CPLUS_PREFIX=$HOME/cplus-sdk
mkdir -p "$CPLUS_PREFIX"
tar -xzf cplus-v0.3.3-alpha-macos-arm64.tar.gz -C "$CPLUS_PREFIX"
"$CPLUS_PREFIX/bin/c+" --version
```

```text
C+ 0.3.3-alpha
Language: C+ (C with memory safety, deterministic RAII, lightweight classes)
Backend: host Clang/LLVM
```

**Machine-readable version.** Tooling should not scrape that prose:

```sh
"$CPLUS_PREFIX/bin/c+" --version --format=json
```

It prints one JSON object on stdout (exit `0`, nothing on stderr):

```json
{"schema":"cplus.version/1","compiler_version":"0.3.3-alpha","language_version":"0.3.3-alpha","target_triple":"arm64-apple-darwin24.6.0","git_sha":"abc1234def56","build_id":"0.3.3+abc1234def56"}
```

Fields of schema `cplus.version/1`:

| Field | Type | Meaning |
| --- | --- | --- |
| `schema` | string | Always `cplus.version/1` |
| `compiler_version` | string | Compiler release version (the version on the first line of `c+ --version`) |
| `language_version` | string | C+ language version this compiler implements |
| `target_triple` | string | Host target triple the compiler was built for |
| `git_sha` | string or `null` | Build commit, or `null` when the build did not record one |
| `build_id` | string or `null` | Opaque build identifier, or `null` when the build did not record one |

`--format json` (separate argument) and `--json` are accepted as equivalents.
An unknown format exits `1`. The default `c+ --version` output is unchanged.

**Debian / Arch** — installs the same tree under `/usr` (`/usr/bin/c+`,
`/usr/include`, `/usr/lib`, `/usr/lib/pkgconfig`, `/usr/lib/cmake/cplus`,
`/usr/share/cplus`). Use the distribution's own installer for that artifact; the
payload layout is verified with `ar p <deb> data.tar.gz | tar -tz`.

**From source** — an install prefix you control:

```sh
cmake -S . -B build -G Ninja
cmake --build build --target c+ --parallel 2
cmake --install build --prefix "$CPLUS_PREFIX"
```

The driver resolves `include/`, `stdlib/`, `third_party/` and `lib/` relative to
its own `bin/c+`, so the extracted tree can be moved or copied and keeps
working, and no `-I`/`-L` flags are needed when you invoke `c+` itself. It finds
the SDK data trees both at the prefix root (`stdlib/`, as in the release
tarball) and under `share/cplus/` (as installed by the `.deb` and Arch
packages).

## 2. What the install ships for integrators

| Path | Purpose |
| --- | --- |
| `bin/c+` | gcc-style compiler driver (`c+ file.cp -o app`, `c+ -c`, `c+ -fsyntax-only`) |
| `lib/libcplus_runtime.a` | C+ runtime archive |
| `include/cplus/cplus.h` | core C+ header (`cplus_new`, `managed`, `println`, ...) |
| `lib/pkgconfig/cplus.pc` | pkg-config metadata |
| `lib/cmake/cplus/cplus-config.cmake` | CMake package metadata |
| `stdlib/`, `third_party/ctl/` | optional C+ stdlib sources, resolved by the driver (under `share/cplus/` in Linux packages) |

Both metadata files derive their paths from their own location, so they are
correct for a tarball extracted at any prefix and for a package that installs
under `/usr`:

```sh
export PKG_CONFIG_PATH="$CPLUS_PREFIX/lib/pkgconfig"
pkg-config --modversion cplus        # 0.3.3
pkg-config --cflags cplus            # -I.../lib/pkgconfig/../../include
pkg-config --libs cplus              # -L.../lib/pkgconfig/../../lib -lcplus_runtime
pkg-config --variable=cplus_driver cplus
```

`Version:` is the numeric SDK version from `CMakeLists.txt` (`0.3.3`); the
release channel suffix on the tag (`v0.3.3-alpha`) is not part of it, the same
way the `.deb` keeps `-alpha` in its revision field. Version checks therefore
work by major/minor:

```sh
pkg-config --exists 'cplus >= 0.3' && echo "0.3 or newer"
```

## 3. Build a C+ program from CMake

`find_package(cplus CONFIG)` gives you the driver (`CPLUS_DRIVER`), the header
directory (`CPLUS_INCLUDE_DIR`), the runtime archive as the imported target
`cplus::runtime`, and `cplus_add_executable()` to compile a C+ source through
the driver. A complete consumer is
[`examples/integration/cmake-consumer/`](../examples/integration/cmake-consumer).

From that directory:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="$CPLUS_PREFIX"
cmake --build build
./build/bin/hello
```

```text
-- C+ 0.3.3 driver: /tmp/cplus-sdk/bin/c+
[100%] c+ hello
[100%] Built target hello
Point: sizeof=8 (3, 4)
hello cmake
box=42
bye cmake
```

`-DCPLUS_ROOT="$CPLUS_PREFIX"` is an equivalent shortcut for
`CMAKE_PREFIX_PATH`. Extra driver flags go through `CPLUS_BUILD_FLAGS`, for
example `-DCPLUS_BUILD_FLAGS=--strict`. A failing C+ program fails the CMake
build with the driver's diagnostic and a non-zero exit (`cmake --build`
returned 2 for a deliberately undefined identifier).

If your project already invokes a C compiler itself and only wants the runtime,
link the imported target instead of using the helper:

```cmake
find_package(cplus CONFIG REQUIRED)
target_link_libraries(myapp PRIVATE cplus::runtime)
```

## 4. Build with `pkg-config` instead

This path keeps your existing compiler and build system; `pkg-config` supplies
the C+ include and library flags:

```sh
export PKG_CONFIG_PATH="$CPLUS_PREFIX/lib/pkgconfig"
eval cc $(pkg-config --cflags cplus) prog.c $(pkg-config --libs cplus) -o prog
```

The program compiled this way is ordinary C calling into the C+ runtime:

```c
#include "cplus/cplus.h"

int main(void) {
    void *p = cplus_alloc(sizeof(int));
    if (!p) return 1;
    cplus_release(p);
    return 0;
}
```

`--cflags` escapes spaces in the install prefix, so `eval` (as above) or a
Makefile, which expands the flags through the shell, is required; a prefix
containing spaces splits otherwise.

## 5. Checking without building

`c+ -fsyntax-only` parses and analyses without producing a binary, which is what a
pre-commit or CI gate wants:

```sh
"$CPLUS_PREFIX/bin/c+" -fsyntax-only src/hello.cp   # check: src/hello.cp ok   (exit 0)
"$CPLUS_PREFIX/bin/c+" -fsyntax-only bad.cp         # diagnostic                (exit 1)
```

## Known gaps

Observed on this machine; the package metadata does not fix them:

- **A raw `cmake --install` tree on macOS is not self-contained.** The installed
  `bin/c+` links `libLLVM`, `libz3` and `libzstd` at absolute Homebrew paths
  (`otool -L`). The packaged release tarball and SDK `.zip` do not: they bundle
  those dylibs in `lib/` as `@rpath` images (see `share/licenses/`). To produce
  the relocatable tree from a local build, run `packaging/package-macos.sh`; a
  check (`tests/packaging/check_macos_sdk.sh`) fails any tree that still
  references a builder-local path.
- **The published `v0.3.3-alpha` artifacts predate this metadata.** `cplus.pc`
  and the CMake package files are produced by the install rules, so they are in
  a from-source install and will be in the next packaged release.
- **The machine-readable version output reports only what the build embedded.**
  `c+ --version --format=json` returns `null` for `git_sha` and `build_id` when
  the build was not configured from a git checkout.
