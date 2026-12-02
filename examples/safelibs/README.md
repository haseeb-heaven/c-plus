# SafeLibs Examples (`stdlib/safe/`)

Drop-in bounds-checked and allocation-tracked C11 Annex K / Safe-C (`*_s`) examples.
SafeLibs (`*_s` functions like `calloc_s`, `strcpy_s`, `strcat_s`, `free_s`, `cplus_safe_ptr_size`) live in `libcplus_safecrt.a` and `libcplus_hardened.a`, so link `-Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened` when compiling.

| File | Header | What it covers |
|---|---|---|
| `example_001_alloc_s.cp` | `stdlib/safe/safe_alloc.h` | `malloc_s`, `calloc_s`, `realloc_s`, `free_s`, `cplus_safe_ptr_size` |
| `example_002_memory_s.cp` | `stdlib/safe/safe_memory.h` | `memcpy_s`, `memset_s`, `memmove_s` |
| `example_003_string_s.cp` | `stdlib/safe/safe_string.h` | `strcpy_s`, `strcat_s`, `strnlen_s` |
| `example_004_format_s.cp` | `stdlib/safe/safe_format.h` | `snprintf_s`, `sprintf_s`, `printf_s` |
| `example_005_file_io_s.cp` | `stdlib/safe/safe_io.h` | `fopen_s`, `fwrite_s`, `fgets_s`, `fclose_s` |
| `example_006_safe_c_dropin.cp` | `stdlib/safe/safe_c.h` | Hardened drop-in `malloc`, `memset`, `strcpy`, `free` |

## Build & Run

```sh
./build/c+ examples/safelibs/example_001_alloc_s.cp -I. -Lbuild/safe -lcplus_safecrt -Lbuild/libc -lcplus_hardened -o /tmp/ex && /tmp/ex
```
