# C+ Examples

Every example here builds with the C+ compiler (`build/c+`) and is written in
Modern C+ (default/Safe mode) unless its own README says otherwise.

An interactive index of every example is generated into
[`index.html`](index.html) from the sources:

```sh
python3 examples/generate_index.py
```

The click-to-play [gallery](https://haseeb-heaven.github.io/awesome-c-plus/showcase/)
lists the showcase projects and these examples with whether they run in the
browser (WASM) or natively, a screenshot where the app has a window, and the
exact run command. All suites are verified end to end by `sh tests/examples/run_all.sh`.

> User `.cp` files only need `#include "stdlib/..."` - you do **not** need
> `#include "cplus/cplus.h"`.

---

## 1. Language and standard library

### [`safelibs/`](safelibs/README.md) - Safe C (`stdlib/safe/`)

Hardened C11 Annex K / Safe-C APIs.

| File | Topic |
|---|---|
| `example_001_alloc_s.cp` | `calloc_s`, `realloc_s`, `free_s`, live size queries |
| `example_002_memory_s.cp` | `memcpy_s`, `memset_s`, `memmove_s` |
| `example_003_string_s.cp` | `strcpy_s`, `strcat_s`, `strnlen_s` |
| `example_004_format_s.cp` | `snprintf_s`, `sprintf_s`, `printf_s` |
| `example_005_file_io_s.cp` | `fopen_s`, `fwrite_s`, `fgets_s`, `fclose_s` |
| `example_006_safe_c_dropin.cp` | Drop-in hardened `malloc`, `memset`, `strcpy`, `free` |

### [`stdlibs/`](stdlibs/README.md) - Modern C+ standard library (`stdlib/`)

| File | Topic |
|---|---|
| `example_001_print_scan.cp` | `print`, `println`, `scan`, `read_int`, `read_line` |
| `example_002_arrays.cp` | `array<T, N, stack>`, `.at()`, `println("{}", arr)` |
| `example_003_vectors.cp` | `vector<T, data_stack>`, `.push()`, `.pop()` |
| `example_004_strings.cp` | `string<arena>`, `.append()`, `.length()` |
| `example_005_deque_list.cp` | `deque<T, arena>` and `list<T, pool>` |
| `example_006_stack_queue.cp` | `stack<T, data_stack>` and `queue<T, data_stack>` |
| `example_007_maps_sets.cp` | `map`, `set`, `unordered_map` |
| `example_008_try_catch.cp` | `try` / `catch (Exception err)` on out-of-bounds `.at()` |
| `example_009_raii_scope.cp` | Deterministic scope-exit RAII cleanup |
| `example_010_text_io_files.cp` | `file` I/O, `string` trim/remove/replace/split, `strtol`/`strtod` |
| `example_011_language_tour.cp` | `class`, constructor, `this->`, `drop()`, `struct`, `enum`, `switch`, loops, `try`/`catch` |

### [`cplus_stl/`](cplus_stl/README.md) - C+ STL containers

Container examples over this repository's `stdlib/ctl/` templates:
sequences (`array`, `vector`, `deque`, `list`, `forward_list`, `bit_vector`,
`inplace_vector`, `inplace_harden`), associative containers (`map`, `set`,
`multiset`, `unordered_map`, `unordered_set`, flat and btree variants,
swiss map), adaptors (`stack`, `queue`, `priority_queue`, hive), strings and
views (`string`, `string_arena`, `string_methods`, `span`, `string_view`,
`string_span_borrow`, `string_view_methods`), plus a `matrix/` example and
[`MEMORY_POLICIES.md`](cplus_stl/MEMORY_POLICIES.md) with the
`memory_allocators_crud.cp` walkthrough of `arena` / `pool` / `datastack`.

### [`stdlib_migration/`](stdlib_migration)

| File | Topic |
|---|---|
| `modern_string.cp` | Issue #250: allocator-aware `string` / `string_view` on the scoped data stack, with an FNV-1a checksum proof |

## 2. Apps and GUIs

### [`apps/`](apps/README.md) - apps

Ten targets that print a machine-readable proof line (GUI apps also write a
screenshot). Build with `sh examples/apps/build.sh [target]`.

| App | Kind |
|---|---|
| `calculator_cli`, `calculator_tui`, `calculator_gui` | CLI / TUI / Nuklear GUI calculator |
| `tic_tac_toe_cli`, `snake_gui`, `maze3d_gui` | CLI game, 2D SDL3 game, 3D raylib game |
| `image_proof`, `text_proof`, `audio_proof`, `video_proof` | stb_image, stb_truetype, miniaudio, FFmpeg |

### [`microui/`](microui/README.md) - real microui GUI

`calculator.cp` and `microui_app.cp` on the vendored microui library with an
SDL3 renderer; screenshots in `microui/screenshots/`.

### [`nuklear_gui/`](nuklear_gui/README.md) - real Nuklear GUI

`nuklear_gui.cp` with the official SDL3 renderer backend; screenshot in
`nuklear_gui/screenshots/`.

## 3. Games

### [`games/`](games/README.md) - single-file C games

| Game | Origin | Backend |
|---|---|---|
| `pacman/pacman.cp` | [floooh/pacman.c](https://github.com/floooh/pacman.c) (MIT) | sokol |
| `retro_maze_3d/retro_maze_3d.cp` | [raysan5/raylib-games](https://github.com/raysan5/raylib-games) (zlib) | raylib |

```sh
sh examples/games/run.sh pacman
sh examples/games/run.sh retro_maze_3d
```

## 4. Library apps

### [`stb_demos/`](stb_demos/README.md) - stb image and text apps

| File | stb libraries | Screenshot |
|---|---|---|
| `text_poster.cp` | stb_truetype, stb_image_write | `screenshots/stb_text_poster.png` |
| `image_lab.cp` | stb_image, stb_image_write | `screenshots/stb_image_plasma.png`, `screenshots/stb_image_blurred.png` |

### [`sokol_demos/`](sokol_demos/README.md) - sokol 2D and 3D apps

| File | Sample | Screenshot |
|---|---|---|
| `triangle.cp` | `sokol-samples/glfw/triangle-glfw.c` | `screenshots/sokol_triangle.png` |
| `cube.cp` | `sokol-samples/glfw/cube-glfw.c` | `screenshots/sokol_cube.png` |

### [`modern_c_ports/`](modern_c_ports/README.md) - standalone C ports

Thirty self-contained C11 programs reimplementing the workloads of the
inspiration language's numbered samples (`tour`, `memory`, `strings`,
`errors`, `shapes`, `functions`, `sieve`, `sorting`, `sudoku`, `maze`,
`huffman`, `linked_list`, `bst`, `word_freq`, `records`, `life`, ...), plus
[`olive_demo/`](modern_c_ports/olive_demo/README.md), the olive.c 2D software
renderer with SDL screenshots.

## 5. Tooling

| File | Purpose |
|---|---|
| `generate_index.py` | Scans `examples/` and rewrites `index.html` |
| `index.html` | Generated interactive index of every example |
