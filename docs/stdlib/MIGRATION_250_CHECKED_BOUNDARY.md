# Issue #250 part E - the CHECKED `_s` library family boundary

**Scope.** The checked SafeCRT/libc surface exposed by
`runtime/include/cplus/` and `stdlib/safe/` at branch `task_mig_e`. This is
a source-verified inventory: every symbol below was read from a header, and the
counts are re-checked by `tests/stdlib_migration/run_checked_crt.sh`. It is
descriptive, not a safety certificate.

## 1. Boundary at a glance

| Surface | Location | Public `cplus_*_s` declarations | What it actually is |
|---|---|---:|---|
| C+ runtime header | `runtime/include/cplus/cplus.h` | **0** | C-only ABI between generated code and the runtime: `cplus_check_bounds`, `cplus_check_nonnull`, `cplus_check_ptr_formation`, `cplus_fatal`, `cplus_alloc`, `cplus_zalloc`, `cplus_realloc`, `cplus_zero`, managed-memory and thread/thread-local primitives. No Annex-K-style entry point. |
| Vendored logger header | `runtime/include/cplus/clog.h` | **0** | Contains one call to the *host* `localtime_s` (line 437), not a `cplus_` symbol and not a declaration in this repository. |
| Checked SafeCRT | `stdlib/safe/safe_memory.h`, `safe_string.h`, `safe_format.h`, `safe_io.h` | **28** | Explicit-capacity `_s` adapters with a defined result domain. |
| Checked upstream | `libc/install-include/cplus_safecrt_upstream.h`, reached through `stdlib/safe/safe_c.h:68` | **2** | `cplus_sc_upstream_memrchr_s`, `cplus_sc_upstream_bsearch_s`; implemented in `build/libc/libcplus_hardened.a`, **not** in `libcplus_safecrt.a`. |
| Extended siblings | same `stdlib/safe/` headers | **18** | `_s_auto` / `_s_checked` variants with a standard-C argument list; counted separately below. |

**Total strict public `cplus_*_s` entries: 30 (28 + 2).** Extended siblings:
18 (8 `_s_auto`, 10 `_s_checked`). Excluded from both counts: exported but
undeclared backend symbols `cplus_sc_memcpy_s`, `cplus_sc_strcpy_s`, …,
`cplus_sc_abort_handler_s` (safeclib prefixing in `scripts/build_safecrt.sh`),
`cplus_v_memccpy_s` / `cplus_v_memchr_s` (vendor archive), and the unprefixed
macros in `safe_c.h` / `safe_memory.h` / `safe_string.h` / `safe_format.h` /
`safe_io.h` (`memcpy_s`, `strcpy_s`, `printf_s`, …). Those macros add no C
symbol and are disabled by defining `CPLUS_SAFE_NO_UNPREFIXED_MACROS`.

The runtime layer and the checked layer are complementary, not interchangeable:
the compiler emits calls into `runtime/include/cplus/cplus.h` for bounds,
null and arithmetic checks; library callers who want explicit capacities use
`stdlib/safe/`. Moving a `_s` declaration into the runtime header would
change the stable ABI surface and is out of scope for issue #250 part E.

## 2. Strict inventory (names ending exactly in `_s`)

Signatures are reproduced from the headers; `errno_t` is `int` and
`rsize_t` is `size_t` (`safe_memory.h:9,17`; `safe_string.h:9,17`).

### 2.1 Memory — `stdlib/safe/safe_memory.h`

| Symbol | Line | Signature | Checked property / result |
|---|---:|---|---|
| `cplus_memcpy_s` | 54 | `errno_t (void *dest, rsize_t dmax, const void *src, rsize_t smax)` | null/zero/max, overlap, destination capacity; `errno_t` |
| `cplus_memmove_s` | 55 | `errno_t (void *dest, rsize_t dmax, const void *src, rsize_t smax)` | same, overlap permitted; `errno_t` |
| `cplus_memset_s` | 56 | `errno_t (void *dest, rsize_t dmax, int value, rsize_t n)` | bounded fill; `errno_t` |
| `cplus_memcmp_s` | 57 | `errno_t (const void *dest, rsize_t dmax, const void *src, rsize_t smax, int *diff)` | ordering via `*diff`; `errno_t` only for violations |
| `cplus_memzero_s` | 58 | `errno_t (void *dest, rsize_t dmax)` | bounded zero; a zero `dmax` is a **defined 401 refusal**, not success |

### 2.2 Strings — `stdlib/safe/safe_string.h`

| Symbol | Line | Signature | Checked property |
|---|---:|---|---|
| `cplus_strcpy_s` | 48 | `errno_t (char *dest, rsize_t dmax, const char *src)` | bounded copy, termination |
| `cplus_strncpy_s` | 49 | `errno_t (char *dest, rsize_t dmax, const char *src, rsize_t slen)` | bounded partial copy |
| `cplus_strcat_s` | 50 | `errno_t (char *dest, rsize_t dmax, const char *src)` | bounded append |
| `cplus_strncat_s` | 51 | `errno_t (char *dest, rsize_t dmax, const char *src, rsize_t slen)` | bounded partial append |
| `cplus_strcmp_s` | 52 | `errno_t (const char *dest, rsize_t dmax, const char *src, int *indicator)` | bounded compare, ordering via `*indicator` |
| `cplus_strnlen_s` | 53 | `rsize_t (const char *str, rsize_t smax)` | count in `[0, smax]`; never scans past `smax` |
| `cplus_strtok_s` | 54 | `char * (char *dest, rsize_t *dmax, const char *delim, char **ptr)` | bounded tokenisation with caller context |
| `cplus_strerror_s` | 55 | `errno_t (char *dest, rsize_t dmax, int errnum)` | bounded message copy |

### 2.3 Formatting — `stdlib/safe/safe_format.h`

| Symbol | Line | Signature | Checked property |
|---|---:|---|---|
| `cplus_snprintf_s` | 70 | `int (char *dest, size_t dmax, const char *fmt, ...)` | literal format; no `%n`/`$`; destination capacity; would-be length or `< 0` |
| `cplus_vsnprintf_s` | 71 | `int (char *dest, size_t dmax, const char *fmt, va_list ap)` | same, `va_list` form |
| `cplus_printf_s` | 72 | `int (const char *fmt, ...)` | literal format, no `%n`/`$`; count or `< 0` |
| `cplus_fprintf_s` | 73 | `int (FILE *stream, const char *fmt, ...)` | same with a stream |
| `cplus_scanf_s` | 74 | `int (const char *fmt, ...)` | width required for `%s`/`%[`; no `%m`/`%n`; scan count or `< 0` |
| `cplus_fscanf_s` | 75 | `int (FILE *stream, const char *fmt, ...)` | same scan checks with a stream |
| `cplus_sscanf_s` | 76 | `int (const char *str, const char *fmt, ...)` | same scan checks with a source string |
| `cplus_sprintf_s` | 77 | `int (char *dest, size_t dmax, const char *fmt, ...)` | destination `dmax` checked |
| `cplus_vsprintf_s` | 78 | `int (char *dest, size_t dmax, const char *fmt, va_list ap)` | same, `va_list` form |

### 2.4 Stream I/O — `stdlib/safe/safe_io.h`

| Symbol | Line | Signature / result |
|---|---:|---|
| `cplus_fopen_s` | 10 | `FILE * (const char *name, const char *mode)`; registers the stream |
| `cplus_fclose_s` | 11 | `int (FILE *)`; `0` on close, `EOF` on null/double close |
| `cplus_fread_s` | 14 | `size_t (void *buf, size_t bmax, size_t size, size_t count, FILE *)`; clamps `count` |
| `cplus_fwrite_s` | 15 | `size_t (const void *buf, size_t bmax, size_t size, size_t count, FILE *)` |
| `cplus_fgets_s` | 28 | `char * (char *buf, size_t bmax, int n, FILE *)` |
| `cplus_getenv_s` | 32 | `int (size_t *len, char *value, size_t valuesz, const char *name)`; `CPLUS_SAFE_*` codes |

### 2.5 Upstream namespaced entries — `libc/install-include/cplus_safecrt_upstream.h`

| Symbol | Line | Signature / result |
|---|---:|---|
| `cplus_sc_upstream_memrchr_s` | 46 | `int (const void *dest, size_t dmax, int ch, void **resultp)`; `CPLUS_SC_UPSTREAM_EOK` 0, `ESNOTFND` 409, constraint codes 400/401/403 |
| `cplus_sc_upstream_bsearch_s` | 37 | `void * (const void *key, const void *base, size_t nmemb, size_t size, int (*compar)(const void *, const void *, void *), void *context)`; match or `NULL` with `errno` |

## 3. Extended siblings (`_s_auto` / `_s_checked`)

These keep the ordinary C parameter list; capacity is supplied out-of-band by
`__builtin_object_size` (`CPLUS_SAFE_OBJ_SIZE`, type 1 = nearest enclosing
object) and, for tracked allocations, by the side-table remaining capacity.

| Family | Members | Header lines | Result domain |
|---|---|---|---|
| Memory `_s_auto` | `cplus_memcpy_s_auto`, `cplus_memmove_s_auto`, `cplus_memset_s_auto` | `safe_memory.h:63-65` | `void *` (NULL on refusal) |
| Memory compare `_s_auto` | `cplus_memcmp_s_auto` | `safe_memory.h:66` | `int` |
| String `_s_auto` | `cplus_strcpy_s_auto`, `cplus_strncpy_s_auto`, `cplus_strcat_s_auto`, `cplus_strncat_s_auto` | `safe_string.h:58-61` | `char *` (NULL on refusal) |
| Format `_s_checked` | `cplus_printf_s_checked`, `cplus_fprintf_s_checked`, `cplus_snprintf_s_checked`, `cplus_sprintf_s_checked`, `cplus_scanf_s_checked`, `cplus_fscanf_s_checked`, `cplus_sscanf_s_checked` | `safe_format.h:80-86` | `int`, plus a leading literal-format flag and `known_dmax` where applicable |
| I/O `_s_checked` | `cplus_fgets_s_checked`, `cplus_fread_s_checked`, `cplus_fwrite_s_checked` | `safe_io.h:29-31` | `char *` / `size_t` |

Policy helpers are additive and not `_s` entry points:
`cplus_safe_set_unknown_capacity_mode` / `cplus_safe_unknown_capacity_strict`
(`safe_memory.h:71-72`), `cplus_safe_set_constraint_mode` /
`cplus_safe_get_constraint_mode` (`safe_error.h:31,33`), and
`cplus_runtime_set_violation_trap` (`safe_runtime.h:46-52`).

## 4. Error domains (do not mix them)

1. **Safeclib constraint codes** are **positive** `errno_t` values: `ESNULLP` 400,
   `ESZEROL` 401, `ESLEMIN` 402, `ESLEMAX` 403, `ESOVRLP` 404, `ESNOSPC` 406,
   `ESUNTERM` 407 (`third_party/safeclib/include/safe_lib_errno.h`). Test with
   `!= 0` / `== 406`; **never** `< 0`. `CPLUS_SAFE_OK` is 0
   (`safe_error.h:7`).
2. **Allocator errors** use the standard-C-shaped codes `CPLUS_SAFE_EINVAL` 22,
   `CPLUS_SAFE_ENOMEM` 12, `CPLUS_SAFE_EOVERFLOW` 75, `CPLUS_SAFE_ERANGE` 34
   (`safe_error.h:8-12`). `cplus_getenv_s` reports EINVAL/ERANGE in this domain.
3. **Format adapters** return `int`: `>= 0` is a would-be length / scan count,
   `< 0` is a violation with `errno = EINVAL` (`safe_format.h:29-34`).
4. **Upstream entries** use `CPLUS_SC_UPSTREAM_*` codes (0, 400, 401, 403, 406,
   409) from `cplus_safecrt_upstream.h:22-27`.
5. **Trap policy.** `cplus_runtime_set_violation_trap` defaults to 1: unguarded
   UAF/auto-capacity violations terminate with exit 70
   (`safe_runtime.h:46-52`). The explicit `_s` refusals in the example return
   constraint codes and do not trap. With the default IGNORE constraint mode,
   safeclib prints `IGNORE CONSTRAINT HANDLER: (code) api: detail` to **stdout**;
   the golden output records those lines.

## 5. Migration rules for issue #250

1. Keep `runtime/include/cplus/` C-only and free of `cplus_*_s` declarations.
   Compiler-instrumented checks and checked library APIs are separate layers.
2. Add new checked entries only in `stdlib/safe/<family>.h` with a `cplus_`
   prefix, an explicit capacity argument and a documented result domain. Never
   define an unprefixed CRT symbol; macro spellings are opt-in and removable
   with `CPLUS_SAFE_NO_UNPREFIXED_MACROS`.
3. C ABI is sacred: do not change `sizeof`/`alignof` of `errno_t`, `rsize_t`,
   `FILE *`, `cplus_safe_alloc_meta` or any raw pointer. Keep new metadata in
   side tables or explicit wrapper types. This part adds **no** C declaration,
   type or struct field, so all layouts are unchanged.
4. No new keywords or language constructs: the example is C99-shaped and builds
   in STRICT mode with `--sanitize=none`.
5. When a `_s` symbol is added, update §2/§3 and the manifest in
   `tests/stdlib_migration/run_checked_crt.sh` together; keep the golden output
   byte-exact.

## 6. Example and bounded gate

- Example: `examples/stdlib_migration/checked_crt_boundary.cp` — 19 checks over
  memory, string, format, stream I/O, env, and both upstream entries. It uses a
  writable scratch file in the current directory and `CHECKED_CRT_TOKEN=issue250`.
- Golden output: `tests/stdlib_migration/checked_crt.expected`.
- Runner: `tests/stdlib_migration/run_checked_crt.sh` — verifies the 0/30
  inventory, builds in STRICT mode with a 180 s timeout, runs with a 60 s
  timeout, and byte-compares stdout. Archives may be supplied with
  `CPLUS_SAFECRT_LIB` / `CPLUS_HARDENED_LIB`; the compiler with `CPLUS_BIN`.

On this host the runner was invoked as:

```sh
CPLUS_BIN=.../build/c+ CPLUS_CLANG=/usr/bin/clang
  CPLUS_SAFECRT_LIB=.../build/safe/libcplus_safecrt.a
  CPLUS_HARDENED_LIB=.../build/libc/libcplus_hardened.a
  sh tests/stdlib_migration/run_checked_crt.sh
```

and printed exactly:

```text
checked_crt: inventory runtime_s=0
checked_crt: inventory declared=30
checked_crt: PASS build=strict checks=19 failures=0
```

Note: STRICT mode rejects bare `.a` operands (pass-through allow-list), so
the runner links with `-L<dir> -lcplus_safecrt -lcplus_hardened`.

## 7. Known caveats observed while writing the example

- `cplus_sprintf_s` is declared and implemented, but the STRICT FFI pass treats
  its second argument (`dmax`) as the format string and rejects a literal
  format call; the example therefore uses `cplus_snprintf_s` for the printf
  family. No compiler change is made in this part.
- `cplus_memzero_s(dest, 0)` returns `ESZEROL` (401) — "defined" means the
  refusal is defined, not that zero length succeeds.
- A refused `strcpy_s` clears the destination; the example restores the buffer
  before the append check.
- `cplus_sc_upstream_*` live in `libcplus_hardened.a`, so both archives are
  needed to link the example.
