# stdlib migration examples (issue #250)

Additive examples only: no C source, struct layout, pointer size, exported
legacy symbol, or language keyword changes. Two families, kept separate.

## Pick a family

| Use the checked `_s` family when ... | Use the modern C+ family when ... |
| --- | --- |
| Code crosses a plain-C ABI boundary and the legacy signature must stay. | New C+ code uses `stdlib/*.hp` APIs (JSON, GFX, SFX/audio, string, vector). |
| You want explicit destination capacities and defined refusal codes. | Values live only in a scope: use Goose-style DataStack / scratch allocator. |
| You need a checked-heap domain with tracked size, generation and refusal. | Values escape a scope or need a stable address: checked heap, arena or pool. |
| You are wrapping existing C calls one site at a time. | Native resources (SDL, miniaudio) keep their owner's lifetime contract. |

## Checked `_s` family (`stdlib/safe`)

- Headers: `safe_alloc.h`, `safe_memory.h`, `safe_string.h`, `safe_io.h`,
  `safe_format.h`, `safe_error.h`. Link `build/safe/libcplus_safecrt.a` and
  `build/libc/libcplus_hardened.a`.
- Allocation (`malloc_s`/`calloc_s`/`realloc_s`/`free_s`) keeps ordinary C
  signatures but uses its own checked-heap metadata table. It is a separate
  domain from the modern allocator and never inherits DataStack rewind.
- `cplus_*_s` string/memory/format/I/O adapters take explicit `dmax`/`bmax`.
  They return positive safeclib codes (400 null, 406 no space, and so on):
  test `!= 0`, never `< 0`. Refusal is defined behaviour, not a memory-safe
  proof of pointer provenance, aliasing or lifetime.
- Most Annex K-style `_s` spellings **change** the signature, so do not export
  them at a C boundary. Wrap them behind the original signature instead:

```c
int legacy_string_copy(char *dst, size_t cap, const char *src) {
    return cplus_strcpy_s(dst, (rsize_t)cap, src) == 0 ? 0 : -1;
}
```

## Modern C+ family (`stdlib/*.hp`)

- Uses `.cp`/`.hp` files and the existing C+ frontend; no new keywords.
- Transient, scope-bound allocations use the thread-local DataStack; an
  escaping pointer must not refer to rewound storage. Long-lived or
  address-stable values use the explicit checked-heap, arena or pool path.
- Third-party allocations made inside yyjson/SDL/miniaudio stay under those
  libraries' control; the migration does not claim to route them all.

## End-to-end evidence

```sh
CPLUS_BUILD_ROOT=/path/to/checkout/with/build-alpha sh tests/stdlib_migration/run_checked_string.sh
```

Default `CPLUS_BUILD_ROOT` is the repository root. Optional overrides:
`CPLUS_DRIVER`, `CPLUS_SAFE_LIB`, `CPLUS_HARDENED_LIB`. The runner builds
`checked_string.cp` in STRICT mode with `build-alpha/c+`, links the existing
archives, checks the unmangled `legacy_string_copy` C symbol, runs 12
scenarios and prints captured stdout/stderr. Final line:
`CHECKED_STRING_RUNNER PASS 12 7 5` (7 OK, 5 expected refusals).
Passing is evidence for these exercised paths only, not a blanket safety claim.
