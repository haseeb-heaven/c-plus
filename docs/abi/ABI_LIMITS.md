# C ABI and interoperability limits (issue #441, track 2)

This page records what the C ABI gate actually proves and where its limits
are. It is paired with [ABI_GATE.md](ABI_GATE.md),
[STRICT_C_ABI_BOUNDARY.md](STRICT_C_ABI_BOUNDARY.md) and the executable gate
`tests/compiler/abi_gate/run.sh`.

## What is enforced on every run

`CPLUS_BIN=$PWD/build/c+ bash tests/compiler/abi_gate/run.sh` runs twelve
suites with no skips:

1. `abi_safety` — pointer/struct sizes, offsets, signatures, symbol visibility.
2. `abi_mixed` — C+-compiled and clang-compiled objects linked in both directions.
3. `abi_real_world` — real C headers and libraries through `c+` versus clang.
4. `cross_compiler` — same-program behaviour across available toolchains.
5. `source_preservation` — LEGACY emitted C is byte-identical after the `#line` prefix.
6. `host_abi_purity` — public struct layout parity against plain-C mirrors.
7. `c_to_cp` — precompiled plain-C archive called from STRICT C+ and C+ callbacks from C.
8. `precompiled` — C library built once, C+ app rebuilt without rebuilding the library.
9. `hp_boundary` — every `stdlib/*.hp` header is discovered and boundary-checked.
10. `safe_s_catalog` — shipped `_s` prototypes, ABI tags and docs remain in sync.
11. `issue252_interop` — clang C, clang C++ and STRICT C+ objects linked into one executable.
12. `issue252_interop_gate` — verifies the lab transcript (layout parity, mixed TUs, symbols, FFI rejection).

The C ABI invariants are therefore: ordinary pointers remain one machine
word, struct layouts/calling conventions match the host C ABI, exported
application symbols are unchanged, and `cplus_*` runtime symbols are strictly
additive. The executable evidence for the current revision is the gate
report (`build/safety-qualification/logs/abi-interop.log`) and
`tests/compiler/abi_gate/results/`.

## Limits (not proven by the gate)

- **Target matrix.** Runtime ABI evidence is produced on `linux-x86-64`,
  `linux-arm64` and `macos-arm64` runners. Windows has a compile-only PE
  portability probe; no Windows runtime ABI claim is made. 32-bit/ILP32,
  big-endian and non-host calling-convention targets are **NOT_TESTED** and
  must not be inferred from another target.
- **WASM.** The browser/WASM frontend is checked separately by
  `website/tests/compiler-wasm*.test.mjs` and `build.sh --check`; its ABI is
  not the native C ABI and is not claimed by this gate.
- **C++ interoperability** is limited to C-linkage functions, layout-compatible
  structs and by-value calling convention parity. It does not claim C++
  standard-library ABI, name mangling, exceptions or RTTI interoperability.
- **Varargs / FFI.** Calls through `...` or unresolved external functions are
  checked for safety in STRICT (fail-closed), but the ABI gate cannot prove
  the callee honours a contract that is not modelled.
- **Opaque handles / external libraries.** Pointer-effect summaries are only
  available for callees whose definitions or sidecars are visible. Unknown
  callees are reported as `UNKNOWN` in DEFAULT and rejected in STRICT; that
  is a safety status, not an ABI guarantee.
- **Function-pointer identity / callbacks** are tested for parity, but exotic
  calling conventions (vectorcall, thiscall, interrupt attributes) are not
  part of the claimed matrix.
- **Source preservation** is enforced for `--legacy-c` (byte-identical output).
  Safe-mode lowering intentionally inserts diagnostics and guards; its
  generated-C provenance is covered by `tests/compiler/source_preservation`
  and the `generated-c` gate, not by byte equality.
- **Runtime structs** (`cplus_alloc_meta`, `cplus_safe_alloc_meta`, etc.) are
  additive C+ types checked against plain-C mirrors; their layout is fixed by
  `host_abi_purity`. C structs, unions and raw `T*` layouts are never changed.

## Current evidence (2026-12-25, issue #441)

`CPLUS_BIN=$PWD/build/c+ bash tests/compiler/abi_gate/run.sh` on
`macos-arm64` (Homebrew LLVM 23.1.8): **PASS (12 suites)**, exit 0.
`tests/abi/issue252_interop` transcript check: **PASS (39 checks in 5
sections: build_and_run=7, layout_parity=9, mixed_tu=3,
symbol_preservation=17, ffi_rejection=3)**.
