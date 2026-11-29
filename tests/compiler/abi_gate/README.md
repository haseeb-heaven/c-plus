# ABI preservation gate

One command that fails if the compiler ever changes the plain-C ABI:

```sh
CPLUS_BIN=$PWD/build/c+ sh tests/compiler/abi_gate/run.sh
```

It runs, with no suppression or skips:

1. `abi_safety` — pointer/struct sizes, offsets, signatures, symbol visibility.
2. `abi_mixed` — c+-compiled and clang-compiled objects linked in both directions.
3. `abi_real_world` — real C headers/libraries through c+ vs clang, byte/symbol/behavior checks.
4. `cross_compiler` — same-program behavior across the available toolchains.
5. `source_preservation` — LEGACY emitted C is byte-identical to the input after the single `#line` prefix.
6. `host_abi_purity` — host C structs are identical with and without C+/hardened headers; runtime/libc/safe structs match plain-C mirrors; macro hygiene.
7. `c_to_cp` — precompiled plain-C archive linked and called from STRICT C+, and C+ memory/callbacks called from C.
8. `precompiled` — C library built once, C+ app rebuilt without changing the saved binary.
9. `hp_boundary` — every `stdlib/*.hp` header discovered, boundary policy checked and parse-tested.
10. `safe_s_catalog` — shipped `_s` prototypes, ABI tags, fix-its and the three dedicated docs stay in sync.
11. `issue252_interop` — issue #252 C/C++/C+ interoperability lab: clang C,
    clang++ C++ and STRICT c+ objects linked into one executable; C struct
    layout and by-value calling-convention parity, mixed-TU call chain, exact
    unmangled symbol exports, and FFI boundary rejection (unsafe pointer
    subscript and non-literal format string must fail; safe variant must pass).
12. `issue252_interop_gate` — verifies the lab transcript: every property
    section present with its expected number of checks, no failures, real
    nonzero exit codes with the exact `[CPLUS-FFI]` diagnostics for the
    negative cases, and an accepted safe boundary.

The invariant: ordinary C pointers remain ordinary addresses, layouts and
calling conventions match the host C ABI, and exported application symbols are
identical. Additional `cplus_*` runtime exports are additive and documented;
they do not replace or rename application symbols. Any suite failure makes the
gate exit 1. Per-suite logs are written under `results/`.
