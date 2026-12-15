# C+ Examples

All examples are organized into two clear folders, each with its own `README.md`:

1. **[`safelibs/`](safelibs/README.md)** — Hardened C11 Annex K / Safe-C (`*_s`) APIs (`malloc_s`, `calloc_s`, `realloc_s`, `free_s`, `memcpy_s`, `strcpy_s`, `snprintf_s`, `fopen_s`, `fgets_s`, `safe_c.h`).
2. **[`stdlibs/`](stdlibs/README.md)** — Modern C+ zero-heap standard library (`print`/`println`/`scan`/`read_*`, `array`, `vector`, `string`, `deque`, `list`, `stack`, `queue`, `map`, `set`, `try`/`catch`, deterministic RAII).

> User `.cp` files only need `#include "stdlib/..."` — you do **not** need `#include "cplus/cplus.h"`.

---

## 1. [`safelibs/`](safelibs/README.md) — Safe C (`stdlib/safe/`)

| File | Topic |
|---|---|
| `safelibs/example_001_alloc_s.cp` | `calloc_s`, `realloc_s`, `free_s`, live size queries |
| `safelibs/example_002_memory_s.cp` | `memcpy_s`, `memset_s`, `memmove_s` |
| `safelibs/example_003_string_s.cp` | `strcpy_s`, `strcat_s`, `strnlen_s` |
| `safelibs/example_004_format_s.cp` | `snprintf_s`, `sprintf_s`, `printf_s` |
| `safelibs/example_005_file_io_s.cp` | `fopen_s`, `fwrite_s`, `fgets_s`, `fclose_s` |
| `safelibs/example_006_safe_c_dropin.cp` | Drop-in hardened `malloc`, `memset`, `strcpy`, `free` |

## 2. [`stdlibs/`](stdlibs/README.md) — Modern C+ Standard Library (`stdlib/`)

| File | Topic |
|---|---|
| `stdlibs/example_001_print_scan.cp` | `print`, `println`, `scan`, `read_int`, `read_line` |
| `stdlibs/example_002_arrays.cp` | `array<T, N, stack>`, `.at()`, `println("{}", arr)` |
| `stdlibs/example_003_vectors.cp` | `vector<T, data_stack>`, `.push()`, `.pop()` |
| `stdlibs/example_004_strings.cp` | `string<arena>`, `.append()`, `.length()` |
| `stdlibs/example_005_deque_list.cp` | `deque<T, arena>` and `list<T, pool>` |
| `stdlibs/example_006_stack_queue.cp` | `stack<T, data_stack>` and `queue<T, data_stack>` |
| `stdlibs/example_007_maps_sets.cp` | `map`, `set`, `unordered_map` |
| `stdlibs/example_008_try_catch.cp` | `try` / `catch (Exception err)` on out-of-bounds `.at()` |
| `stdlibs/example_009_raii_scope.cp` | Deterministic scope-exit RAII cleanup |
| `stdlibs/example_010_text_io_files.cp` | `print`, `println`, `scan`, `read_int`, `read_line`, `file` read/write, `string` trim/remove/replace/split, `strtol`/`strtod` |
| `stdlibs/example_011_language_tour.cp` | `class`, constructor, `this->`, `drop()`, `struct`, `enum`, `switch`, loops, `try`/`catch` |

---

## GUI & Game Demos (E2E)

`nuklear_gui/`, `microui/`, and `modern_c_ports/` are kept for `tools/run_all_os_e2e.sh`.
`examples/games/` holds the single-file C games (Pac-Man).
