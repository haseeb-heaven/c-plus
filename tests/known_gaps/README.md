# Documented gaps (not run as passing tests)

These are real C bugs that safe C+ does **not** currently detect automatically.
They are kept here as evidence of the limitation, not as verified safety tests.

- `raw_uaf.c` — raw `malloc`/`free` followed by a stale dereference.
  **No longer a gap:** the static release tracking rejects it
  (`[CPLUS-LIFETIME] use-after-free: dereference of released pointer 'ptr'`,
  `c+ -fsyntax-only` exit 1), so the file is kept as a fixture, not as a limitation.
  Once the stale pointer crosses a translation unit the release state is still
  lost in DEFAULT mode — see `abi_mismatch/` and
  [../docs/LIMITATIONS.md](../docs/LIMITATIONS.md) §7. Use `cplus_alloc` +
  `cplus_check_live()` (see `classic_bug2_uaf`) when an explicit
  dangling-pointer check is wanted.
- `missing_terminator.c` — `strncpy` into a buffer with no room for `'\0'`.
  **Now rejected** by the #382 check: `[CPLUS-FFI] strncpy does not
  NUL-terminate 'word': count 5 fills the whole destination of 5 bytes`,
  `c+ -fsyntax-only` exit 1 (`tests/compiler/raw_extent/`); kept as a fixture.
- `macro_double_eval.c` — `SQUARE(i++)` expands to `((i++) * (i++))`.
  **Caught by the backend:** `multiple unsequenced modifications to 'i'
  [-Werror,-Wunsequenced]`, `c+ -fsyntax-only` exit 1, because warnings are fatal by
  default. `--no-werror` lets it through, so this is a backend warning rather
  than a C+ rule; an inline function avoids it.
- `abi_mismatch/file1.c` + `file2.c` — cross-translation-unit declaration
  mismatch (`int` vs `double`). **Now rejected** in Safe builds by the #385
  interface-manifest comparison (`[CPLUS-ABI] declaration mismatch ...`,
  `tests/compiler/abi_manifest/`); separately compiled legacy objects with no
  manifest are UNKNOWN (STRICT fails closed; non-STRICT prints a UNKNOWN note).
- `heuristics/classic_bug10_reassign_leak.c` — **now rejected** by the flow
  check: `[CPLUS-SAFECC] memory leak: allocation held by 'buf' is overwritten
  without being released`, `c+ -fsyntax-only` exit 1. The old token heuristic that
  fired on valid C (`c4.c`) stays removed; the replacement only reports a name
  that owns a live allocation on every path and is handed a new allocation.
- `heuristics/classic_bug51_bitfield.c` — the C+ rejection was removed (the
  code is valid C). It still fails the default check through the backend's
  `-Wsingle-bit-bitfield-constant-conversion` warning-as-error; `--no-werror`
  compiles it.
- `heuristics/classic_bug20_signconvert.c` — **now rejected** when the signed
  operand is provably negative: `[CPLUS-ARITH] signed/unsigned comparison:
  'index' is converted to unsigned ...`; non-negative loop idioms stay
  accepted (`tests/compiler/raw_extent/`).
- `heuristics/classic_bug13_literal_write.c` — **now rejected**:
  `[CPLUS-FFI] write to string literal 'str'`, `c+ -fsyntax-only` exit 1 in both
  modes. The earlier concern (breaking valid legacy C such as `c4.c`) no
  longer holds in the current suite.
- `heuristics/classic_bug34_longjmp.c` — `setjmp`/`longjmp` are valid C but
  bypass deterministic cleanup. They produce `[CPLUS-RAII]` and `[CPLUS-FFI]`
  warnings, which are fatal under the default warning policy and compile with
  `--no-werror`; RAII is not guaranteed across non-local jumps.
- `allocator_reuse.c` — **rejected in this shape**: `[CPLUS-OWNER] double free
  of 'a'`, `c+ -fsyntax-only` exit 1. The remaining limitation is the stale handle that
  leaves the translation unit: after a reuse, releasing it through another TU
  silently frees the live block (no capability/generation metadata, #289 design
  write-up). STRICT fails closed on this shape (`c+ check --strict` reports the
  unsatisfied pointer-effect external function; `c+ --strict` build reports the
  release of the unknown-provenance pointer), and `tests/compiler/ownership_lifetime/`
  pins the DEFAULT/STRICT/LEGACY behaviour.

## bugcat8 — VLA with a side effect in its extent (verified known gap, 2026-11-25)

`tests/compile_fail/bugcat8.c` used to be a hard compile-time rejection. The
combined compiler now lowers the VLA safely rather than rejecting the program,
so `c+ -fsyntax-only` exits 0. `tests/run_tests.sh` treats this as a **verified known
gap**: it compiles the source with `--no-werror` and runs the resulting binary
under `timeout 10`; the case passes only when the lowered program executes
successfully (`tests/out/bugcat8.runlog`). This is not a silent skip and does
not weaken any other negative fixture. Evidence: `CPlusRewriter.cpp` VLA
lowering section and the runner branch above.
