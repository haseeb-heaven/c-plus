# C+ non-null static diagnostic quickstart

This is a **syntactic static diagnostic**, not a nullability type system.  The
`[CPLUS-NONNULL]` pass rejects an *obvious* null constant (`NULL` or the integer
literal `0`) written into a binding that the same translation unit shows to be
a raw pointer.  It emits an error; it does not change the lowered C, the C ABI,
or the representation of any pointer.

## Mode and source compatibility

| Source | `--default` | `--strict` | `--legacy-c` |
| --- | --- | --- | --- |
| modern C+ main file (`*.cp`) | `[CPLUS-NONNULL]` error | `[CPLUS-NONNULL]` error | no new diagnostics |
| plain C (`*.c`, `*.h`) | unchanged | unchanged | unchanged |

The pass only inspects the main translation unit; `*.hp` headers (including
all shipped standard-library headers) are never diagnosed.  The pass is
Safe-mode only.  Plain C sources keep their exact C meaning in
every mode, so existing C interop, system headers and C library calls are
never newly diagnosed.  Calls to functions whose signature is not visible in
the translated source (for example `free(NULL)` from `<stdlib.h>`) are also
left alone.

## Rejected forms (all in `*.cp`)

```c
#include <stddef.h>

int *g = NULL;                 /* [CPLUS-NONNULL] initializer */
int *h = 0;                    /* [CPLUS-NONNULL] initializer */

void takes(int *p) { (void)p; }

void assign(void) {
  int *p;
  p = NULL;                   /* [CPLUS-NONNULL] assignment */
  takes(NULL);                /* [CPLUS-NONNULL] call argument */
}

int *bad(void) { return NULL; } /* [CPLUS-NONNULL] pointer return */
```

Each error carries `file:line:column`, for example:

```text
bad.cp:9:8: error: [CPLUS-NONNULL] null constant assigned to non-nullable pointer 'p'
```

## Opt-out annotation

`CPLUS_NULLABLE` and the lowercase alias `cplus_nullable` are advisory
annotations consumed by this pass.  They expand to nothing in C, so they add
no type, no storage and no ABI/layout change.  Both spellings are provided by
`cplus/cplus.h`; a user `#define` of either name to nothing is equally valid.

```c
#include <cplus/cplus.h>

CPLUS_NULLABLE int *a = NULL;          /* accepted */
int *cplus_nullable b = NULL;          /* accepted */

static CPLUS_NULLABLE int *maybe(void) { return NULL; } /* accepted */
static void takes(CPLUS_NULLABLE int *p) { (void)p; }  /* accepted */
static void takes2(int *cplus_nullable p) { (void)p; } /* accepted */

int main(void) {
  a = NULL;                            /* accepted */
  takes(NULL); takes2(NULL);           /* accepted */
  return maybe() == NULL;
}
```

The annotation is a declaration marker only.  It is **not** a type qualifier:
it is not propagated through casts, struct fields or unrelated aliases, and
it does not make dereferencing a null pointer safe.  Runtime null checks and
the existing `[CPLUS-SAFECC]` analysis are unchanged.

## Migrating existing `*.cp` sources

An existing modern C+ source that intentionally stores null in a pointer must
now carry the annotation (or be changed to avoid the null constant).  This is
the documented escape hatch for null-used-as-sentinel code; plain C (`.c`/`.h`)
and shipped `.hp` headers need no change.

## What is NOT implemented

| Feature | Status | Reason |
| --- | --- | --- |
| `T*?` / `?` nullable qualifier | NOT_IMPLEMENTED | `c+ check` rejects `int*? p;` with `expected identifier or '('`; the lexer has no qualifier token and the backend is C17. |
| Non-null-by-default for all types | NOT_IMPLEMENTED | Would change the meaning of every existing C declaration; conflicts with compatibility rule above. |
| Nullability in the type system / ABI | NOT_IMPLEMENTED | Requires a Clang Sema fork; pointer layout must stay unchanged. |
| `std::optional<T>`, C++ references, `nullptr` | NOT_IMPLEMENTED / rejected by compiler | No template facility, no `std::`, and `nullptr` is rejected as `[CPLUS-FFI]`. |
| Null constant from a cast, external value or field | NOT_IMPLEMENTED (false negative) | The pass is deliberately syntactic and refuses to guess types it cannot see. |
| Diagnostics in `*.c` / `*.h`, `*.hp` headers, or under `--legacy-c` | NOT_IMPLEMENTED by design | Compatibility: those sources must keep compiling unchanged. |

## Tests

Deterministic cases live in `tests/compiler/nonnull/` (`neg_*.cp` must be
rejected in `--default` and `--strict` with the tag and stay clean in
`--legacy-c`; `pos_*.cp` and `pos_plain_c.c` must be accepted).  The suite is
wired into `tests/run_tests.sh` as `nonnull_static`:

```sh
CPLUS_BIN=build-alpha/c+ sh tests/run_tests.sh nonnull
```
