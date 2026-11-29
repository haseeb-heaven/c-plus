<!-- C+ project README -->
<h1 align="center">C+</h1>

<p align="center">
  <img src="https://d2ol7oe51mr4n9.cloudfront.net/user_3JErG8zqlGYsweMFsNFFIyLXBPW/d8b86101-36f0-420a-b06f-9f6427f3c909.png" alt="C+ — The safest next version C++ never shipped" width="680">
</p>

<p align="center">
  <strong>The safest next version C++ never shipped.</strong><br>
  An experimental C-compatible language focused on compiler-assisted safety and native performance.
</p>

<p align="center">
  <a href="https://github.com/haseeb-heaven/c-plus/stargazers"><img src="https://img.shields.io/github/stars/haseeb-heaven/c-plus?style=for-the-badge&logo=github&color=gold" alt="GitHub stars"></a>
  <a href="https://github.com/haseeb-heaven/c-plus/blob/develop/LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue?style=for-the-badge" alt="MIT license"></a>
  <img src="https://img.shields.io/badge/language-C%2B%2B20-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++20">
  <img src="https://img.shields.io/badge/status-experimental-orange?style=for-the-badge" alt="Experimental">
</p>

---

C+ ships **Nuklear** and **microui** as standard immediate-mode GUI libraries (MIT-licensed, vendored with their licenses). See [docs/GFX_LIBRARIES.md](docs/GFX_LIBRARIES.md).

## 🆕 New alpha release - try it out

**C+ 0.2.0-alpha is released.** A prebuilt macOS arm64 binary is attached
to the [GitHub pre-release](https://github.com/haseeb-heaven/c-plus/releases/tag/v0.2.0-alpha).
Download, extract, add bin/ to PATH, run c+ --version, and build a .cp file.
Linux and Windows are source-build / compile-only CI today; see platform
status in docs/LIMITATIONS.md. Feedback and issue reports are welcome on
[Issue #22](https://github.com/haseeb-heaven/c-plus/issues/22) and
[PR #17](https://github.com/haseeb-heaven/c-plus/pull/17).

```sh
tar -xzf cplus-alpha-macos-arm64-v020.tar.gz
cd cplus-alpha-release2 && export PATH=$PWD/bin:$PATH
c+ --version   # C+ 0.2.0
```

## ✨ What is C+?

C+ keeps familiar C syntax and adds compiler-assisted safety checks, deterministic resource cleanup, managed allocation, and a growing standard-library layer.

## 🛡️ Safety architecture

C+ applies checks at more than one stage. The compiler rejects violations it can prove before execution. Runtime instrumentation catches supported violations that depend on values only known while the program runs. Safer library interfaces add checks at API boundaries.

```mermaid
flowchart TD
    A[C+ source] --> B[C+ lexer and rewriter]
    B --> C[C+ static analysis]
    C --> D{Provable violation?}
    D -->|Yes| E[Compile-time diagnostic]
    D -->|No| F[RAII and ownership lowering]
    F --> G[Generated C and C+ runtime]
    G --> H[Clang checks and UBSan]
    H --> I[LLVM optimization and code generation]
    I --> J[Native executable]
    J --> K{Runtime violation?}
    K -->|Yes| L[Diagnostic and fail-fast exit]
    K -->|No| M[Continue execution]
    N[C+ standard and safer libraries] -.->|Checked API boundaries| G
```

### 1. Compile-time safety — C+ analysis + Clang

Before native code generation, C+ rewrites its language extensions and runs static checks. Its current checks include:

- Provable constant and supported counted-loop out-of-bounds array accesses.
- Supported provable null dereferences.
- Ownership copies, use-after-move and borrowed-pointer escape checks.
- Selected Clang diagnostics promoted to errors, such as array bounds and uninitialized reads.
- Deterministic cleanup insertion for supported resource scopes.

Clang handles C parsing, type checking and diagnostics. LLVM handles optimization and native code generation. **LLVM is not, by itself, a proof that a program is memory-safe.**

### 2. Runtime safety — instrumentation + C+ runtime

Some invalid values cannot be known at compile time. Safe builds use Clang's supported sanitizer instrumentation, including undefined-behaviour, bounds, null and alignment checks. The C+ runtime also provides:

- Checked array-index and pointer helpers.
- Managed allocation tracking and allocation-size metadata.
- Detection of managed double-free and invalid release.
- Explicit checks that a managed allocation is still live.
- Reverse-order cleanup for managed allocations and resource destructors.
- Fail-fast diagnostics with deterministic exit codes.

```mermaid
flowchart TD
    A["Runtime input / computed index"] --> B["Instrumented array access"]
    B --> C{"Index within bounds?"}
    C -- Yes --> D["Perform access"]
    C -- No --> E["UBSan / C+ runtime diagnostic"]
    E --> F["Abort: non-zero exit"]
```

### 3. Standard library and safer APIs

The library layer reduces common risks at the point where programs use APIs:

- `String` uses managed storage and scope cleanup.
- `IntVec` tracks length and capacity.
- Format-free `print` / `scan` helpers reduce format-string mistakes; string input is bounded.
- Checked library functions validate supported sizes, arguments and operation results.

The standard library and hardened libc are **in progress**, not a complete ISO C replacement. Library checks complement compiler analysis; they do not make arbitrary raw pointers safe. See [Issue #22](https://github.com/haseeb-heaven/c-plus/issues/22) and [PR #17](https://github.com/haseeb-heaven/c-plus/pull/17).

### 4. Two library models — checked vs modern (issue #250)

| Model | What it is | Use when |
| --- | --- | --- |
| **CHECKED `_s`** | Plain C wrappers under `stdlib/safe/`; checked heap, capacity proven at each call; exported C ABI and legacy symbols unchanged | Hardening existing C source, public C boundaries or precompiled C libraries you cannot rewrite |
| **MODERN Goose-style C+** | `.hp` modules with RAII `drop()`, datastack/arena allocation, one-store release and stable handles | Writing new C+ source where you own the call sites and want no per-object malloc on the hot path |

Neither is a complete ISO C replacement: the checked layer covers a catalogued
subset, and "no heap" is an opt-in policy for C+ source, not a claim about C or
library internals. Full map in the
[migration overview](docs/stdlib/MIGRATION_250.md), call-by-call choices in the
[compatibility matrix](docs/SAFE_S_COMPATIBILITY_MATRIX.md), and verification in
the [ABI gate](docs/abi/ABI_GATE.md) / `tests/compiler/abi_gate/run.sh`.

## 🧪 Safety examples

The following examples show the difference between a violation that can be proven before execution and one that is only known at runtime.

**A. Compile-time rejection - known out-of-bounds loop**

```c
static int grid[4][4];

int main(void) {
    for (int cell_index = 0; cell_index < 20; cell_index++) {
        grid[cell_index / 4][cell_index % 4] = cell_index;
    }
    return 0;
}
```

The C+ static-bounds check proves that the loop reaches row 4 in a four-row
array and reports an out-of-bounds compile error. No executable is produced.

**Compiler output**

```text
c+ demo.cp -o demo
demo.cp:5:13: error: [CPLUS-BOUNDS] out-of-bounds access: index 4 reaches past array 'grid' of length 4
          grid[cell_index / 4][cell_index % 4] = cell_index;
              ^
help: use a bound of grid.len or a smaller index
```

**B. Runtime rejection - index only known during execution**

```c
#include <stdio.h>

static volatile int runtime_index = 7;

int main(void) {
    int values[4] = { 10, 20, 30, 40 };

    printf("valid: %d\n", values[2]);
    printf("invalid: %d\n", values[runtime_index]);
    puts("This line must not be reached");
    return 0;
}
```

The `volatile` value prevents the compiler from treating the index as a
known constant. The program compiles, but the instrumented runtime detects
the invalid index and terminates with a diagnostic; the final line never
executes.

**Runtime output**

```text
demo.cp:10:30: runtime error: index 7 out of bounds for type 'int[4]'
SUMMARY: UndefinedBehaviorSanitizer: undefined-behavior demo.cp:10:30
valid: 30
Abort trap: 6
```

## Why C+ is not just strict C

Strict C catches syntax and type errors. C+ adds **compile-time proof**,
**runtime guards**, and a **no-heap datastack model inspired by GooseLang**:
scoped arenas with one-store release, so most code never calls malloc.

| # | Example | Caught by | Result |
|---|---|---|---|
| 1 | `values[20]` on `int values[4]` | compile-time | `[CPLUS-BOUNDS]` error, no binary |
| 2 | `message[0xFFFFF]` on a string literal | compile-time | bounds error (proven extent) |
| 3 | `item` used after `cplus_free(item)` | compile + runtime | `[CPLUS-FREE]` refusal, trap 104 |
| 4 | datastack frame overflow | runtime | chained block, never overflows |
| 5 | view after arena reset | runtime | stale token fails `stdlib_view_validate` |

**1. Compile-time bounds**

```c
int values[4] = { 0 };
const int index = 20;

values[index] = 1;
/* error: [CPLUS-BOUNDS] index 20 outside bounds of 'values' */
```

**2. String-literal extent**

```c
#include <stdio.h>

const char *message = "Heaven";
const int offset = 0xFFFFF;

printf("%c\n", message[offset]);
/* error: index outside the proven extent of the string literal */
```

**3. Use after free**

```c
#include "cplus/cplus.h"

int *item = cplus_new(int);

cplus_free(item);
*item = 3;   /* [CPLUS-FREE] pointer already released (exit 104) */
```

**4. Datastack arena (no heap, GooseLang-style)**

```c
#include "stdlib/datastack.hp"
#include "stdlib/scoped_mem.hp"

error status = error();
stdlib_datastack arena;

stdlib_datastack_init(&arena, 4096u, &status);
stdlib_scratch_scope scope = stdlib_scratch_scope(&arena);

unsigned char *buffer =
    (unsigned char *)stdlib_datastack_alloc(&arena, 64u, 16u, &status);

scope.drop();   /* one-store rewind; 0xDD poison in debug */
```

**5. Stale view after reset**

```c
#include "stdlib/arena.hp"
#include "stdlib/view_lifetime.hp"

error status = error();
stdlib_arena arena;
unsigned char *view;
unsigned long long token = 0;

stdlib_arena_init(&arena, 128u, &status);
view = stdlib_arena_take_checked(&arena, 32u, 16u, &token, &status);

stdlib_arena_destroy(&arena, &status);
if (stdlib_view_validate(view, token) == 0) {
    /* false: the reset retired the token */
}
```

## Why choose C+

- **Same C source:** `.cp` files stay C-compatible; `LEGACY` keeps your bytes unchanged. Existing C libraries link as-is.
- **Same C ABI:** `sizeof`/`alignof` of C structs, unions and raw pointers never change. Metadata lives in side tables, so raylib/Nuklear/SDL3 just work.
- **Compile-time + runtime safety:** proven bounds/lifetime diagnostics before execution, then runtime guards and a live-pointer table after it.
- **Not Rust-style safety:** borrow checking would need pointer/layout changes and break the C ABI. C+ uses GooseLang-style side tables and scoped arenas instead.
- **No heap by default:** datastack arenas bump-allocate and rewind with one store; RAII `drop()` is deterministic. No GC, no malloc on the hot path.
- **Fast where it counts:** measured bump allocation `23-30 ns/op` vs checked heap `206-328 ns/op`. Guards have a cost (`--release --sanitize=none` opts out); see [benchmarks](proof/benchmarks/README.md).

## Comparison: C+ vs C3, Fil-C, Zig

| Aspect | C+ | C3 | Fil-C | Zig |
|---|---|---|---|---|
| Runtime safety | guards + live table, no GC | opt-in bounds/checks | invisible capabilities (side tables) + GC | optional safety checks (disablable) |
| Compile-time | proven diagnostics, STRICT gate | contracts, contracts in types | LLVM-based static checks | comptime, compile-time evaluation |
| RAII | deterministic `class` + `drop()` | `defer`, scoped | GC-managed | `defer`/`errdefer` (manual) |
| Speed (this host) | 2.743 ns/iter (heavy, c+ release) | NOT_TESTED | NOT_TESTED | 3.121 ns/iter (heavy) |
| Safety model | heap-free datastacks + guards | modern C-like, contracts | capability pointers, unchanged `sizeof(T*)` | manual ownership + optional checks |
| C source preserved | yes (`.cp`, `LEGACY` keeps bytes) | no (new syntax) | yes (compiles C) | no (new syntax) |
| C ABI preserved | yes (`sizeof`/`alignof` fixed) | C interop only | yes (8-byte pointers) | C interop only |
| Parameters/generics | `Vec(T)`/`Slice(T)` + C wrappers | generics | C macros | `comptime` generics |

C3/Fil-C binaries are absent here, so speed is `NOT_TESTED` - never fabricated.
Full data: [benchmarks](proof/benchmarks/README.md).

## 📚 Examples index

- [CLI + web + SQL apps](apps/README.md) and [games/GUI](proof/games_apps/README.md)
- [raylib 2D + real GPU 3D](examples/raylib_demos/README.md)
- [Nuklear GUI](examples/nuklear_gui/README.md) and [microui calculator + notes](examples/microui/README.md)
- [olive.c 2D software renderer](examples/modern_c_ports/olive_demo/README.md)
- [All proof evidence](proof/README.md) - real SDL3 framebuffer PNGs, not CLI transcripts
- [Goose-style modern string migration (issue #250)](examples/stdlib_migration/modern_string.cp)

### Goose-style modern string migration (issue #250)

[`examples/stdlib_migration/modern_string.cp`](examples/stdlib_migration/modern_string.cp)
uses the managed `string` / `string_view` API from `stdlib/string.hp` with the
thread data stack from `stdlib/datastack.hp` and the one-store RAII scope from
`stdlib/scoped_mem.hp`. Each round builds text through the scratch allocator,
hashes the live view, then drops the owner and rewinds the frame; no raw heap
call appears on the hot path and the gate builds with `-DCPLUS_NO_HEAP`. This
uses only existing C+ syntax and leaves the C ABI untouched.

```sh
CPLUS_BIN=build-alpha/c+ sh tests/stdlib_migration/run_modern_string.sh
# MODERN_STRING rounds=128 checksum=7039638585770518173 failures=0
# MODERN_STRING_TEST 3 3 0
```

The checksum is a fixed FNV-1a over generated view bytes, so the gate proves
deterministic work; it is not a timing or speed claim.

## GUI demos - real libraries, real C ABI

![Nuklear GUI](examples/nuklear_gui/screenshots/nuklear_gui.png)

![microui calculator and notes](examples/microui/screenshots/microui.png)

![Olive UI](examples/modern_c_ports/olive_demo/screenshots/olive_sdl_view.png)

| Demo | C source stays C | Library form | Gate |
|---|---|---|---|
| [Nuklear](examples/nuklear_gui/README.md) | `third_party/nuklear/nuklear_impl.c` + C backend | static C objects + dynamic SDL3 | `NUKLEAR_GUI_TEST 7 7 0` |
| [microui](examples/microui/README.md) | `stdlib/microui/microui.c` + C backend | static C objects + dynamic SDL3 | `MICROUI_TEST 6 6 0` |
| [Olive](examples/modern_c_ports/olive_demo/README.md) | `olive.c` via `c+ --legacy-c` | static `.a` or dynamic `.dylib` | `OLIVE_SDL_TEST 6 6 0` |

All three keep C `sizeof`/`alignof` unchanged, link prebuilt C libraries
directly, and capture real framebuffer screenshots - not CLI transcripts.
The [raylib demos](examples/raylib_demos/README.md) additionally prove both
`libraylib.a` (static) and `libraylib.6.2.0.dylib` (dynamic) work unchanged.

## 🚀 Quick start

**Requirements:** CMake, a C++20 compiler, and LLVM/Clang development packages.

```sh
cmake -S . -B build
cmake --build build --target c+ -- -j4
./build/c+ build apps/legacy_demos/A_hello.c -o hello
./hello
```

### CLI

| Command | Action |
|:--|:--|
| `./build/c+ build file.c -o app` | Compile |
| `./build/c+ run file.c -o app` | Build and run |
| `./build/c+ check file.c` | Check source |
| `./build/c+ test` | Run tests |
| `./build/c+ demos` | Run demos |
| `./build/c+ bench` | Run benchmarks |

## 📊 Development status

| Component | Status |
|:--|:--|
| Compile-time checks | 🟡 Implemented for a documented subset |
| Runtime checks | 🟡 UBSan + C+ runtime checks |
| RAII and managed memory | 🟡 Implemented with documented limits |
| Standard / safer libraries | 🟡 Partial; expanding |
| Strict safe mode | 🚧 Enforcement and coverage in progress |

> **Honest scope.** The standard library and hardened libc are **in progress**,
> not a complete ISO C replacement. Library checks **complement** compiler
> analysis; they do **not** make arbitrary raw pointers safe. C+ is an
> experimental C-compatible language, not a proof of full memory safety.
> Details and open work: [Issue #22](https://github.com/haseeb-heaven/c-plus/issues/22)
> and [PR #17](https://github.com/haseeb-heaven/c-plus/pull/17).

### Production readiness: NO - alpha, not for production

C+ 0.2.0-alpha is **not stable or production-ready**. Evidence: CI on
`alpha-version` has red jobs (macOS core-safety trap cases exit 127 instead of
abort codes; Linux ABI gate fails on a hard-coded `/opt/homebrew/bin/gcc-14`;
deep-stdlib fails with allocation-registration errors; CRT I/O-clamp tests fail
3 cases). The `fread_s`/`fwrite_s` contract is contradictory. Windows is
compile-only. Independent OpenQodex review is incomplete (disk-full + quota).
ISO C coverage, general use-after-free detection and borrow-style safety are
not complete - see [limitations](docs/LIMITATIONS.md).

What **is** real: 188/0 core tests, 118/0 libc, ctest 2/2, real
raylib/Nuklear/microui/Olive framebuffer demos, checksum-verified benchmarks,
and an intact C ABI. Use it for evaluation and feedback, not production.


### Current work

- [Compiler development · Issue #21](https://github.com/haseeb-heaven/c-plus/issues/21) · [PR #16](https://github.com/haseeb-heaven/c-plus/pull/16)
- [Hardened library · Issue #22](https://github.com/haseeb-heaven/c-plus/issues/22) · [PR #17](https://github.com/haseeb-heaven/c-plus/pull/17)
- [Verification and release gate · Issue #23](https://github.com/haseeb-heaven/c-plus/issues/23)

## Advanced types (issue #251)

The ABI-safe subset of fixed-width and arbitrary-width integers, checked arithmetic,
geometry/color types, result/variant wrappers and SoA is documented in
`docs/cplus/ISSUE_251_ADVANCED_TYPES.md`, with a runnable example at
`examples/cplus_samples/35_advanced_types.cp`. Templates, SIMD and reflection remain
explicitly `NOT_IMPLEMENTED`.

## Compatibility and memory model

C source and the C ABI are unchanged (`sizeof`/`alignof` of C structs, unions
and raw pointers stay fixed); existing C++ source and ABI are unchanged too.
The C++ ABI **may** change only for new C+ modern STL-style libraries
(`vector<int>`-looking APIs with `push`/`push_forward`) that use no dynamic heap
and rely on compiler-managed Goose-style datastacks: no
`malloc`/`calloc`/`realloc`/`free`/`new`/`delete`, and no hidden heap fallback.
Existing C/C++ mode keeps its meaning; the modern layer is opt-in. Full policy,
mode semantics, exclusions and gate evidence:
[docs/cplus/COMPATIBILITY_AND_MEMORY_MODEL.md](docs/cplus/COMPATIBILITY_AND_MEMORY_MODEL.md).

## C+ STL spec

The authoritative user-supplied specification for the C+ STL extension — the
C++-shaped API surface, memory policies, convenience methods, compatibility
requirements and implementation instruction — is recorded verbatim in
[docs/cplus/STL_EXTENSION_SPEC.md](docs/cplus/STL_EXTENSION_SPEC.md). It also
carries an explicit HONEST STATUS section: the `std::` spellings are reference
syntax only, not compilable C+ syntax today. See the
[Compatibility and memory model](#compatibility-and-memory-model) policy and
[STL_EXTENSION_DESIGN.md](docs/cplus/STL_EXTENSION_DESIGN.md) for the measured
syntax probes.

## 🧪 Verify

```sh
./tests/run_tests.sh
./apps/legacy_demos/run_demos.sh
./benchmarks/run_bench.sh
```

Passing tests do not prove general memory safety. Review the [status](docs/STATUS.md), [limitations](docs/LIMITATIONS.md), [architecture](docs/ARCHITECTURE.md), and [roadmap](docs/ROADMAP.md).

## 🤖 AI-assisted development

AI assistants were used in the implementation of this project. Heaven created the language design and vision, directed all technical decisions, and personally reviewed and tested the work. AI-assisted code remains subject to the same review, regression tests, and verification gates as hand-written code; no claim of autonomous correctness is made.

## 🤝 Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) and [LICENSE](LICENSE).

## ⚡ Benchmarks and proof (measured, this host, all installed languages)

Five complex workloads, all compiled with **`c+`** and checksum-verified
(`safe` = default runtime guards, `fast` = `--legacy-c`). Raw binaries and
logs: [`proof/benchmarks/README.md`](proof/benchmarks/README.md).

| # | Complex category | `c+` safe | `c+` fast | Winner | Checksum match |
|---|---|---:|---:|---|---|
| 1 | Integer compute (100M iterations) | 649 ms | **135 ms** | fast 4.8x | yes |
| 2 | Pointer chase (1M-node ring) | 388 ms | **73 ms** | fast 5.3x | yes |
| 3 | Method dispatch (50M calls) | 458 ms | **106 ms** | fast 4.3x | yes |
| 4 | RAII loop | 454 ms | **73 ms** | fast 6.2x | yes |
| 5 | Allocation churn | 578 ms | **518 ms** | fast 1.1x | yes |

Every row ran the same binary twice with identical output, so no phase was
optimised away. The `safe` column is the cost of C+ runtime guards; the
`fast` column is the same C+ lowering without them.

### Allocation - clear winner: datastack bump

| Method | Time |
|---|---:|
| Datastack bump (`benchmarks/scoped_bump`) | **30 ns/op** |
| Checked heap, same workload | 328 ns/op |
| Datastack bump (`benchmarks/scoped_apps`) | **23 ns/op** |
| Checked heap, same workload | 206 ns/op |

### Head-to-head - 2M iterations, checksum `16776346274400` verified on every binary

| Language / toolchain | Compile | Runtime | ns/iter | Score |
|---|---:|---:|---:|---|
| Rust `-O` | 0.796 s | **0.00221 s** | **1.104** | **fastest runtime** |
| Goose native (`goose build`) | **0.220 s** | 0.00249 s | 1.243 | fastest compile |
| Zig `ReleaseFast` | 6.710 s | 0.00253 s | 1.265 | 3rd runtime |
| C+ `--release --sanitize=none` | 1.364 s | 0.00360 s | 1.802 | 4th runtime |
| C+ `--default` (guards on) | 1.017 s | 0.01878 s | 9.390 | guarded mode |
| C3 | NOT_TESTED | NOT_TESTED | NOT_TESTED | compiler not installed |
| Fil-C | NOT_TESTED | NOT_TESTED | NOT_TESTED | compiler not installed |

Heavy 200M-iteration loop (checksum `1677765674676096`): C `1.948`,
Goose `2.061`, C+ release `2.743`, Zig `3.121`, Rust `3.744` ns/iter -
different workload, different winner. C3/Fil-C binaries absent, so
`NOT_TESTED` rather than a made-up number.


### Long-running complex workload (`benchmarks/complex_workload.c`, scale 100)

Six phases, all checksum-verified, compiled with `c+ --legacy-c`. Total
**103.0 s** on this host. Two independent scale-5 runs produced identical
checksums for every phase, so no work was optimised away.

| Phase | Work | Time | Checksum |
|---|---|---:|---|
| matrix | 96x96 dense multiply, 12,000 rounds | **100.496 s** | 9182497956244640287 |
| hash | 70,000 small allocations in bucket chains | 0.041 s | 1462320784612613700 |
| sort | 32,000-element qsort + order check | 0.006 s | 14626053084213574870 |
| arena | 1 MiB bump block, 6,000 reset cycles | 1.772 s | 8206083925863864734 |
| primes | 120,000 candidates, nested O(N sqrt N) division; 11,301 primes | 0.006 s | 1928916027802753781 |
| bubble | 9,000-element O(N^2) bubble sort | 0.698 s | 3054727528784959324 |
| **TOTAL** | | **103.019 s** | six checksums above |

### Memory model - winner: datastack (no heap)

| Model | Language | Allocation | Release | Gate |
|---|---|---:|---|---|
| datastack bump | C+ | **30 ns/op** | one store | `MEMORY_MODEL_TEST 3 3 0` |
| dynamic heap | C/Rust/Zig | 328 ns/op | `free`/drop | - |
| datastack/arena | Goose | 61 ns/op | one store | `GOOSE_ARENA_OK` |
| dynamic heap | Goose | 163 ns/op | GC/free | - |

C+ has no general heap on the hot path: scoped arenas and one-store
release replace per-object malloc. Run `sh tests/memory_model/run.sh` for
the end-to-end datastack proof (C+ scoped memory + Goose arena checksum).
### Evidence gates (correctness, not speed)

- `crt unit tests: 106 passed, 0 failed`; `deep stdlib tests: 87 passed, 0 failed`.
- `MEMSAFE 5 5 0`; `EDGE1000 24797 24797 0`; `FUZZ10K json_log 10000 0 0 0`.
- Real apps: `APPS 3 3 0`, `GAME_SUITE 4 4 0`, `RAYLIB_DEMOS 12 12 0`, `NUKLEAR_GUI_TEST 7 7 0`.

Screenshots: [`proof/all_apps_games_screenshots/README.md`](proof/all_apps_games_screenshots/README.md).
Philosophy: [`docs/CORE_PHILOSOPHY.md`](docs/CORE_PHILOSOPHY.md).
STL extension: [27-container API table](docs/cplus/STL_EXTENSION_API.md) and [Goose-style heap-free memory model](docs/cplus/STL_EXTENSION_MEMORY.md).
## Design provenance

C+ is **mostly inspired by Fil-C, the C3 language and the Goose language**:
Fil-C for out-of-band pointer validity with an unchanged C pointer ABI, C3 for
modern C-compatible syntax and diagnostic style, and Goose for safe-systems
ergonomics and the cross-language benchmark reference. GooseLang lives at <https://github.com/aardappel/goose> (Apache-2.0) and
supplied the scoped/arena ideas; TrapC and Rust are
referenced as safety models, not as code sources.

No source from those projects was copied unless vendored with its own license
(see proof/benchmarks/README.md for cross-language data and
docs/security/upstream-techniques.md for source-cited Fil-C notes). This is
not a claim of equivalence to any of them, nor of 100% memory safety. Full
details: docs/DESIGN_PROVENANCE.md.
Upstream licenses and vendored-library provenance: [docs/libc/SAFER_UPSTREAM_INTEGRATION.md](docs/libc/SAFER_UPSTREAM_INTEGRATION.md).
