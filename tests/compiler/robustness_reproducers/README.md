# CPLU-126 robustness reproducers

Pinned reproducers from the concurrency/robustness investigation at
`develop` HEAD `482403a6`. They record current behaviour, including open gaps;
each gap is expected to be flipped by a future fix. No compiler pass is
modified here.

Run:

```sh
CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/robustness_reproducers/run_reproducers.py
DEPTH=3000 BOUND_SECONDS=10 CPLUS_BIN=$PWD/build/c+ python3 tests/compiler/robustness_reproducers/parse_timeout_probe.py
```

Groups:

- `race_*.cp` — thread-entry discovery (cast, address-of, wrapper argument),
  main-thread writer vs worker reader, cross-TU helper write, interprocedural
  lock helper (race pass accepts; lock-balance FFI pass rejects), and an
  unsynchronised direct-write positive control.
- `xtu_callback_*.cp` / `xtu_direct_*.cp` — cross-TU callback `free` is not
  propagated; same-TU callback and direct cross-TU release are caught.
- `arith_*.cp` — 64-bit signed left-shift overflow wraps silently (`<<` and
  `<<=`); `calloc` count*size overflow has no size check; constant `1 << 31`
  is accepted by STRICT; positive controls for in-range shifts and calloc.
- `opt_f2i_u64.cp` — the inline unsigned-64 float-to-int path returns a value
  above `INT64_MAX` through an `int64_t` cast (UB), giving `LLONG_MAX` at -O0
  but the correct value at -O2.
- `parse_*.cp` / `parse_timeout_probe.py` — small malformed inputs error
  promptly; deeply nested unmatched braces scale quadratically in the C+
  safety token scanner (`checkConstCastMutation` -> `stmtEnd`).
