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

| Pillar | Delivered today | Evidence in this repo | Honest limit |
| --- | --- | --- | --- |
| 🔒 **Memory safety** | Compile-time lifetime/ownership, bounds, nullability and `[CPLUS-RACE]` lock checks; runtime bounds, double-free and invalid-release guards; `--strict` fails closed on unverifiable pointer effects. | `tests/compiler/ownership_lifetime/run_suite.py` (82/82 case-mode checks across DEFAULT/STRICT/LEGACY), `tests/compiler/data_race/run_suite.py` (7 unsafe rejected, 8 safe controls accepted in STRICT), `tests/compiler/nonnull/run.sh`, `tests/compiler/runtime_memory_safety/run_suite.py` (28 cases × 2 modes), [Limitations §7](docs/LIMITATIONS.md#7-language-and-safety-limits-condensed). | Not general memory safety. Plain `T*` has no generation tag (a stale cross-TU handle after allocator address reuse is UNSUPPORTED-BY-DESIGN), there is no borrow checker or typed lifetimes, escapes through memory (`slot[0] = &local`) are accepted, conditional leaks are advisory notes, races through a global pointer are not diagnosed, and the hosted WASM API runs lowering guards without the native ownership analysis (`memory_safety_checked: false`). |
| ⚡ **Performance** | Native code through Clang/LLVM: at parity with C on the 8B loop (1.561 vs 1.562 ns/iter), and 1.01–1.05x C on `function_call`, `integer_compute` and `parallel_scale`. | [Cross-language and per-benchmark tables](#-benchmarks-and-proof-measured-this-host); CLI ports measured by the checked-in `benchmarks/cli/` harness (`app/tests/bench_results.md`). | Safe guards cost 2.4–10.7x on `bounds_sum`, `pointer_chase`, `raii_loop`, `complex_workload`, `alloc_churn` and `method_dispatch`. `--legacy-c` / `--sanitize=none` opt out of the guards and are unsafe (legacy remains 5.4–5.8x on `alloc_churn` and `complex_workload`). Numbers are host-specific records, not a portability claim. |
| 🚀 **Fast compilation** | One lowering pass plus one host clang invocation: 0.304 s for the 8B benchmark program, versus 0.049 s plain C, 0.154 s C++ and 0.117 s Rust on the same host. | Compile column of the [cross-language table](#cross-language-benchmark--one-row-per-language-macos-arm64-checksum-verified); six CLI ports build with [`app/build.sh`](app/build.sh). | About 6x clang's compile time for plain C because the driver lowers C+ and then invokes clang; there is no incremental compilation or object cache, so every invocation re-lowers the translation unit and recompiles. No portfolio-wide build-time table is recorded in the repository. |
| ✍️ **Easy syntax** | C syntax plus `class` with constructor and RAII `drop()`, generic containers with allocation policies, CTL `scan`/`getline` into managed strings, and `defer`. | [`example_011_language_tour.cp`](examples/stdlibs/example_011_language_tour.cp), [`example_002_arrays.cp`](examples/stdlibs/example_002_arrays.cp), [`template_vector.cp`](tests/cplus_stl/examples/template_vector.cp) (`tests/cplus_stl/run_all.sh`, 242/242), [`ctl_string_input.cp`](tests/cases/ctl_string_input.cp), [`ctl_defer_lifo.cp`](tests/spec_conformance/sections/s05-control-flow/pass/ctl_defer_lifo.cp). | Method bodies must spell `this->field` ([#323](https://github.com/haseeb-heaven/c-plus/issues/323)); exceptions are `setjmp`/`longjmp` and do not run destructors during propagation; CTL policy tags (`arena`, `stack`, `data_stack`) must match where the container lives. |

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

See [examples/README.md](examples/README.md) for the full runnable list (`examples/stdlibs/`, `examples/safelibs/`, `examples/cplus_stl/`, `examples/apps/`, `examples/games/`, `examples/stb_demos/`, `examples/sokol_demos/`, `examples/modern_c_ports/`).

## 🎨 Apps and games

Every entry below builds and runs end to end on this host. All screenshots are captured from real runs of the app's own script — actual framebuffer or window output — and committed under each app's `screenshots/` folder. The libraries underneath are prebuilt C libraries with unchanged C `sizeof`/`alignof`.

### GUI apps — real libraries, real C ABI

- **Nuklear GUI (SDL3)** — ![Nuklear GUI](examples/nuklear_gui/screenshots/nuklear_gui.png) code: [nuklear_gui.cp](examples/nuklear_gui/nuklear_gui.cp) · [README](examples/nuklear_gui/README.md) · run: `sh examples/nuklear_gui/run.sh` (`NUKLEAR_GUI_TEST 8 8 0`)
- **microui calculator & notes (SDL3)** — ![microui calculator and notes](examples/microui/screenshots/microui.png) code: [microui_app.cp](examples/microui/microui_app.cp), [calculator.cp](examples/microui/calculator.cp) · [README](examples/microui/README.md) · run: `sh examples/microui/run.sh` (`MICROUI_TEST 6 6 0`)
- **Olive 2D software renderer (SDL3)** — ![Olive UI](examples/modern_c_ports/olive_demo/screenshots/olive_sdl_view.png) code: [olive_sdl_demo.cp](examples/modern_c_ports/olive_demo/olive_sdl_demo.cp), [olive.c](examples/modern_c_ports/olive_demo/olive.c) · [README](examples/modern_c_ports/olive_demo/README.md) · run: `sh examples/modern_c_ports/olive_demo/run_sdl.sh` (`OLIVE_SDL_TEST 6 6 0`)

### Apps (`examples/apps/`)

Ten self-contained apps built with `build/c+`. Build and run every one with `sh examples/apps/build.sh && sh examples/apps/run.sh` (`PROOF_SUMMARY pass=10 fail=0`):

- **Calculator** — CLI, ANSI TUI and Nuklear GUI — ![Nuklear calculator](examples/apps/calculator/screenshots/calculator_gui.png) code: [calculator_cli.cp](examples/apps/calculator/calculator_cli.cp), [calculator_tui.cp](examples/apps/calculator/calculator_tui.cp), [calculator_gui.cp](examples/apps/calculator/calculator_gui.cp), [calculator_engine.hp](examples/apps/calculator/calculator_engine.hp)
- **Tic-tac-toe** — CLI game — `TIC_TAC_TOE moves= 5  winner= 1` — code: [tic_tac_toe_cli.cp](examples/apps/games/tic_tac_toe_cli.cp)
- **Snake** — SDL3 2D game with audio — ![Snake](examples/apps/games/screenshots/snake_gui.png) code: [snake_gui.cp](examples/apps/games/snake_gui.cp)
- **Maze 3D** — raylib 3D game — ![Maze 3D](examples/apps/games/screenshots/maze3d_gui.png) code: [maze3d_gui.cp](examples/apps/games/maze3d_gui.cp)
- **Media apps** — image round-trip (stb_image), TrueType text (stb_truetype), WAV synthesis (miniaudio), MP4 encode/decode (FFmpeg) — ![TrueType text](examples/apps/media/screenshots/text_proof.png) ![image round-trip](examples/apps/media/screenshots/image_proof.png) code: [image_proof.cp](examples/apps/media/image_proof.cp), [text_proof.cp](examples/apps/media/text_proof.cp), [audio_proof.cp](examples/apps/media/audio_proof.cp), [video_proof.cp](examples/apps/media/video_proof.cp)
- [examples/apps README](examples/apps/README.md)

### Games (`examples/games/`)

- **[Retro Maze 3D](examples/games/retro_maze_3d/README.md)** — first-person 3D maze game, backend raylib, origin [raysan5/raylib-games](https://github.com/raysan5/raylib-games) (zlib) — ![Retro Maze 3D](examples/games/retro_maze_3d/screenshots/retro_maze_3d.gif) code: [retro_maze_3d.cp](examples/games/retro_maze_3d/retro_maze_3d.cp) · run: `sh examples/games/run.sh retro_maze_3d`
- **[Pac-Man](examples/games/pacman/README.md)** — classic 2D arcade game, backend sokol, origin [floooh/pacman.c](https://github.com/floooh/pacman.c) (MIT) — ![Pac-Man](examples/games/pacman/screenshots/pacman.gif) code: [pacman.cp](examples/games/pacman/pacman.cp) · run: `sh examples/games/run.sh pacman`

Both compile with zero C+ diagnostics in default (Modern C+) mode — not `--legacy-c`. `sh examples/games/verify.sh` builds and checks both end to end (`GAMES_TEST 9 9 0`).

### App ports (`app/`)

- **[DOOM (shareware, episode 1)](app/doom/README.md)** — playable 3D game, Modern C+ port of [BLOOM](https://github.com/R44VC0RP/bloom) (GPL-2.0), SDL3 host — ![DOOM gameplay](app/doom/screenshots/gameplay.gif) ![DOOM combat](app/doom/screenshots/combat.png) ![DOOM frame](app/doom/screenshots/doom.png) code: [doom.cp](app/doom/doom.cp), [doom_engine.cp](app/doom/doom_engine.cp), [doom_engine.h](app/doom/doom_engine.h) · [README](app/doom/README.md) · run: `sh app/build.sh && sh app/doom/run.sh` · proof: `sh app/doom/proof.sh` (`DOOM_CPLUS_TEST cases=15 pass=15 fail=0`). Needs the user-supplied shareware `doom1.wad` at `app/doom/doom1.wad` or via `DOOM_WAD`; it is **not** in the repository (gitignored) and the game/proof skip cleanly without it.
- **[cedit](app/cedit/README.md)** — Markdown editor (SDL3): source/split/preview modes, live Markdown highlighting, literal find & replace, heading outline, dark/light themes, slash commands, HTML export — ![cedit split view](app/cedit/screenshots/split.png) ![cedit preview](app/cedit/screenshots/preview.png) ![cedit demo](app/cedit/screenshots/demo.gif) code: [cedit.cp](app/cedit/cedit.cp), [cedit_md.hp](app/cedit/cedit_md.hp), [cedit_hl.hp](app/cedit/cedit_hl.hp), [cedit_text.hp](app/cedit/cedit_text.hp) · [README](app/cedit/README.md) · run: `sh app/build.sh && sh app/cedit/run.sh demo.md` · proof: `sh app/cedit/tests/run_tests.sh` (`CEDIT_CORE_TESTS passed=83 failed=0`, `CEDIT_TESTS passed=38 failed=0`, `CEDIT_PROOF ok=1`). Not yet implemented: WYSIWYG editing, regex find & replace, Mermaid/math rendering, inline images and a folder sidebar/file browser.

### sokol 2D & 3D apps (`examples/sokol_demos/`)

Converted from [floooh/sokol-samples](https://github.com/floooh/sokol-samples) (MIT) and compiled with Modern C+:

- **sokol Triangle (2D)** — ![sokol triangle](examples/sokol_demos/screenshots/sokol_triangle.png) code: [triangle.cp](examples/sokol_demos/triangle.cp)
- **sokol Spinning Cube (3D)** — ![sokol 3D cube](examples/sokol_demos/screenshots/sokol_cube.png) code: [cube.cp](examples/sokol_demos/cube.cp)
- [sokol_demos README](examples/sokol_demos/README.md)

```sh
sh examples/sokol_demos/run.sh              # both apps, proof mode
sh examples/sokol_demos/run.sh cube         # spinning 3D cube
SOKOL_PROOF= sh examples/sokol_demos/run.sh cube   # interactive window
```

### stb image & text apps (`examples/stb_demos/`)

Built on [nothings/stb](https://github.com/nothings/stb) single-file C libraries wrapped by `stdlib/image.hp` and `stdlib/text.hp`:

- **`stb_truetype` poster** — ![stb truetype poster](examples/stb_demos/screenshots/stb_text_poster.png)
- **`stb_image` plasma** — ![stb image plasma](examples/stb_demos/screenshots/stb_image_plasma.png)
- **`stb_image` box blur** — ![stb image blurred](examples/stb_demos/screenshots/stb_image_blurred.png)
- Code: [image_lab.cp](examples/stb_demos/image_lab.cp) · [README](examples/stb_demos/README.md)

```sh
sh examples/stb_demos/run.sh                # text_poster + image_lab
sh examples/stb_demos/run.sh text_poster    # single app
```

### Olive 2D software-renderer apps (`examples/modern_c_ports/olive_demo/`)

- **Still frame** — ![Olive still frame](examples/modern_c_ports/olive_demo/screenshots/frame.png)
- **Lines & shapes** — ![Olive lines](examples/modern_c_ports/olive_demo/screenshots/lines.png)
- **Bitmap font** — ![Olive text](examples/modern_c_ports/olive_demo/screenshots/text.png)
- **Gradient squish** — ![Olive squish](examples/modern_c_ports/olive_demo/screenshots/squish.png)
- Code: [olive.c](examples/modern_c_ports/olive_demo/olive.c), [triangle_demo.cp](examples/modern_c_ports/olive_demo/triangle_demo.cp) · [examples](examples/modern_c_ports/olive_demo/examples) · [README](examples/modern_c_ports/olive_demo/README.md)

```sh
sh examples/modern_c_ports/olive_demo/run.sh           # OLIVE_DEMO PASS
sh examples/modern_c_ports/olive_demo/run_examples.sh  # OLIVE_EXAMPLES 12 12 0
```

### Previous raylib suite (archived in git history)

The earlier `examples/raylib_demos/` suite was removed from `alpha-version` in commit `50901f55` in favor of the single-file [`retro_maze_3d`](examples/games/retro_maze_3d/README.md) and [`sokol_demos`](examples/sokol_demos/README.md) above. The captured screenshots from the previous README are preserved in git history at commit [`373ba896`](https://github.com/haseeb-heaven/c-plus/tree/373ba89613a32f5432b6d1fe65c22cf8e1b62758/examples/raylib_demos).

## ▶️ Click-to-play gallery

Every runnable app, game and library example in the repository is listed in the [**gallery**](website/demos/index.html) (`website/demos/` — served under `/demos/` on the site). Each entry has a one-line description, a link to its source, and the exact command to run it.

- **Runs in browser** — the stdlib, SafeLibs, C+ STL and terminal tic-tac-toe entries open in the WASM playground and execute in the browser.
- **Runs locally** — games ([Pac-Man](examples/games/pacman/README.md), [Retro Maze 3D](examples/games/retro_maze_3d/README.md)), [Olive 2D](examples/modern_c_ports/olive_demo/README.md), Nuklear/microui, sokol, stb and the media apps need SDL3, raylib, sokol or FFmpeg (or a window), so they show a real screenshot and the local command instead of a dead Play button.

Every entry is built and executed end to end by `sh tests/examples/run_all.sh` (wired into `.github/workflows/examples.yml`, `EXAMPLES_ALL 13 13 0 0`), and the gallery itself is tested by `node website/tests/demos.test.mjs`.

## 📚 Examples index

The full index of every runnable example is [`examples/README.md`](examples/README.md) (interactive gallery: [`examples/index.html`](examples/index.html), regenerated by `python3 examples/generate_index.py`). The click-to-play gallery with in-browser vs local-only badges is at [`website/demos/`](website/demos/index.html).

- [`examples/stdlibs/`](examples/stdlibs/README.md) — 11 Modern C+ stdlib examples: [print/scan](examples/stdlibs/example_001_print_scan.cp), [arrays](examples/stdlibs/example_002_arrays.cp), [vectors](examples/stdlibs/example_003_vectors.cp), [strings](examples/stdlibs/example_004_strings.cp), [deque/list](examples/stdlibs/example_005_deque_list.cp), [stack/queue](examples/stdlibs/example_006_stack_queue.cp), [maps/sets](examples/stdlibs/example_007_maps_sets.cp), [try/catch](examples/stdlibs/example_008_try_catch.cp), [RAII](examples/stdlibs/example_009_raii_scope.cp), [text I/O](examples/stdlibs/example_010_text_io_files.cp), [language tour](examples/stdlibs/example_011_language_tour.cp)
- [`examples/safelibs/`](examples/safelibs/README.md) — 6 Safe-C `_s` examples: [alloc](examples/safelibs/example_001_alloc_s.cp), [memory](examples/safelibs/example_002_memory_s.cp), [strings](examples/safelibs/example_003_string_s.cp), [format](examples/safelibs/example_004_format_s.cp), [file I/O](examples/safelibs/example_005_file_io_s.cp), [drop-in](examples/safelibs/example_006_safe_c_dropin.cp)
- [`examples/cplus_stl/`](examples/cplus_stl/README.md) — full CTL container showcase and allocator policies (`arena`, `pool`, `data_stack`)
- [`examples/stdlib_migration/`](examples/stdlib_migration/) — [modern_string.cp](examples/stdlib_migration/modern_string.cp): `string`/`string_view` with a data stack and one-store RAII scope
- [`examples/apps/`](examples/apps/README.md) — 10 CLI, TUI, GUI, 2D/3D game and media apps (links above)
- [`examples/games/`](examples/games/README.md) — [retro_maze_3d.cp](examples/games/retro_maze_3d/retro_maze_3d.cp), [pacman.cp](examples/games/pacman/pacman.cp)
- [`examples/nuklear_gui/`](examples/nuklear_gui/README.md) — [nuklear_gui.cp](examples/nuklear_gui/nuklear_gui.cp)
- [`examples/microui/`](examples/microui/README.md) — [microui_app.cp](examples/microui/microui_app.cp), [calculator.cp](examples/microui/calculator.cp)
- [`examples/sokol_demos/`](examples/sokol_demos/README.md) — [triangle.cp](examples/sokol_demos/triangle.cp), [cube.cp](examples/sokol_demos/cube.cp)
- [`examples/stb_demos/`](examples/stb_demos/README.md) — [image_lab.cp](examples/stb_demos/image_lab.cp)
- [`examples/modern_c_ports/`](examples/modern_c_ports/README.md) — 30 standalone C11 sample ports and the [olive.c 2D software renderer](examples/modern_c_ports/olive_demo/README.md)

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
- Data-race and lock-discipline checks promoted to errors in `--strict` (`[CPLUS-RACE]`, `[CPLUS-BORROW]`, `[CPLUS-FFI]`): shared-global writes from a thread entry, one object passed to two threads, a stack borrow passed to a thread, an unbalanced unlock, and inconsistent lock order. These are shape-based checks, not a happens-before analysis — see [data-races.md](docs/spec/models/data-races.md).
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

- **CHECKED `_s`** — plain C wrappers under `stdlib/safe/`; checked heap, capacity proven at each call; exported C ABI and legacy symbols unchanged. Use when hardening existing C source, public C boundaries or precompiled C libraries you cannot rewrite.
- **MODERN Goose-style C+** — `.hp` modules with RAII `drop()`, datastack/arena allocation, one-store release and stable handles. Use when writing new C+ source where you own the call sites and want no per-object malloc on the hot path.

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

- `values[20]` on `int values[4]` — caught at compile time — `[CPLUS-BOUNDS]` error, no binary.
- `message[0xFFFFF]` on a string literal — caught at compile time — bounds error (proven extent).
- `item` used after `cplus_free(item)` — caught at compile and run time — `[CPLUS-FREE]` refusal, trap 104.
- datastack frame overflow — caught at run time — chained block, never overflows.
- view after arena reset — caught at run time — stale token fails `stdlib_view_validate`.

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

## 🧰 Blood CLI ports (C+ vs Blood)

All six Blood CLI tools are ported to C+ under [`app/`](app/README.md) under C+
names — `cawk` (bawk), `cjq` (bjq), `ctools` (blood-tools), `cgrep` (bgrep),
`cfd` (bfd), and `cdu` (bdu) — each with its own tests and differential checks
against the Blood binaries. Build all six with `sh app/build.sh` and run the
suites with `sh app/tests/run_all.sh`; details are in
[`app/README.md`](app/README.md).

Measured 2026-12-24 on macOS arm64 (Apple M2, 8 GiB) with
`benchmarks/cli/measure.py --repeats 5 --min-seconds 10`, so every timed sample
lasts at least 10 s and each run is digest-verified. The host was shared with
other workloads during the run (load average 12-30), so treat the ratios, not
the absolute seconds, as the signal:

| Port | Blood reference | C+ binary bytes | Blood binary bytes | C+ median s | Blood median s | Time ratio (C+/Blood) |
|---|---|---:|---:|---:|---:|---:|
| cawk | bawk 0.1.3 | 291,528 | 1,332,672 | 0.0356 | 0.0212 | 1.68x slower |
| cjq | bjq 0.1.2 | 291,160 | 3,020,928 | 0.0520 | 0.0350 | 1.49x slower |
| ctools | blood-tools 0.2.1 | 273,528 | 369,648 | 0.0068 | 0.0380 | 0.18x (5.6x faster) |
| cgrep | bgrep 0.1.9 | 129,144 | 4,004,480 | 0.0329 | 0.0190 | 1.73x slower |
| cfd | bfd 0.1.5 | 110,048 | 1,599,088 | 0.0126 | 0.0089 | 1.42x slower |
| cdu | bdu 0.1.3 | 126,480 | 1,351,088 | 0.0087 | 0.0086 | 1.01x (parity) |

The cgrep/cfd/cdu differential is a digest match on the benchmark workload
(1/1, exit 0) rather than a case-by-case script. The C+ binaries are 1.4-36x
smaller than the Blood releases. See [`app/README.md`](app/README.md) for build
commands, exact measurement commands and the before/after profile notes.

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

Real end-to-end medians recorded on Apple Silicon arm64 (3 timed runs, host-local; `c+ safe` = runtime guards on, `c+ legacy` = `--legacy-c` without runtime guards, compared against `/usr/bin/clang -O2`). The original `run_bench.sh` and `run_modern_allocators.sh` harnesses were removed with the legacy applications in `a5cec626`; the checked-in, rerunnable benchmark harness in this repository is [`benchmarks/cli/`](benchmarks/cli/README.md):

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
sh examples/games/run.sh retro_maze_3d
sh examples/games/run.sh pacman
sh examples/sokol_demos/run.sh
sh examples/stb_demos/run.sh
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
