<!-- C+ project README -->
<h1 align="center">C+</h1>

<p align="center">
  <img src="https://d2ol7oe51mr4n9.cloudfront.net/user_3JErG8zqlGYsweMFsNFFIyLXBPW/d8b86101-36f0-420a-b06f-9f6427f3c909.png" alt="C+ — The safest next version C++ never shipped" width="680">
</p>

<p align="center">
  <strong>The safest next version C++ never shipped.</strong><br>
  An experimental C-compatible language focused on compiler-assisted safety, deterministic cleanup, and native performance.
</p>

<p align="center">
  <a href="https://github.com/haseeb-heaven/c-plus/stargazers"><img src="https://img.shields.io/github/stars/haseeb-heaven/c-plus?style=for-the-badge&logo=github&color=gold" alt="GitHub stars"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue?style=for-the-badge" alt="MIT license"></a>
  <img src="https://img.shields.io/badge/language-C%2B%2B20-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++20">
  <img src="https://img.shields.io/badge/status-experimental-orange?style=for-the-badge" alt="Experimental">
</p>

---

## ✨ What is C+?

C+ is a new programming language designed and handcrafted by me — a C extension language in the family of C3, Odin, and Zig, built around stronger compile-time and runtime safety.

## 🌐 Try it Online

- **Playground:** [Try it Online](https://haseeb-heaven.github.io/c-plus/playground/)
- **Website:** [haseeb-heaven.github.io/c-plus](https://haseeb-heaven.github.io/c-plus/)

In plain terms: if you know C, you already know how most C+ code reads. You write `.cp` source files with familiar C syntax, pointers, structs, and direct control over memory layout, and the `c+` compiler builds native executables that keep the C ABI and link existing C libraries unchanged. On top of C, C+ adds compiler-assisted bounds/lifetime checks, runtime guards, deterministic RAII cleanup (`class` + `drop()`), checked Safe-C (`*_s`) APIs, and an optional zero-heap CTL/STL standard library backed by arenas, pools, and datastacks.

C+ ships **Nuklear** and **microui** as standard immediate-mode GUI libraries (MIT-licensed, vendored with their licenses). The media stack wraps **SDL3** (2D), **raylib** (3D), **stb** (images/text), **sokol** (2D/3D/games), **miniaudio** (audio), and **FFmpeg** (video) behind plain-C ABI boundaries. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md), the [FFI guide](FFI.md), and the [examples index](examples/README.md) — browse every example interactively with `python3 examples/generate_index.py` → `examples/index.html`.

> **Experimental alpha — not production-ready.** C+ 0.3.3-alpha is an
> experimental compiler/SDK milestone. C+ provides compiler- and
> runtime-assisted safety checks for supported patterns, but it is **not
> memory-safe in every situation** and must not be represented as
> production-grade memory safety. Legacy C mode is explicitly unsafe.
> Safe mode keeps **warnings-as-errors enabled by default**; use `--strict`
> for the fail-closed mode that rejects unverified operations rather than
> warning. See [Limitations](docs/LIMITATIONS.md) before relying on any
> guarantee.

## 🧱 The four pillars — what C+ delivers today, and where each stops

| Pillar | Delivered today | Where it stops | Details |
| --- | --- | --- | --- |
| 🔒 **Memory safety** | Lifetime, bounds, nullability and lock checks; runtime bounds/double-free guards; `--strict` fails closed. | Not general safety: no borrow checker or typed lifetimes, no generation tags, memory escapes accepted, global-pointer races unseen, WASM skips ownership analysis. | [Limitations §7](docs/LIMITATIONS.md#7-language-and-safety-limits-condensed) |
| ⚡ **Performance** | Native Clang/LLVM code: parity on the 8B loop, 1.01–1.05x C on three suites. | Guards cost 2.4–10.7x on guarded workloads; opt-outs unsafe; host-specific numbers. | [Benchmarks](#-benchmarks-and-proof-measured-this-host) |
| 🚀 **Fast compilation** | One pass + one clang call: 0.304 s vs C 0.049 s, C++ 0.154 s, Rust 0.117 s. | About 6x clang for plain C; no incremental build or object cache. | [Cross-language table](#cross-language-benchmark--one-row-per-language-macos-arm64-checksum-verified) |
| ✍️ **Easy syntax** | C syntax plus `class`/RAII `drop()`, generic containers, CTL `scan`/`getline`, `defer`. | Needs `this->field`; `setjmp`/`longjmp` exceptions skip destructors; policy tags must match allocation site. | [Examples](#-c--safe-c-examples) |

Runnable examples for every item in the table are further down in [C+ & Safe-C Examples](#-c--safe-c-examples).

## 🆕 New alpha release (`v0.3.3-alpha`) - try it out

**C+ 0.3.3-alpha** bundles both the `c+` compiler toolchain AND the full C+ SDK source (`stdlib/`, `third_party/ctl/`, `include/`, `lib/`, `share/cplus/libc_contracts.json`, `SDK_README.md`) in the release archives on the [GitHub Release page](https://github.com/haseeb-heaven/c-plus/releases/tag/v0.3.3-alpha) · [CHANGELOG.md](CHANGELOG.md).

- **C source and C ABI preserved** (`--strict` / `--legacy-c`; unchanged `sizeof`/`alignof` and raw `T*`).
- **Standard C stdlibs work unmodified**; C++ syntax source (`class`, constructors, `this->`, `std::vector<T, arena>`, `std::map<K, V, arena>`, nested owning containers) is supported while C++ ABI is intentionally unconstrained for the modern layer.
- **Modern C+ stdlibs (`stdlib/`, CTL, Safe-C `_s`) are completely optional**: choose original ISO C headers (`<stdio.h>`, `<stdlib.h>`), checked Safe-C `_s` (`malloc_s`, `calloc_s`, `realloc_s`, `free_s`), or zero-heap Goose-style datastacks/arenas (`stdlib/datastack.hp`, `stdlib/arena.hp`, `stdlib/mempool.hp`, `stdlib/no_heap.hp`). See [`SDK_README.md`](SDK_README.md) and [`CHANGELOG.md`](CHANGELOG.md).
- **Native packages**: this release publishes Linux `.deb` and `.pkg.tar.zst` + `PKGBUILD` next to the tarballs, all built from the same installed stage; the Windows SDK `.zip` is produced only when a Windows runner actually builds a binary, and `v0.3.3-alpha` publishes no Windows artifact. See [Distribution packages](SDK_README.md#distribution-packages).

```sh
tar -xzf cplus-v0.3.3-alpha-macos-arm64.tar.gz
export PATH="$PWD/bin:$PATH"
c+ --version   # C+ 0.3.3-alpha

# Debian / Arch users can install the packaged tree instead:
#   sudo dpkg -i cplus_0.3.3-alpha_amd64.deb
#   sudo pacman -U cplus-0.3.3_alpha-x86_64.pkg.tar.zst
```

Using C+ from a project of your own — install, `find_package(cplus CONFIG)` or
`pkg-config`, build — is covered in [docs/INTEGRATING.md](docs/INTEGRATING.md),
with a buildable [CMake consumer example](examples/integration/cmake-consumer).

## 🚀 Quick start

**Requirements:** CMake, a C++20 compiler, and LLVM/Clang development packages.

```sh
git clone -b alpha-version https://github.com/haseeb-heaven/c-plus.git
cd c-plus
cmake -S . -B build
cmake --build build --target c+ -- -j4
./build/c+ examples/stdlibs/example_001_print_scan.cp -o /tmp/ex && /tmp/ex
```

### CLI

`c+` is a gcc-style compiler driver: flags and input files may appear in any
order.

| Command | Action |
|:--|:--|
| `./build/c+ file.cp -o app` | Compile and link |
| `./build/c+ file.cp` | Compile and link to `a.out` |
| `./build/c+ -c file.cp -o file.o` | Compile to an object file |
| `./build/c+ -fsyntax-only file.cp` | Check source without writing output |
| `./build/c+ --help` | Show every driver option |

## 🚀 C+ & Safe-C Examples

### Modern C+ CTL / STL ([`examples/stdlibs/`](examples/stdlibs/README.md))

Zero-heap containers (`array`, `vector`, `string`, `map`, `set`), `print`/`scan` I/O, `try`/`catch`, and deterministic RAII cleanup — no `std::`, no `malloc`/`free`:

```cp
#include "stdlib/ctl/array.hp"
#include "stdlib/ctl/vector.hp"
#include "stdlib/ctl/string.hp"
#include "stdlib/ctl/map.hp"

int main(int argc, char **argv) {
    (void)argv;
    array<int, 3, stack> arr = {10, 20, 30};
    println("Array: {}", arr);                 // Array: [10, 20, 30]

    vector<int, data_stack> nums;
    nums.push(1);
    nums.push(2);
    size_t len = nums.length();
    println("Vector: {} (len={})", nums, len);

    string<arena> name = "Hello";
    name.append(", C+!");
    println("Greeting: {}", name);

    map<int, int, arena> scores;
    scores.insert({1, 95});
    println("User 1 score: {}", scores.at(1));

    size_t idx = (size_t)argc + 9u;
    try {
        println("{}", arr.at(idx));
    } catch (Exception err) {
        println("Caught: {}", err.message);
    }
    return 0;
}
```

```sh
./build/c+ --no-werror examples/stdlibs/example_002_arrays.cp -o /tmp/ex && /tmp/ex
```

### Language tour: `class`, constructors & RAII `drop()` ([`example_011_language_tour.cp`](examples/stdlibs/example_011_language_tour.cp))

```cp
#include "stdlib/ctl/array.hp"

class Counter {
    int value;

    Counter(int start) { this->value = start; }
    void add(int amount) { this->value += amount; }
    int get(void) { return this->value; }
    void drop(void) { println("Counter drop value={}", this->value); }
};

int main(void) {
    Counter counter = Counter(10);
    counter.add(5);
    println("counter={}", counter.get());
    return 0;   /* Counter.drop() runs deterministically at scope exit */
}
```

```sh
./build/c+ examples/stdlibs/example_011_language_tour.cp -o /tmp/ex11 && /tmp/ex11
```

**Method bodies must name their own fields as `this->field`.** There is no
implicit member access: a bare `value` inside a method is an ordinary
identifier that resolves to file scope, so it is `error: use of undeclared
identifier 'value'` unless a global of that name exists — and if one does, the
bare name silently means the global, not the field. The rule keeps the C
lowering readable as well, since `class Counter` becomes `struct Counter` plus
free functions taking `self` (`int Counter_get(Counter *self)`), where the
member has to be reached through `self` anyway. It holds for class templates
too. See [#323](https://github.com/haseeb-heaven/c-plus/issues/323).

### Safe-C `_s` ([`examples/safelibs/`](examples/safelibs/README.md))

Drop-in bounds-checked and allocation-tracked C APIs (`stdlib/safe/`). Just include `"stdlib/safe/..."` — `c+` automatically links `libcplus_safecrt.a` and `libcplus_hardened.a` with no extra flags required:

```c
#include "stdlib/safe/safe_alloc.h"
#include "stdlib/safe/safe_string.h"
#include "stdlib/io.hp"

int main(void) {
    int *nums = (int *)calloc_s(4, sizeof(int));
    if (!nums) return 1;
    nums[0] = 42;

    char buf[32] = {0};
    strcpy_s(buf, sizeof(buf), "Hello");
    strcat_s(buf, sizeof(buf), ", SafeLibs!");
    println("buf='{}' count={} bytes={}", buf, ptr_count_s(nums), ptr_size_s(nums));

    free_s(nums);
    return 0;
}
```

```sh
./build/c+ examples/safelibs/example_001_alloc_s.cp -o /tmp/ex_s && /tmp/ex_s
```

### Nested owning CTL containers (`v0.3.1-alpha`)

Policy-backed STL/CTL containers support deep-cloned, RAII-released nested owning elements across `arena`, `stack`, and `data_stack` ([`tests/cplus_stl/examples/template_nested_owning.cp`](tests/cplus_stl/examples/template_nested_owning.cp)):

```cpp
#include "stdlib/ctl/ctl.hp"

int main(void) {
    vector<string<arena>, data_stack> labels;
    string<arena> s = "alpha";
    labels.push(s);

    vector<vector<int, stack>, arena> matrix;
    vector<int, stack> row;
    row.push(10);
    row.push(20);
    matrix.push(row);

    map<int, vector<int, stack>, arena> by_id;
    by_id.set(7, row);

    unordered_map<const char *, vector<int>, data_stack> by_name;
    vector<int> pair;
    pair.push(101);
    by_name.set("pair", pair);
    return 0;
}
```

See [examples/README.md](examples/README.md) for the full runnable list (`examples/stdlibs/`, `examples/safelibs/`, `examples/cplus_stl/`, `examples/modern_c_ports/`).

## 🎨 Apps and games

The apps and games that used to live here — the GUI apps (Nuklear, microui,
olive, stb demos, sokol demos, cedit, the DOOM/BLOOM port), the calculator and
media proofs, and the Pac-Man / Retro Maze 3D / Snake / Maze 3D / tic-tac-toe
games — now live in the C+ Apps & Games Showcase:
**[haseeb-heaven/awesome-c-plus](https://github.com/haseeb-heaven/awesome-c-plus)**.

This repository keeps the language examples: `examples/stdlibs/`,
`examples/safelibs/`, `examples/cplus_stl/`, `examples/modern_c_ports/` — see
[examples/README.md](examples/README.md).

## 🧰 Blood CLI ports

The six Blood CLI ports (`cawk`, `cjq`, `ctools`, `cgrep`, `cfd`, `cdu`) moved
to the showcase repository together with their sources, build scripts, tests,
differential checks, the benchmark harness and the measured comparisons against
the Blood binaries:
**[cli-devtools in awesome-c-plus](https://github.com/haseeb-heaven/awesome-c-plus/tree/develop/cli-devtools)**.

## 📊 Development status

- **Compile-time checks** — 🟡 implemented for a documented subset.
- **Runtime checks** — 🟡 UBSan plus C+ runtime checks.
- **RAII and managed memory** — 🟡 implemented with documented limits.
- **Standard / safer libraries** — 🟡 partial; expanding.
- **Strict safe mode** — 🚧 enforcement and coverage in progress.

> **Honest scope.** The standard library and hardened libc are **in progress**,
> not a complete ISO C replacement. Library checks **complement** compiler
> analysis; they do **not** make arbitrary raw pointers safe. C+ is an
> experimental C-compatible language, not a proof of full memory safety.
> Details and open work: [Issue #22](https://github.com/haseeb-heaven/c-plus/issues/22)
> and [PR #17](https://github.com/haseeb-heaven/c-plus/pull/17).

### Current work

- [Compiler development · Issue #21](https://github.com/haseeb-heaven/c-plus/issues/21) · [PR #16](https://github.com/haseeb-heaven/c-plus/pull/16)
- [Hardened library · Issue #22](https://github.com/haseeb-heaven/c-plus/issues/22) · [PR #17](https://github.com/haseeb-heaven/c-plus/pull/17)
- [Verification and release gate · Issue #23](https://github.com/haseeb-heaven/c-plus/issues/23)

## Compatibility and memory model

C source and the C ABI are unchanged (`sizeof`/`alignof` of C structs, unions
and raw pointers stay fixed). C++ syntax source (`std::vector<T, arena>`,
`std::map<K, V, arena>`, classes, constructors, `this->`) is supported, while the
C++ ABI is unconstrained for new C+ modern CTL libraries that use **zero dynamic heap**
and rely on Goose-style datastacks (`stdlib/datastack.hp`), arenas (`stdlib/arena.hp`),
and pools (`stdlib/mempool.hp`) — enforced with `stdlib/no_heap.hp` / `-DCPLUS_NO_HEAP`.
Existing C mode (`--strict` / `--legacy-c`) keeps standard C stdlibs working unchanged;
the modern C+ stdlibs and Safe-C `_s` wrappers are completely optional. Full policy:
[docs/SAFE_S_COMPATIBILITY_MATRIX.md](docs/SAFE_S_COMPATIBILITY_MATRIX.md) and [`SDK_README.md`](SDK_README.md).

## C+ CTL (heap-free C++-style containers)

Both C++-syntax (`std::vector<int, arena>`, `std::map<K, V, arena>`, `std::set`,
`std::string`) and Safe-C `_s` (`malloc_s`, `calloc_s`, `realloc_s`, `free_s`) are
packaged in the release SDK and verified by `tests/cplus_stl/run_all.sh` (`242/242`).
See [documentation](docs/README.md) and [`SDK_README.md`](SDK_README.md).

Nested owning wrappers (`vector<string>`, `vector<vector<T>>`,
`map<K, vector<T>>`) transfer ownership on every accessor: `get()`, `at()`,
`pop()`, `pop_front()` and `find()`/`values()` return deep clones owned by the
caller, and `drop()` releases them. Every live wrapper carries the internal
tag `0x43504C53`; a zero-initialised `{0}` wrapper is accepted, an unknown tag
is rejected before its `data` is read, and a live output wrapper is released
only after the replacement clone succeeds. The regression for this contract is
[`tests/cplus_stl/examples/template_issue272_output_tag.cp`](tests/cplus_stl/examples/template_issue272_output_tag.cp).

## ⚡ Benchmarks and proof (measured, this host)

All workloads are checksum-verified. Identical checksums across all builds guarantee no computation was eliminated.

### Cross-language benchmark — one row per language (macOS arm64, checksum-verified)

Identical integer-mix + 2-field struct loop anchored on the runtime argument count (`N = base + (argc - 1)` to prevent compile-time folding), 8B iterations per timed run so each timed run lasts 10.5–15.4 s on this host, 1 warmup + 5 timed runs median (interleaved rounds), measured 2026-12-24 on Apple Silicon arm64 (C+ 0.3.3-alpha, loaded host). Every build printed the same checksum: `3187699423751928313`. Each language uses its own optimised build:

| Language | Optimised build | Compile | 8B median (s) | ns/iter | Checksum verified |
|---|---|---:|---:|---:|---|
| C++ | `clang++ -std=c++20 -O2` | `0.154s` | `15.132s` | `1.891` | yes |
| Rust | `rustc -C opt-level=3` | `0.117s` | `15.393s` | `1.924` | yes |
| C | `/usr/bin/clang -O2` | `0.049s` | `12.498s` | `1.562` | yes |
| C+ | `c+ --release` (safe guards) | `0.304s` | `12.492s` | `1.561` | yes |
| C3 | `c3c compile -O3` | `0.978s` | `13.195s` | `1.649` | yes |
| Zig | `zig build-exe -O ReleaseFast` | `5.408s` | `13.367s` | `1.671` | yes |
| Go | `go build` | `2.031s` | `11.287s` | `1.411` | yes |
| Goose | `goose build -O2` | `0.090s` | `10.999s` | `1.375` | yes |
| Blood | `blood build --release --opt 3` | `0.356s` | `11.307s` | `1.413` | yes |

Compile time is the median of 3 builds (Go and Blood are clean builds, since both reuse compiler caches). Toolchain versions on this host: clang 23.1.8, Apple clang 21.0.0, rustc 1.100.1, c3c 0.8.7, Zig 0.17.1, Go 1.21.1, Goose v2026.4, Blood 0.0.20, C+ 0.3.3-alpha.

### C+ only — per-benchmark breakdown (macOS arm64)

Real end-to-end medians recorded on Apple Silicon arm64 (3 timed runs, host-local; `c+ safe` = runtime guards on, `c+ legacy` = `--legacy-c` without runtime guards, compared against `/usr/bin/clang -O2`). The original `run_bench.sh` and `run_modern_allocators.sh` harnesses were removed with the legacy applications in `a5cec626`; the Blood CLI benchmark harness moved to the showcase with the ports ([`benchmarks/cli-ports/`](https://github.com/haseeb-heaven/awesome-c-plus/tree/develop/benchmarks/cli-ports)):

| Benchmark | `c+ --release` (safe) | `c+ --release --legacy-c` | `clang -O2` | Safe vs C | Legacy vs C |
|---|---|---|---|---|---|
| `alloc_churn` | `0.2409s` | `0.1624s` | `0.0282s` | `8.55x` | `5.76x` |
| `bounds_sum` | `0.0732s` | `0.0301s` | `0.0299s` | `2.44x` | `1.01x` |
| `complex_workload` (scale=100) | `53.1718s` | `39.5518s` | `7.2780s` | `7.31x` | `5.43x` |
| `function_call` | `0.1209s` | `0.1224s` | `0.1194s` | `1.01x` | `1.03x` |
| `integer_compute` | `0.0960s` | `0.0944s` | `0.0945s` | `1.02x` | `1.00x` |
| `method_dispatch` | `0.1060s` | `0.0098s` | `0.0099s` | `10.68x` | `0.99x` |
| `parallel_scale` | `0.0160s` | `0.0175s` | `0.0152s` | `1.05x` | `1.15x` |
| `pointer_chase` | `0.1303s` | `0.0524s` | `0.0524s` | `2.48x` | `1.00x` |
| `raii_loop` | `0.0436s` | `0.0116s` | `0.0119s` | `3.66x` | `0.97x` |

## 🧪 Verify

```sh
./tests/run_tests.sh
```

Passing tests do not prove general memory safety. Review [docs/README.md](docs/README.md), [CHANGELOG.md](CHANGELOG.md), [docs/LIMITATIONS.md](docs/LIMITATIONS.md), and [CXX26_ROADMAP.md](CXX26_ROADMAP.md).

## Design provenance

C+ is a new language designed and handcrafted by me. It was **influenced by the [C3 language](https://github.com/c3lang/c3c) and the [Goose language](https://github.com/aardappel/goose)**:
- **[C3](https://github.com/c3lang/c3c)** — modern C-compatible syntax and diagnostic style.
- **[Goose](https://github.com/aardappel/goose)** (Apache-2.0) — scoped/arena ideas, safe-systems ergonomics, and the cross-language benchmark reference.

TrapC and Rust are referenced as safety models, not as code sources.

No source from those projects was copied unless vendored with its own license. This is not a claim of equivalence to any of them, nor of 100% memory safety.
Upstream licenses and vendored-library provenance: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and [docs/SAFE_CRT.md](docs/SAFE_CRT.md).

## 🤖 AI-assisted development

AI assistants were used in the implementation of this project. Heaven created the language design and vision, directed all technical decisions, and personally reviewed and tested the work. AI-assisted code remains subject to the same review, regression tests, and verification gates as hand-written code; no claim of autonomous correctness is made.

## 🤝 Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) and [LICENSE](LICENSE).
