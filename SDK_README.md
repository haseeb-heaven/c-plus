# C+ Compiler & SDK

This package ships the standalone **C+** compiler (`bin/c+`), runtime archive (`lib/libcplus_runtime.a`), strict libc contract table (`share/cplus/libc_contracts.json`), hardened C archives (`lib/libcplus_hardened.a`, `lib/libcplus_safecrt.a`), and the complete C+ SDK header/library sources.

## Optional vs. Required Standard Libraries

- **Original C standard libraries work unmodified.**
  You do **not** need to adopt any C+ stdlib header to compile C code with `c+`. Standard headers (`<stdio.h>`, `<stdlib.h>`, `<string.h>`, `<stdint.h>`, `<pthread.h>`, etc.) work out of the box, and the **C ABI (`sizeof`, `alignof`, calling conventions, structs, unions, raw `T*` pointers) is strictly preserved**.
- **Modern C+ stdlibs (`stdlib/`) are 100% optional.**
  Include them only when you want C++-style heap-free containers, Goose-style datastacks/arenas/pools, or checked `_s` Safe-C helpers:

  1. **Zero-Heap C++-Style CTL (`stdlib/cplus_stl/`, `stdlib/stl/`, `third_party/ctl/`)**
     Use familiar C++ syntax (`std::vector<int>`, `std::map<K, V>`, `std::set<T>`, `std::unordered_map<K, V>`, `std::deque<T>`, `std::list<T>`, `std::forward_list<T>`, `std::priority_queue<T>`, `std::stack<T>`, `std::queue<T>`, `std::string`, `std::span<T>`) backed by deterministic Goose-style `datastack` / `arena` / `pool` policies with no dynamic heap allocation. C++ source syntax is supported without requiring C++ ABI compatibility.
  2. **Goose-Style No-Heap Memory (`stdlib/datastack.hp`, `stdlib/arena.hp`, `stdlib/mempool.hp`, `stdlib/no_heap.hp`)**
     Deterministic bump-pointer DataStacks, arenas, and fixed memory pools with RAII `drop()` cleanup.
  3. **Safe-C `_s` Extensions (`stdlib/safe/`, `include/cplus_*.h`)**
     C-style checked allocator and bounds-checked helpers (`malloc_s`, `calloc_s`, `realloc_s`, `free_s`, `free_checked_s`, `free_checked_generation_s`, `memcpy_s`, `strcpy_s`, etc.) preserving normal C signatures and layouts.
     **No manual linking is required.** Include a `stdlib/safe/...` header and `c+` links `libcplus_safecrt.a` and `libcplus_hardened.a` for you.

## Layout

```text
bin/c+                        C+ compiler driver & static safety analyser
lib/libcplus_runtime.a        C+ runtime support archive
lib/libcplus_hardened.a       Hardened libc wrappers archive (optional)
lib/libcplus_safecrt.a        Safe-C _s extensions archive (optional)
include/cplus/cplus.h         Core C+ runtime header (cplus_new, CPLUS_NULLABLE, etc.)
include/cplus_*.h             Installed C+ hardened/compat headers
stdlib/                       Optional C+ SDK headers (.hp / .h)
third_party/ctl/              Vendored C Template Library headers used by CTL templates
share/cplus/libc_contracts.json  Verified libc safety contracts
lib/pkgconfig/cplus.pc        pkg-config metadata (headers, runtime archive, driver path)
lib/cmake/cplus/              CMake package metadata (find_package(cplus CONFIG))
```

An external project consumes this tree without hardcoding paths:
`pkg-config --cflags --libs cplus` for a plain C build, or
`find_package(cplus CONFIG)` plus `cplus_add_executable()` for CMake. See
[docs/INTEGRATING.md](docs/INTEGRATING.md) and the
[CMake consumer example](examples/integration/cmake-consumer).

## Quick Verification

```sh
# 1. Pure C with standard C stdlib (unchanged C ABI)
./bin/c+ build --strict hello.c -o hello && ./hello

# 2. Optional Safe-C (_s) checked allocation
#    Just include the SafeLibs header. The driver resolves and links
#    libcplus_safecrt.a + libcplus_hardened.a automatically; no -L/-l needed.
./bin/c+ build --strict safe_alloc_demo.c -o safe_alloc_demo

# 3. Optional zero-heap C++-style CTL container
./bin/c+ build ctl_demo.cp -o ctl_demo && ./ctl_demo
```

Because `bin/c+` automatically resolves sibling `include/`, `stdlib/`, `third_party/ctl/`, `lib/libcplus_runtime.a`, and `share/cplus/libc_contracts.json` relative to the executable, you can compile programs in any directory without extra `-I` flags for the C+ SDK. In the `.deb` and Arch packages the SDK data trees live under `share/cplus/` (`/usr/share/cplus/stdlib`, `/usr/share/cplus/third_party`); the driver resolves that layout too, and `cplus_stdlibdir` reports it.

## Print and scan spelling

`print(...)` leaves the cursor on the current line; `println(...)` ends the
line. A bare `println()` with no values emits one empty line. Both are variadic
type-dispatched helpers from `cplus/cplus.h` (not `<stdio.h>`), and both accept
any mix of integers, floats, `char`, `_Bool` and C strings:

```c
#include "cplus/cplus.h"

int main(void) {
    int n = 7;
    println("n", n);          /* n 7\n            */
    print("cursor", 1);       /* cursor 1         */
    print(" on one line");    /*  on one line     */
    println();                /* ends the line    */
    return 0;
}
```

`_Bool` renders as `true`/`false`. `scan(...)` dispatches the same way and
refuses an over-long input token instead of truncating it silently.

## Distribution packages

Each release tag publishes, per verified target:

| Artifact | Format | Installs to |
| --- | --- | --- |
| `cplus-<tag>-<target>.tar.gz` | tarball of the installed tree | extract anywhere; add `bin/` to `PATH` |
| `cplus-<tag>-<target>.zip` | SDK archive for every target (`bin/c+` on Linux/macOS, `bin/c+.exe` on Windows) | extract; `PLATFORM_STATUS.txt` states whether a compiler binary is present |
| `cplus_<version>_<arch>.deb` | Debian | `/usr/bin`, `/usr/include`, `/usr/lib`, `/usr/share/cplus` |
| `cplus-<version>_alpha-<arch>.pkg.tar.zst` | Arch Linux (+ `PKGBUILD`) | same layout, package root is `/` |

The SDK `.zip` is the same installed tree (`bin/`, `include/`, `lib/`,
`share/cplus/`, plus the optional `stdlib/` and `third_party/ctl/` data trees
and `SDK_README.md`) in one archive for every verified target; on Windows it
is also the compiler archive.

The packaging scripts live in `packaging/` and are reproducible from an
installed stage: `sh packaging/package-debian.sh stage out <arch>`,
`sh packaging/package-arch.sh stage out <arch>`,
`sh packaging/package-windows.sh stage out <target> <release-tag>`. A target
whose compiler binary CI did not build ships SDK sources only, and the archive
contains `PLATFORM_STATUS.txt` saying exactly which case applies — no binary is
fabricated.

