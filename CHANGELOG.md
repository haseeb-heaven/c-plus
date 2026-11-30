# Changelog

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

### Real GPU Games, Examples & Migrated Suites
- **Real GPU 3D games & GUI apps**: Upgraded and verified `doom3d.cp` (`DOOM3D 10 10 0`), `doom_pico` E1M1 (`DOOM_PICO_CPLUS 12 12 0`), `minecraft3d` (`MINECRAFT3D 12 12 0`), `craft_cplus` (`CRAFT_CPLUS 10 10 0`), `raylib_demos` (`RAYLIB_DEMOS 12 12 0`), `Nuklear` (`NUKLEAR_GUI_TEST 7 7 0`), `microui` (`MICROUI_TEST 6 6 0`), and `ports_modern_c` (`32 32 0`).
- **Examples & stdlib migration**: Migrated `deep_*.cp` (`87/87`) and `examples/cplus_samples/` (`40/40`) and all `tests/cplus_syntax/run*.sh` suites (`100%`). Fixed `benchmarks/run_complex_bench.py` 6-phase parser and test runner `build/c+` fallback paths.

### Verification & Benchmarks (macOS arm64)
- Compiler tests: `202 passed, 0 failed`; Core safety: `163 passed, 0 failed`; Libc: `118 passed, 0 failed`; CRT unit: `106 passed, 0 failed`; Deep stdlib: `87 passed, 0 failed`; CTL suite: `214 passed, 0 failed`; Complex 6-phase checksum benchmark (`scale=5`, `runs=3`): all 6 checksums identical across `c+ safe`, `c+ legacy`, and `clang -O2`.
