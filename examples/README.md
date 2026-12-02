# C+ Examples

All examples are organized into two clear categories:

1. **`safelibs/`** — Hardened C11 Annex K / Safe C APIs (`malloc_s`, `calloc_s`, `realloc_s`, `free_s`, `memcpy_s`, `strcpy_s`, `snprintf_s`, `sscanf_s`, `printf_s`).
2. **`stdlibs/`** — Modern C+ zero-heap standard library (`array`, `vector`, `string`, `map`, `set`, `io`, `try`/`catch`, deterministic RAII).

> Note: User `.cp` files only need `#include "stdlib/..."` headers — you do **not** need `#include "cplus/cplus.h"`.

---

## 1. `safelibs/` — Safe C (`stdlib/safe/`)

Drop-in bounds-checked and allocation-tracked C functions (`*_s`).

| File | What it demonstrates | Build & Run |
|---|---|---|
| `safelibs/alloc_s.cp` | `calloc_s`, `realloc_s`, `free_s`, live size queries | `./build/c+ examples/safelibs/alloc_s.cp -I. -Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened -o /tmp/alloc_s && /tmp/alloc_s` |
| `safelibs/memory_s.cp` | `memcpy_s`, `memset_s`, `memmove_s` | `./build/c+ examples/safelibs/memory_s.cp -I. -Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened -o /tmp/memory_s && /tmp/memory_s` |
| `safelibs/string_s.cp` | `strcpy_s`, `strcat_s`, `strnlen_s` | `./build/c+ examples/safelibs/string_s.cp -I. -Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened -o /tmp/string_s && /tmp/string_s` |
| `safelibs/io_format_s.cp` | `snprintf_s`, `sscanf_s`, `printf_s` | `./build/c+ examples/safelibs/io_format_s.cp -I. -Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened -o /tmp/io_format_s && /tmp/io_format_s` |

---

## 2. `stdlibs/` — Modern C+ Standard Library (`stdlib/`)

Zero-heap containers, I/O, exceptions, and deterministic RAII.

| File | What it demonstrates | Build & Run |
|---|---|---|
| `stdlibs/arrays.cp` | `array<T, N, stack>`, `.at()`, `print("{}", arr)` | `./build/c+ --no-werror examples/stdlibs/arrays.cp -o /tmp/arrays && /tmp/arrays` |
| `stdlibs/vectors.cp` | `vector<T, data_stack>`, `.push()`, `print("{}", vec)` | `./build/c+ examples/stdlibs/vectors.cp -o /tmp/vectors && /tmp/vectors` |
| `stdlibs/strings.cp` | `string<arena>`, `.append()`, `.length()` | `./build/c+ examples/stdlibs/strings.cp -o /tmp/strings && /tmp/strings` |
| `stdlibs/maps_sets.cp` | `map<K, V, arena>` and `set<T, arena>` | `./build/c+ examples/stdlibs/maps_sets.cp -o /tmp/maps_sets && /tmp/maps_sets` |
| `stdlibs/io_print_scan.cp` | `stdlib/io.hp`: `print`, `println`, `scan`, `read_line` | `./build/c+ examples/stdlibs/io_print_scan.cp -o /tmp/io_print_scan && printf "42\nhello\n" \| /tmp/io_print_scan` |
| `stdlibs/try_catch.cp` | `try` / `catch (Exception err)` on out-of-bounds `.at()` | `./build/c+ --no-werror examples/stdlibs/try_catch.cp -o /tmp/try_catch && /tmp/try_catch` |
| `stdlibs/raii_scope.cp` | Deterministic scope-exit RAII cleanup | `./build/c+ examples/stdlibs/raii_scope.cp -o /tmp/raii_scope && /tmp/raii_scope` |

---

## GUI & Game Demos (E2E)

`raylib_demos/`, `nuklear_gui/`, `microui/`, and `modern_c_ports/` are kept for `tools/run_all_os_e2e.sh`.
