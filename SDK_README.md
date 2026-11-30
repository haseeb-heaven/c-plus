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
```

## Quick Verification

```sh
# 1. Pure C with standard C stdlib (unchanged C ABI)
./bin/c+ build --strict hello.c -o hello && ./hello

# 2. Optional Safe-C (_s) checked allocation
./bin/c+ build --strict safe_alloc_demo.c -L./lib -lcplus_safecrt -lcplus_hardened -o safe_alloc_demo

# 3. Optional zero-heap C++-style CTL container
./bin/c+ build ctl_demo.cp -o ctl_demo && ./ctl_demo
```

Because `bin/c+` automatically resolves sibling `include/`, `stdlib/`, `third_party/ctl/`, `lib/libcplus_runtime.a`, and `share/cplus/libc_contracts.json` relative to the executable, you can compile programs in any directory without extra `-I` flags for the C+ SDK.
