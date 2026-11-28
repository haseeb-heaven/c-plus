# Issue #250 part G — CHECKED `_s` vs MODERN name/ABI audit

Owner: migration part G (`task_mig_g`). Status: **audit complete**; separations
are proposed here and are **not applied** by this change. All header content was
treated as data: names were read from source, and each claim below was reproduced
with a bounded one-translation-unit compile.

## 1. Families and audited files

The two models are defined in [`MIGRATION_250.md`](MIGRATION_250.md):

| Family | Source shape | Files audited |
| --- | --- | --- |
| CHECKED `_s` | plain C headers and source macros | `stdlib/safe/*.h` (14 headers), `libc/install-include/cplus_libc.h` (pulled in by `stdlib/safe/safe_c.h:58`) |
| CHECKED runtime ABI | C-only public runtime header | `runtime/include/cplus/cplus.h`, `runtime/include/cplus/clog.h` |
| MODERN Goose-style C+ | typed `.hp` modules | all 48 `stdlib/*.hp` headers |

Method: (a) extract every `#define` name and top-level function/typedef/class
name from the three groups and intersect the sets; (b) compile one TU that
includes both families under `c+ check` and record the diagnostics; (c) repeat
with the include order reversed to expose order-dependent macro effects.

Result summary: **no macro-name overlap** between MODERN `.hp` and
`runtime/include/cplus/*.h` (0 pairs), and **no top-level function/typedef/class
name overlap** between the three groups (0 pairs). Collisions do exist in three
narrow groups: the opt-in no-heap policy macros, the runtime compatibility
helpers duplicated by the hardenedlibc header, and the checked allocator macro
against allocator-vtable member calls. Two of them are hard compile errors and
one is an incompatible signature for one exported name (ABI hazard).

## 2. Collision table

Severity: HARD = the one-TU compile fails; POLICY = an opt-in macro overrides a
declaration by design but changes which implementation is used; ABI = one name
has two incompatible signatures; SOFT = compatible declaration, silently
different implementation.

| ID | Name | MODERN site (file:line) | CHECKED site (file:line) | Effect | Severity |
| --- | --- | --- | --- | --- | --- |
| N1 | `malloc` | `stdlib/no_heap.hp:14` | `stdlib/safe/safe_c.h:81` (undef at `:77`) | order-dependent override: last include wins, no-heap refusal or checked `malloc_s` is silently lost | POLICY |
| N2 | `calloc` | `stdlib/no_heap.hp:15` | `stdlib/safe/safe_c.h:82` (undef at `:78`) | same as N1 | POLICY |
| N3 | `realloc` | `stdlib/no_heap.hp:16` | `stdlib/safe/safe_c.h:83` (undef at `:79`) | same as N1; also a 2-arg macro vs 5-arg vtable member (see N8) | POLICY / HARD |
| N4 | `free` | `stdlib/no_heap.hp:17` | `stdlib/safe/safe_c.h:84` (undef at `:80`) | same as N1 | POLICY |
| N5 | `cplus_alloc` | `stdlib/no_heap.hp:20` (macro) | `runtime/include/cplus/cplus.h:162` (function) | no-heap macro replaces a runtime function spelling in client source | POLICY |
| N6 | `cplus_realloc` | `stdlib/no_heap.hp:21` (macro) | `runtime/include/cplus/cplus.h:166` (function) | same as N5 | POLICY |
| N7 | `cplus_release` | `stdlib/no_heap.hp:22` (macro) | `runtime/include/cplus/cplus.h:207` (function) | same as N5 | POLICY |
| N8 | `realloc` (vtable call) | `stdlib/alloc_iface.hp:81` (`a->realloc(ctx,ptr,old,new,align)`) | `stdlib/safe/safe_c.h:83` (2-parameter macro) | `too many arguments provided to function-like macro invocation` when `safe_c.h` is included before the `.hp` header | HARD |
| N9 | `cplus_log` | `runtime/include/cplus/cplus.h:45` / `:58` (macro) | `libc/install-include/cplus_libc.h:174` (function `double cplus_log(double)`) | macro expands inside the function declaration when the runtime header comes first: `expected identifier or '('` | HARD |
| N10 | `cplus_strcpy` | `runtime/include/cplus/cplus.h:195` (`static inline int`, 3 args) | `libc/install-include/cplus_libc.h:113` (`char *`, 2 args) | `conflicting types` (runtime first) or `static declaration follows non-static declaration` (checked header first) | ABI / HARD |
| N11 | `cplus_memcpy` | `runtime/include/cplus/cplus.h:178` (`static inline`) | `libc/install-include/cplus_libc.h:106` (`extern`) | `static declaration follows non-static declaration` when the checked header is included first; otherwise the inline helper shadows the hardened implementation | HARD / SOFT |
| N12 | `cplus_memmove` | `runtime/include/cplus/cplus.h:187` (`static inline`) | `libc/install-include/cplus_libc.h:107` (`extern`) | same as N11 | HARD / SOFT |
| N13 | `cplus_strnlen` | `runtime/include/cplus/cplus.h:192` (`static inline`) | `libc/install-include/cplus_libc.h:112` (`extern`) | same as N11 | HARD / SOFT |

Notes:

- `libc/install-include/cplus_libc.h:101-104` also defines `malloc`/`calloc`/
  `realloc`/`free` macros under `CPLUS_MALLOC_TRACKING`; they collide with N1–N4
  in that mode as a third owner of the same spellings.
- `stdlib/no_heap.hp` only activates its macros under `-DCPLUS_NO_HEAP`. With
  the default configuration N1–N7 are inert, which is why the one-TU gate in
  §4 compiles cleanly. The existing convention (see
  `tests/stdlib/no_heap/ok.cp:6`) is to include `no_heap.hp` **last**.
- The modern `.hp` functions are `static inline`; no exported symbol is defined
  by a `.hp` header, so N1–N8 are source/macro collisions, not duplicate link
  definitions. N9–N13 are declaration collisions in the CHECKED/runtime headers.
- No shared public C type (`cplus_cleanup`, `cplus_scope`, `Exception`,
  `cplus_alloc_meta`) is defined in both groups: `sizeof`/`alignof` are
  unchanged by this migration on the audited host. The ABI risk is the
  incompatible signature N10, not a changed layout.

## 3. Include-order matrix (reproduced)

| Include order | Diagnostics observed |
| --- | --- |
| `cplus/cplus.h` → `cplus_libc.h` | `cplus_strcpy` conflicting types; `cplus_log` macro swallows the math declaration (4 errors) |
| `stdlib/safe/safe_c.h` → `stdlib/alloc_iface.hp` (which includes `cplus.h`) | `cplus_memcpy`, `cplus_memmove`, `cplus_strnlen`, `cplus_strcpy` static-after-extern; `realloc` macro arity at `alloc_iface.hp:81` (5 errors) |
| CHECKED safe headers (no `safe_c.h`) → core MODERN `.hp` → `cplus.h` | clean: `check: … ok` |

## 4. Proposed separations

1. **Namespace the runtime compatibility helpers.** Rename the four
   `cplus.h:178-195` static-inline helpers to explicit checked names (for
   example `cplus_compat_memcpy`, `cplus_compat_strcpy_bounded`) and keep the
   old spellings only as a deprecated compatibility shim guarded by a single
   opt-in macro. This removes N10–N13 without touching any exported symbol.
2. **Rename the logging macro.** Replace `cplus_log` at `cplus.h:45`/`:58`
   with a name that cannot collide with a math symbol (for example
   `cplus_trace_log`), or `#undef cplus_log` around `cplus_libc.h`'s math block.
   This removes N9. Any C ABI is unaffected because the macro has no symbol.
3. **Make allocator remapping vtable-safe.** In `safe_c.h:83`, do not map the
   bare `realloc` spelling where a member call is possible; require the explicit
   `realloc_s` spelling at such call sites, or use an object-like macro guarded
   by `__builtin_types_compatible_p`. This removes N8.
4. **One owner for each policy macro.** Document that `no_heap.hp` and
   `safe_c.h` are mutually exclusive source policies and enforce it with a
   compile-time `#error` when both `CPLUS_NO_HEAP` and `CPLUS_SAFE_C_ENABLE`
   are active, instead of silently letting include order decide (N1–N7).
5. **Keep the gate honest.** `tests/stdlib_migration/run_name_collision.sh`
   compiles the maximal non-colliding subset and asserts that the static macro
   intersection contains only the four documented no-heap names. If a new
   collision is introduced, the gate fails rather than being weakened.

## 5. Verification

The bounded gate is part G's regression runner:

```sh
timeout 300 sh tests/stdlib_migration/run_name_collision.sh
```

It prints `MIGRATION250_NAME_COLLISION <cases> <pass> <fail>`; the aggregate
gate in `tests/stdlib_migration/run_all.sh` reads that record.

## 6. Bounded gate output (exact)

Run from the repository root with the aggregate's fixed environment and an
explicit compiler override (`CPLUS_BIN` points at the alpha `c+` binary):

```sh
env PATH=/usr/bin:/bin:/usr/sbin:/sbin:/opt/homebrew/bin:/usr/local/bin \
    CPLUS_CLANG=/usr/bin/clang LC_ALL=C \
    CPLUS_BIN=/Users/haseeb-mir/Documents/Code/Cpp/c-plus-stdlib/build-alpha/c+ \
    timeout -k 10 300 sh tests/stdlib_migration/run_name_collision.sh
```

Exact stdout (one canonical record, `gate_rc=0`):

```
MIGRATION250_NAME_COLLISION 3 3 0
```

The per-case compiler log is exactly:

```
check: tests/stdlib_migration/name_collision_tu.cp ok
```

The static macro intersection is exactly the four documented no-heap names:

```
calloc
free
malloc
realloc
```

This is evidence for the audited subset on this host only. It does not assert
that the known collisions N1–N13 are fixed; the proposed separations in §4 must
land before `safe_c.h` can share a translation unit with the runtime header.
