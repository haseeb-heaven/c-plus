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

## 🧑‍💻 C+ from the browser and from code

Besides the `c+` command line there are two programmatic ways in. The [playground](https://haseeb-heaven.github.io/c-plus/playground/) runs a **real** compile in the browser — the C+ lowering frontend, Clang and wasm-ld are shipped as WebAssembly and driven by the page, so diagnostics, stdout and exit codes are genuine — and [docs/WEBASSEMBLY.md](docs/WEBASSEMBLY.md) documents that pipeline, which artefacts are rebuilt versus pinned, and what the browser target does not enforce. To call that compiler yourself instead of clicking Run, [docs/BROWSER-API.md](docs/BROWSER-API.md) is the browser API guide — `window.CPlusCompiler.run()`, its options and result fields, and how to tell a real compile from preview mode. There is also a versioned **HTTP API** in [`services/api/`](services/api/README.md) (`/v1/check`, `/v1/compile`, `/v1/run`, artifact download); [docs/API.md](docs/API.md) is its practical guide — every endpoint in one table, the compile options, the `PASS`/`FAIL`/`UNSUPPORTED`/`UNKNOWN` outcome vocabulary, how to start the service, and copy-pasteable `curl` commands for each endpoint including the error paths. The wire contract itself is [docs/api/openapi.yaml](docs/api/openapi.yaml).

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

## 🚀 C+ & Safe-C Examples

### Modern C+ CTL / STL (`examples/stdlibs/`)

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

### Language tour: `class`, constructors & RAII `drop()` (`examples/stdlibs/example_011_language_tour.cp`)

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

### Safe-C `_s` (`examples/safelibs/`)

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

### Goose-style modern string migration (issue #250)

[`examples/stdlib_migration/modern_string.cp`](examples/stdlib_migration/modern_string.cp)
uses the managed `string` / `string_view` API from `stdlib/string.hp` with the
thread data stack from `stdlib/datastack.hp` and the one-store RAII scope from
`stdlib/scoped_mem.hp`. Each round builds text through the scratch allocator,
hashes the live view, then drops the owner and rewinds the frame; no raw heap
call appears on the hot path and the gate builds with `-DCPLUS_NO_HEAP`.

```sh
CPLUS_BIN=build-alpha/c+ sh tests/stdlib_migration/run_modern_string.sh
# MODERN_STRING rounds=128 checksum=7039638585770518173 failures=0
# MODERN_STRING_TEST 3 3 0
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

See [examples/README.md](examples/README.md) for the full runnable list (`examples/stdlibs/`, `examples/safelibs/`, `examples/cplus_stl/`, `examples/apps/`, `examples/games/`, `examples/stb_demos/`, `examples/sokol_demos/`, `examples/modern_c_ports/`).

## 🎨 GUI apps, graphics demos, games & 3D demos

All screenshots below are real framebuffer captures — not CLI transcripts — linked directly to prebuilt C libraries with unchanged C `sizeof`/`alignof`.

### GUI apps — real libraries, real C ABI

| Nuklear GUI (SDL3) | microui calculator & notes (SDL3) | Olive 2D software renderer (SDL3) |
| :---: | :---: | :---: |
| ![Nuklear GUI](examples/nuklear_gui/screenshots/nuklear_gui.png) | ![microui calculator and notes](examples/microui/screenshots/microui.png) | ![Olive UI](examples/modern_c_ports/olive_demo/screenshots/olive_sdl_view.png) |
| [Nuklear](examples/nuklear_gui/README.md) — `sh examples/nuklear_gui/run.sh` (`NUKLEAR_GUI_TEST 7 7 0`) | [microui](examples/microui/README.md) — `sh examples/microui/run.sh` (`MICROUI_TEST 6 6 0`) | [Olive](examples/modern_c_ports/olive_demo/README.md) — `sh examples/modern_c_ports/olive_demo/run_sdl.sh` (`OLIVE_SDL_TEST 6 6 0`) |

### sokol 2D & 3D demos (`examples/sokol_demos/`)

Converted from [floooh/sokol-samples](https://github.com/floooh/sokol-samples) (MIT) and compiled with Modern C+:

| sokol Triangle (2D) | sokol Spinning Cube (3D) |
| :---: | :---: |
| ![sokol triangle demo](examples/sokol_demos/screenshots/sokol_triangle.png) | ![sokol 3D cube demo](examples/sokol_demos/screenshots/sokol_cube.png) |

```sh
sh examples/sokol_demos/run.sh              # both demos, proof mode
sh examples/sokol_demos/run.sh cube         # spinning 3D cube
SOKOL_PROOF= sh examples/sokol_demos/run.sh cube   # interactive window
```

### stb image & text demos (`examples/stb_demos/`)

Built on [nothings/stb](https://github.com/nothings/stb) single-file C libraries wrapped by `stdlib/image.hp` and `stdlib/text.hp`:

| `stb_truetype` poster | `stb_image` plasma | `stb_image` box blur |
| :---: | :---: | :---: |
| ![stb truetype poster](examples/stb_demos/screenshots/stb_text_poster.png) | ![stb image plasma](examples/stb_demos/screenshots/stb_image_plasma.png) | ![stb image blurred](examples/stb_demos/screenshots/stb_image_blurred.png) |

```sh
sh examples/stb_demos/run.sh                # text_poster + image_lab
sh examples/stb_demos/run.sh text_poster    # single demo
```

### Olive 2D extra software-renderer demos (`examples/modern_c_ports/olive_demo/`)

| Still frame | Lines & shapes | Bitmap font | Gradient squish |
| :---: | :---: | :---: | :---: |
| ![Olive still frame](examples/modern_c_ports/olive_demo/screenshots/frame.png) | ![Olive lines demo](examples/modern_c_ports/olive_demo/screenshots/lines.png) | ![Olive text demo](examples/modern_c_ports/olive_demo/screenshots/text.png) | ![Olive squish demo](examples/modern_c_ports/olive_demo/screenshots/squish.png) |

```sh
sh examples/modern_c_ports/olive_demo/run.sh           # OLIVE_DEMO PASS
sh examples/modern_c_ports/olive_demo/run_examples.sh  # OLIVE_EXAMPLES 12 12 0
```

### Games — single-file C games in Modern C+ (`examples/games/`)

| Game | Origin | Backend | Type | Run |
| --- | --- | --- | --- | --- |
| [**Retro Maze 3D**](examples/games/retro_maze_3d/README.md) | [raysan5/raylib-games](https://github.com/raysan5/raylib-games) (zlib) | raylib | First-person 3D maze game | `sh examples/games/run.sh retro_maze_3d` |
| [**Pac-Man**](examples/games/pacman/README.md) | [floooh/pacman.c](https://github.com/floooh/pacman.c) (MIT) | sokol | Classic 2D arcade game | `sh examples/games/run.sh pacman` |

Both compile with zero C+ diagnostics in default (Modern C+) mode — not `--legacy-c`.

### Proof-backed apps (`examples/apps/`)

Ten self-contained targets built with `build/c+` that emit machine-readable proof lines (`sh examples/apps/build.sh && sh examples/apps/run.sh`):

| App | Kind | C+ libraries exercised |
| --- | --- | --- |
| `calculator_cli`, `calculator_tui`, `calculator_gui` | CLI / TUI / Nuklear GUI | `stdlib/io.hp`, `stdlib/string.hp`, `stdlib/gui.hp` (Nuklear), `stdlib/audio.hp`, `stdlib/gfx_sdl3.hp` |
| `tic_tac_toe_cli`, `snake_gui`, `maze3d_gui` | CLI / 2D SDL3 / 3D raylib games | `stdlib/gfx_sdl3.hp` (SDL3), `stdlib/input.hp`, `stdlib/audio.hp`, raylib |
| `image_proof`, `text_proof`, `audio_proof`, `video_proof` | Media proofs | `stdlib/image.hp` (stb_image), `stdlib/text.hp` (stb_truetype), `stdlib/audio.hp` (miniaudio), `stdlib/video.hp` (FFmpeg) |

### Previous raylib 2D & 3D demos (archived in git history)

The earlier `examples/raylib_demos/` suite was removed from `alpha-version` in commit `50901f55` in favor of the single-file [`retro_maze_3d`](examples/games/retro_maze_3d/README.md) and [`sokol_demos`](examples/sokol_demos/README.md) above. The captured screenshots from the previous README are preserved in git history at commit [`373ba896`](https://github.com/haseeb-heaven/c-plus/tree/373ba89613a32f5432b6d1fe65c22cf8e1b62758/examples/raylib_demos):

| `minecraft3d` (GPU voxel world) | `cube3d` (GPU 3D cube) | `craft` |
| :---: | :---: | :---: |
| ![minecraft3d archived screenshot](https://raw.githubusercontent.com/haseeb-heaven/c-plus/373ba89613a32f5432b6d1fe65c22cf8e1b62758/examples/raylib_demos/screenshots/minecraft3d.png) | ![cube3d archived screenshot](https://raw.githubusercontent.com/haseeb-heaven/c-plus/373ba89613a32f5432b6d1fe65c22cf8e1b62758/examples/raylib_demos/screenshots/cube3d.png) | ![craft archived screenshot](https://raw.githubusercontent.com/haseeb-heaven/c-plus/373ba89613a32f5432b6d1fe65c22cf8e1b62758/examples/raylib_demos/screenshots/craft.png) |

| `shapes2d` | `text2d` |
| :---: | :---: |
| ![shapes2d archived screenshot](https://raw.githubusercontent.com/haseeb-heaven/c-plus/373ba89613a32f5432b6d1fe65c22cf8e1b62758/examples/raylib_demos/screenshots/shapes2d.png) | ![text2d archived screenshot](https://raw.githubusercontent.com/haseeb-heaven/c-plus/373ba89613a32f5432b6d1fe65c22cf8e1b62758/examples/raylib_demos/screenshots/text2d.png) |

## 📚 Examples index

| Directory | Contents |
| --- | --- |
| [`examples/stdlibs/`](examples/stdlibs/README.md) | 11 Modern C+ stdlib examples (`print`/`println`/`scan`, `array`, `vector`, `string`, `deque`, `list`, `stack`, `queue`, `map`, `set`, `try`/`catch`, RAII, file I/O, language tour) |
| [`examples/safelibs/`](examples/safelibs/README.md) | 6 Safe-C `_s` examples (`calloc_s`, `memcpy_s`, `strcpy_s`, `snprintf_s`, `fopen_s`, hardened drop-in) |
| [`examples/cplus_stl/`](examples/cplus_stl/README.md) | Full CTL container showcase + allocator matrix (`arena`, `pool`, `data_stack`) |
| [`examples/stdlib_migration/`](examples/stdlib_migration/) | Goose-style modern string migration ([`modern_string.cp`](examples/stdlib_migration/modern_string.cp)) |
| [`examples/apps/`](examples/apps/README.md) | 10 proof-backed CLI, TUI, GUI, 2D/3D game, and media apps |
| [`examples/games/`](examples/games/README.md) | Single-file games: [Retro Maze 3D](examples/games/retro_maze_3d/README.md) and [Pac-Man](examples/games/pacman/README.md) |
| [`examples/nuklear_gui/`](examples/nuklear_gui/README.md) | Real Nuklear immediate-mode GUI with SDL3 backend |
| [`examples/microui/`](examples/microui/README.md) | Real microui calculator + notes GUI with SDL3 backend |
| [`examples/sokol_demos/`](examples/sokol_demos/README.md) | sokol 2D triangle and 3D spinning cube demos |
| [`examples/stb_demos/`](examples/stb_demos/README.md) | `stb_truetype` poster and `stb_image` plasma/blur demos |
| [`examples/modern_c_ports/`](examples/modern_c_ports/README.md) | 30 standalone C11 sample ports + [olive.c 2D software renderer](examples/modern_c_ports/olive_demo/README.md) |
| [`examples/README.md`](examples/README.md) | Complete index (`python3 examples/generate_index.py` → `examples/index.html`) |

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
[migration overview](examples/stdlib_migration/), call-by-call choices in the
[compatibility matrix](docs/SAFE_S_COMPATIBILITY_MATRIX.md), and verification in
the [ABI gate](docs/abi/STRICT_C_ABI_BOUNDARY.md) / `tests/compiler/abi_gate/run.sh`.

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
#include "stdlib/safe/safe_c.h"

int *item = (int *)malloc_s(sizeof(int));

free_s(item);
*item = 3;   /* [CPLUS-LIFETIME] use-after-free refused */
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
- **Fast where it counts:** measured datastack bump allocation `22 ns/op` vs checked heap `75 ns/op` (and `49 ns/op` vs `19.43 ns/op` raw in small hardened-allocator loops). Guards have a cost (`--release --sanitize=none` opts out); see [Benchmarks](#-benchmarks-and-proof-measured-this-host).

## Comparison: C+ vs C3, Fil-C, Zig

| Aspect | C+ | C3 | Fil-C | Zig |
|---|---|---|---|---|
| Runtime safety | guards + live table, no GC | opt-in bounds/checks | invisible capabilities (side tables) + GC | optional safety checks (disablable) |
| Compile-time | proven diagnostics, STRICT gate | contracts, contracts in types | LLVM-based static checks | comptime, compile-time evaluation |
| RAII | deterministic `class` + `drop()` | `defer`, scoped | GC-managed | `defer`/`errdefer` (manual) |
| Speed (this host, 200M heavy) | 1.200 ns/iter (`c+ --release --sanitize=none`) | 1.215 ns/iter (`c3c -O3`) | NOT_TESTED | 1.216 ns/iter (`ReleaseFast`) |
| Safety model | heap-free datastacks + guards | modern C-like, contracts | capability pointers, unchanged `sizeof(T*)` | manual ownership + optional checks |
| C source preserved | yes (`.cp`, `LEGACY` keeps bytes) | no (new syntax) | yes (compiles C) | no (new syntax) |
| C ABI preserved | yes (`sizeof`/`alignof` fixed) | C interop only | yes (8-byte pointers) | C interop only |
| Parameters/generics | `Vec(T)`/`Slice(T)` + C wrappers | generics | C macros | `comptime` generics |

Fil-C is Linux-only / absent on this macOS host, so its speed is `NOT_TESTED` - never fabricated.
Full cross-language & runtime tables below.

## 🚀 Quick start

**Requirements:** CMake, a C++20 compiler, and LLVM/Clang development packages.

```sh
git clone -b alpha-version https://github.com/haseeb-heaven/c-plus.git
cd c-plus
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

## 🧰 Blood CLI ports (C+ vs Blood)

C+ ports of the Blood CLI tools (`bawk`, `bjq`, `blood-tools`, and pending
`bgrep`/`bfd`/`bdu` in PR #375) live under [`cli/`](cli/README.md). Measured on
macOS arm64 (Apple M2, 8 GiB) with `benchmarks/cli/measure.py --repeats 11`,
2026-12-24:

| Tool | C+ binary bytes | Blood binary bytes | C+ median ms | Blood median ms | Time ratio (C+/Blood) |
|---|---:|---:|---:|---:|---:|
| bawk | 291,256 | 1,332,672 | 54.32 | 14.40 | 3.77× slower |
| bjq | 291,064 | 3,020,928 | 40.06 | 23.50 | 1.70× slower |
| blood-tools | 273,424 | 369,648 | 3.30 | 42.26 | 0.08× (12.8× faster) |
| bgrep | pending | 4,004,480 | — | 8.26 | — |
| bfd | pending | 1,599,088 | — | 4.04 | — |
| bdu | pending | 1,351,088 | — | 3.73 | — |

**Caveat:** the workloads run in milliseconds, so process startup and dynamic
loading dominate each timing. The C+ binaries are 1.4–10.4× smaller than the
Blood releases. See [`cli/README.md`](cli/README.md) for build commands, exact
measurement commands and the committed Blood baseline.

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

### Production readiness: Alpha (`v0.3.3-alpha`) — evaluate before production

C+ 0.3.3-alpha is an active alpha compiler and SDK release (evaluate carefully before production use; full ISO C replacement is intentionally out of scope — see [limitations](docs/LIMITATIONS.md)).

What is built and verified on `alpha-version`:
- **Compiler & core safety**: `tests/run_tests.sh` (`296 passed, 0 failed`), `tests/core/run.sh` (`163 passed, 0 failed`), `tests/libc/run_libc_tests.sh` (`118 passed, 0 failed`), `tests/crt/unit/run_unit_tests.sh` (`106 passed, 0 failed`), `tests/abi/run_abi_layouts.sh` (`70/70 layouts match`).
- **Heap-free CTL & C++ syntax**: `tests/cplus_stl/run_all.sh` (`214 passed, 0 failed` across all 10 gates including `cpp_compat` 57/57, `abi_compat` 31/31, `no_heap` 55/55), `tests/stdlib/run_deep_tests.sh` (`87 passed, 0 failed`), `tests/memory_model/run.sh` (`MEMORY_MODEL_TEST 3 3 0`).
- **Real GPU graphics games & GUIs**: `NUKLEAR_GUI_TEST 7 7 0`, `MICROUI_TEST 6 6 0`, `OLIVE_SDL_TEST 6 6 0`, `examples/games/pacman`, `examples/games/retro_maze_3d`, `examples/sokol_demos`, `examples/stb_demos`.
- **Optional stdlibs guarantee**: Traditional C programs using standard libc (`<stdio.h>`, `<stdlib.h>`) keep unmodified C source and C ABI; Safe-C `_s` (`stdlib/safe/`) and heap-free CTL (`third_party/ctl/`, `stdlib/*.hp`) are opt-in.

### Current work

- [Compiler development · Issue #21](https://github.com/haseeb-heaven/c-plus/issues/21) · [PR #16](https://github.com/haseeb-heaven/c-plus/pull/16)
- [Hardened library · Issue #22](https://github.com/haseeb-heaven/c-plus/issues/22) · [PR #17](https://github.com/haseeb-heaven/c-plus/pull/17)
- [Verification and release gate · Issue #23](https://github.com/haseeb-heaven/c-plus/issues/23)

## Advanced types (issue #251)

The ABI-safe subset of fixed-width and arbitrary-width integers, checked arithmetic,
geometry/color types, result/variant wrappers and SoA is supported without altering
standard C struct layouts.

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

All workloads are checksum-verified (`c+ safe` = runtime guards on, `c+ legacy` = `--legacy-c` without runtime guards, compared against `/usr/bin/clang -O2`). Identical checksums across all builds guarantee no computation was eliminated.

### Measured benchmarks (`v0.3.1-alpha`, macOS arm64)

Real end-to-end medians measured on Apple Silicon arm64 with `run_bench.sh` (`CPLUS_BENCH_RUNS=3`) and `run_modern_allocators.sh`:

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

Allocator microbenchmark (`run_modern_allocators.sh`, 7 runs after warmup):
- `BENCH_MEDIAN heap=1155000 arena=11216000 scratch=1031000 (ns/2000 rounds)` (`scratch=1.12x` vs `heap`)

Container comparison (`tests/stdlib/bench_compare.sh` workloads, `checksum=20000120000`):
- `plain_safe`: `vector=4.945 ms`, `string=1.740 ms` | `cplus_safe`: `vector=15.872 ms`, `string=23.802 ms`
- `plain_fast`: `vector=0.844 ms`, `string=1.391 ms` | `cplus_fast`: `vector=1.528 ms`, `string=3.264 ms`

### Cross-language benchmark matrix (macOS arm64, checksum-verified)

Identical integer-mix + 2-field struct loop anchored on runtime `argc` (`N = base + (argc - 1)` to prevent compile-time folding), 1 warmup + 5 timed runs median (checksum `16776346274400` at 2M; `1677765674676096` at 200M):

| Language / Mode | Compile (200M) | 2M median | 200M heavy median | 200M ns/iter | Checksum verified |
|---|---:|---:|---:|---:|---|
| C++ (`clang++ -std=c++20 -O2`) | `0.351s` | `0.002471s` | `0.124594s` | `0.623` | yes |
| Rust (`rustc -C opt-level=3`) | `0.111s` | `0.002189s` | `0.126158s` | `0.631` | yes |
| C (`/usr/bin/clang -O2`) | `0.054s` | `0.004207s` | `0.237110s` | `1.186` | yes |
| C+ (`--release --sanitize=none`) | `0.115s` | `0.004014s` | `0.239915s` | `1.200` | yes |
| C+ (`--release --legacy-c --sanitize=none`) | `0.083s` | `0.002772s` | `0.240214s` | `1.201` | yes |
| C+ (`--release` safe guards) | `0.288s` | `0.002760s` | `0.240465s` | `1.202` | yes |
| C3 (`c3c -O3`) | `0.844s` | `0.004187s` | `0.242978s` | `1.215` | yes |
| Zig (`zig -O ReleaseFast`) | `4.283s` | `0.002736s` | `0.243235s` | `1.216` | yes |
| Go (`go build`) | `0.127s` | `0.002710s` | `0.246528s` | `1.233` | yes |
| Zig (`zig -O ReleaseSafe`) | `6.124s` | `0.004373s` | `0.246672s` | `1.233` | yes |
| Goose (`goose build -O2`) | `0.097s` | `0.003907s` | `0.247499s` | `1.237` | yes |
| C3 (`c3c -O1` safe) | `0.515s` | `0.002509s` | `0.265369s` | `1.327` | yes |
| Fil-C | — | `NOT_TESTED` | `NOT_TESTED` | `NOT_TESTED` | Linux-only (absent) |

Paired C+ vs Rust (`cplus_vs_rust/run_benchmark.py`, 5 samples after warmup, identical stdout):

| Workload | `c+ --release --sanitize=none` | `rustc -O` | Ratio (`C+ / Rust`) | Peak RSS (`C+` / `Rust`) |
|---|---:|---:|---:|---|
| `bounds_sum` | `0.1768s` | `0.0062s` | `28.46x` | `1680 / 1840 KiB` |
| `call_chain` | `0.1876s` | `0.1934s` | `0.97x` | `1648 / 1824 KiB` |
| `lcg` | `0.1884s` | `0.1900s` | `0.99x` | `1648 / 1840 KiB` |
| `struct_sum` | `0.0355s` | `0.0165s` | `2.15x` | `1680 / 1840 KiB` |

### Hardened allocator (`allocator_bench`)

Measured with `allocator_bench --runs 11 --warmup 2 --seed 314159265` (200k ops; 4k large):

| Workload | Raw libc (`ns/op`) | Tracked (`ns/op`) | Query (`ns/op`) |
|---|---:|---:|---:|
| `alloc` | 5.19 | 859.44 | 843.72 |
| `free` | 7.44 | 1009.29 | 1010.35 |
| `realloc` | 52.45 | 65.66 | 84.96 |
| `small` | 19.43 | 49.16 | 63.61 |
| `large` | 103.75 | 127.00 | 142.50 |
| `grow` | 490.09 | 513.45 | 527.91 |

### Complex 6-phase workload & scoped datastack (macOS arm64, `CPLUS_BENCH_RUNS=3` median)

Measured with `CPLUS_BENCH_SCALE=5 CPLUS_BENCH_RUNS=3 python3 run_complex_bench.py` (all 6 phase checksums verified identical across all three builds):

| Phase | `c+ safe` (ns) | `c+ legacy` (ns) | `clang -O2` (ns) |
|---|---:|---:|---:|
| `matrix` | 2,598,049,000 | 1,927,280,000 | 376,250,000 |
| `hash` | 520,000 | 498,000 | 98,000 |
| `sort` | 102,000 | 92,000 | 81,000 |
| `arena` | 29,688,000 | 21,680,000 | 6,150,000 |
| `primes` | 61,000 | 66,000 | 62,000 |
| `bubble` | 915,000 | 684,000 | 109,000 |
| **TOTAL** | **2,629,956,000** | **1,950,537,000** | **382,771,000** |

Datastack bump (`scoped_bump/run.sh`, `BENCH_SCOPED 4 4 0`): **22 ns/op** vs checked heap **75 ns/op**, one-store scope release (`73,000 ns`).

### Evidence gates (`v0.3.0-alpha`)

- Compiler tests: `202 passed, 0 failed`; Core safety: `163 passed, 0 failed`.
- C runtime / libc: `118 passed, 0 failed` (`run_libc_tests.sh`); CRT unit: `106 passed, 0 failed`; ABI layout parity: `70/70`; deep stdlib: `87 passed, 0 failed`.
- Heap-free CTL & C++ syntax: `214 passed, 0 failed` (`CPLUS_STL_ALL 214 214 0`, `MEMORY_MODEL_TEST 3 3 0`).
- Samples & syntax examples: `CPLUS_SAMPLES 40 40 0`, all `tests/cplus_syntax/run*.sh` suites pass (`100%`).
- Real GPU 3D games & GUIs (historical baseline at `v0.3.0-alpha`): `DOOM3D 10 10 0`, `DOOM_PICO_CPLUS 12 12 0`, `MINECRAFT3D 12 12 0`, `CRAFT_CPLUS 10 10 0`, `RAYLIB_DEMOS 12 12 0`, `NUKLEAR_GUI_TEST 7 7 0`, `MICROUI_TEST 6 6 0`, `PORTS_MODERN_C 32 32 0`.

## 🧪 Verify

```sh
./tests/run_tests.sh
./apps/legacy_demos/run_demos.sh
sh examples/games/run.sh retro_maze_3d
sh examples/games/run.sh pacman
sh examples/sokol_demos/run.sh
sh examples/stb_demos/run.sh
```

Passing tests do not prove general memory safety. Review [docs/README.md](docs/README.md), [CHANGELOG.md](CHANGELOG.md), [docs/LIMITATIONS.md](docs/LIMITATIONS.md), and [CXX26_ROADMAP.md](CXX26_ROADMAP.md).

## 🤖 AI-assisted development

AI assistants were used in the implementation of this project. Heaven created the language design and vision, directed all technical decisions, and personally reviewed and tested the work. AI-assisted code remains subject to the same review, regression tests, and verification gates as hand-written code; no claim of autonomous correctness is made.

## 🤝 Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) and [LICENSE](LICENSE).

## Design provenance

C+ is a new language designed and handcrafted by me. It was **influenced by [Fil-C](https://github.com/pizlonator/fil-c), the [C3 language](https://github.com/c3lang/c3c), and the [Goose language](https://github.com/aardappel/goose)**:
- **[Fil-C](https://github.com/pizlonator/fil-c)** — out-of-band pointer validity with an unchanged C pointer ABI.
- **[C3](https://github.com/c3lang/c3c)** — modern C-compatible syntax and diagnostic style.
- **[Goose](https://github.com/aardappel/goose)** (Apache-2.0) — scoped/arena ideas, safe-systems ergonomics, and the cross-language benchmark reference.

TrapC and Rust are referenced as safety models, not as code sources.

No source from those projects was copied unless vendored with its own license. This is not a claim of equivalence to any of them, nor of 100% memory safety.
Upstream licenses and vendored-library provenance: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) and [docs/SAFE_CRT.md](docs/SAFE_CRT.md).
