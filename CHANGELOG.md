# Changelog

## v0.3.2-alpha.1

### Class surface, constructors and example fixes
- **Access specifiers**: `public:`, `private:` and `protected:` are accepted in `class` bodies and ignored when lowering (C+ classes remain plain C structs).
- **Out-of-line member definitions**: `ret Class::method(...) { ... }` and `Class::Class(...) { ... }` now lower to the same free functions as inline members.
- **Constructor overloading by arity**: default and parameterized constructors can coexist; `T()` calls the zero-argument constructor, `T(args)` the matching one. `T() = default;` is supported, and `T()` on a class without a constructor is the zero-initialised value.
- **Raylib examples**: fixed stale `../raylib/include/raylib.h` includes so the 2D and 3D demos build against the system/vendored raylib.
- **Bounds instrumentation**: initializer-list subscripts such as `{x, a[i]}` are no longer mistaken for array declarations, and `int ok = p[16]` is no longer treated as declaring `p` with extent 16.
- **Version**: the language/SDK version is now `0.3.2-alpha.1`.

## v1.0.0-alpha.1

### Experimental alpha milestone
This is an experimental compiler/SDK milestone, not a production release and not a complete memory-safety guarantee.

- **Release readiness boundary**: Linux x86-64, Linux arm64, macOS arm64, and macOS x86-64 packaging/compiler CI cover the supported build/runtime claims in `docs/LIMITATIONS.md`; Windows remains compile-only/NOT_TESTED for general runtime use.
- **Safety-mode honesty**: Safe mode is the default with warnings-as-errors by default; `--strict` is the fail-closed mode for unverified operations; `--legacy-c` remains explicitly unsafe compatibility mode.
- **Safety analyzer hardening since 0.3.1-alpha**: checked `_s` allocator lifetime/bounds tracking; global-store lifetime-escape analysis; pointer-arithmetic bounds instrumentation; mutable-alias detection through pointer arguments; recognition of cast-null guards; and stable double-free/UAF behavior across the checked APIs.
- **Portability and integration gates**: libc-CRT integration, ABI preservation, memory-model equivalent coverage, allocator metadata synchronization, ASan/UBSan/TSan targeted checks, and Linux/macOS CI are the release evidence for this alpha. Windows runtime remains unverified.

## v0.3.1-alpha

### STL/CTL Stabilization, Nested Owning Containers & Memory Safety Audit
- **Pool free-list recycling (`#258`)**: Fixed `CPLUS_CTL_LIST_DEFINE` / `mempool` free-list recycling, allocation-failure rollback, and ASan/UBSan validation across every allocator policy.
- **Signed integer hashing & equality (`#259`)**: Accepted signed integer key spellings in `unordered_map` and `unordered_set` lowering.
- **Nested owning STL containers (`#260`)**: Added policy-propagating `_rt_clone_in` / `_rt_clone` helpers in `stdlib/ctl/vector.hp` and deep-clone / deep-release lowering for `vector<string<...>>`, `vector<vector<T, ...>>`, and `map`/`unordered_map<K, vector<V, ...>>` (with `entry_free` callbacks in hashed maps and allocation-failure rollback).
- **Allocator policy propagation (`#261`)**: Propagated container allocator policies consistently across nested CTL instantiations and OOM paths.
- **End-to-end verification & audit**: Verified on `alpha-version` with OpenQodex + `pr-review`, 2-agent major-bug hunt (`ZERO MAJOR BUGS FOUND`), `CPLUS_MEMORY_AUDIT 6/6`, `CPLUS_STL_MATRIX 48/48`, `CPLUS_STL_TEMPLATES 12/12`, `CPLUS_STL_OLDNEW 15/15`, `CPLUS_STL_POLICIES 6/6`, `CPLUS_STL_VIEWS 16/16`, `CPLUS_ADVANCED_ALL 11/11`, `issue252_interop 39/39`, `cp_breaker 24/24`, `APPS 3/3`, `CPLUS_SAMPLES 40/40`, and `ctest cplus_tests`.

## v0.3.0-alpha

### Language, Compiler & Zero-False-Positive Stabilization
- **Multi-pointer typedef declarator fix**: Fixed `isDeclaratorStarRun()` / `isKnownDeclType()` in `compiler/Sema/CPlusRewriter.cpp` so typedef double/multi-pointer declarators (`Entry **buckets = calloc(...)`) and typedef comma-separated arrays are never wrapped in `CPLUS_NONNULL(...)` or false-flagged.
- **Strict zero-false-positive fixes**: Fixed `AstSafetyCheck.cpp` and `NonNullCheck.cpp` for `argv[static N]` extents, system macro spelling (`SIG_IGN`/`SIG_DFL`), 2D array row `memmove` extents, RAII mutex guard factory/drop paths, flow-sensitive field rebinding (`field_rebind_after_free.c`), and `*quit = 0` dereference-assignment false positives.
- **Rewriter & lexer fixes**: Fixed `u8"..."` multi-char literal handling in `CPlusLexer.cpp`, `this->method()` pointer lowering and forward declarations inside `class` emission in `CPlusRewriter.cpp`, and compound-literal comma argument scanning in `declaratorBase()`.
- **Borrow-after-drop enforcement**: Added `owner->explicitlyDropped` check in `RaiiLowering.cpp` so borrows taken after explicit `drop` fail deterministically at compile time.

### Compatibility & Memory Model (7 Pillars)
1. **C source & C ABI preserved**: `--strict` and `--legacy-c` preserve C source semantics and standard C `sizeof`/`alignof`/struct/union/raw `T*` layouts (`tests/abi/run_abi_layouts.sh`: `70/70`; `tests/compiler/abi_gate/run.sh`: `PASS (12 suites)`).
2. **C++ syntax source preserved (C++ ABI unconstrained in modern layer)**: Supports `class`, constructors, `this->`, and C++-syntax CTL containers (`std::vector<T, arena>`, `std::map<K, V, arena>`, `std::set`, `std::string`).
3. **Zero-heap modern CTL / Goose datastacks**: Arena (`stdlib/arena.hp`), thread datastack (`stdlib/datastack.hp`), fixed pool (`stdlib/mempool.hp`), scoped scratch rewind (`stdlib/scoped_mem.hp`), and compile-time heap blocker (`stdlib/no_heap.hp` / `-DCPLUS_NO_HEAP`). Verified by `tests/cplus_stl/run_all.sh` (`214/214`, including `no_heap` `55/55`) and `tests/memory_model/run.sh` (`MEMORY_MODEL_TEST 3 3 0`).
4. **Modern C+ stdlibs are optional**: Standard ISO C headers (`<stdio.h>`, `<stdlib.h>`, etc.) work unmodified; users can opt into checked Safe-C `_s` (`stdlib/safe/` `malloc_s`, `calloc_s`, `realloc_s`, `free_s`, `strcpy_s`, `memcpy_s`, `fopen_s`, ...) or zero-heap CTL.
5. **Full SDK packaging**: `CMakeLists.txt` install rules, `.github/workflows/release.yml`, and `.github/workflows/release-assets.yml` package both `bin/c+` and full C+ SDK source (`include/`, `stdlib/`, `third_party/ctl/`, `lib/*.a`, `share/cplus/libc_contracts.json`, `SDK_README.md`), with automatic standalone header/lib discovery in `compiler/Driver/Driver.cpp`.
6. **Distribution packages**: `packaging/package-debian.sh` (`.deb`), `packaging/package-arch.sh` (`.pkg.tar.zst` + `PKGBUILD`) and `packaging/package-windows.sh` (`.zip`) build Debian, Arch and Windows artifacts from the same installed stage, so the release page carries the compiler, the SDK sources and native packages for every verified target.

### Release-candidate hardening (post-PR review)

- **`--strict` print dispatch false positive**: `cplus_print_arg`, `CPLUS_FMT_KIND` and `CPLUS_SCAN_KIND` dispatched with `_Generic((x) + 0, ...)`. The `+ 0` is runtime arithmetic inside a macro expansion, so STRICT refused to certify any `print`/`println`/`scan` call with a variable operand. The integer types are now enumerated in `_Generic` directly and STRICT accepts them.
- **`cplus_println_end()` on an empty buffer**: one bare `println()` with no values wrote `buf[0] = '\n'` through a never-allocated per-thread buffer and crashed. The empty-line case now grows the buffer through the checked append path.
- **`_Bool` printing**: `_Bool` operands previously promoted to `int` and rendered as `1`/`0`; they now reach `CPLUS_PRINT_BOOL` and render `true`/`false`, matching the runtime contract and the other suites. Golden updated in `tests/cases/cp_headers.expected`.
- **Stale print expectations**: `tests/runtime/test_runtime_safety.c`, `tests/edge100/runtime/harness.cp`, `benchmarks/scoped_bump`, `benchmarks/scoped_apps` and `benchmarks/safety_compare` still assumed the pre-split `print` (newline-terminated). They now use `println` where a line is expected, and the raw-entry-point cases pair `cplus_print_begin()` with the matching terminator.
- **`realloc` source contract**: `tests/edge100/runtime/harness.cp` released the retired source pointer after `cplus_realloc`. `realloc` retires it (documented in `docs/CORE_SAFETY.md`), so the cases now release only the result.
- **Over-long `scan` case**: `scan_str_bounded` is a fail-closed case (6-byte token into a 4-byte destination, exit 101); the expectation row claimed success.
- **Benchmark flake**: the scoped-bump `ratio_ge_2` claim now measures best-of-3 per arm, so the deterministic 2x claim is not decided by one noisy scheduler sample.
- **E2E harness paths**: `tools/run_all_os_e2e.sh` now resolves `build/c+` (the documented layout) with `build-alpha/c+` as fallback, and runs CTest from the build tree that exists.

### Real GPU Games, Examples & Migrated Suites
- **Real GPU 3D games & GUI apps**: Upgraded and verified `doom3d.cp` (`DOOM3D 10 10 0`), `doom_pico` E1M1 (`DOOM_PICO_CPLUS 12 12 0`), `minecraft3d` (`MINECRAFT3D 12 12 0`), `craft_cplus` (`CRAFT_CPLUS 10 10 0`), `raylib_demos` (`RAYLIB_DEMOS 12 12 0`), `Nuklear` (`NUKLEAR_GUI_TEST 7 7 0`), `microui` (`MICROUI_TEST 6 6 0`), and `ports_modern_c` (`32 32 0`).
- **Examples & stdlib migration**: Migrated `deep_*.cp` (`87/87`) and `examples/cplus_samples/` (`40/40`) and all `tests/cplus_syntax/run*.sh` suites (`100%`). Fixed `benchmarks/run_complex_bench.py` 6-phase parser and test runner `build/c+` fallback paths.

### Verification & Benchmarks (macOS arm64)
- Compiler tests: `202 passed, 0 failed`; Core safety: `163 passed, 0 failed`; Libc: `118 passed, 0 failed`; CRT unit: `106 passed, 0 failed`; Deep stdlib: `87 passed, 0 failed`; CTL suite: `214 passed, 0 failed`; Complex 6-phase checksum benchmark (`scale=5`, `runs=3`): all 6 checksums identical across `c+ safe`, `c+ legacy`, and `clang -O2`.
