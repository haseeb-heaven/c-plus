# Documented gaps (not run as passing tests)

These are real C bugs that safe C+ does **not** currently detect automatically.
They are kept here as evidence of the limitation, not as verified safety tests.

- `raw_uaf.c` — raw `malloc`/`free` followed by a stale dereference.
  **No longer a gap:** the static release tracking rejects it
  (`[CPLUS-LIFETIME] use-after-free: dereference of released pointer 'ptr'`,
  `c+ check` exit 1), so the file is kept as a fixture, not as a limitation.
  Once the stale pointer crosses a translation unit the release state is still
  lost in DEFAULT mode — see `abi_mismatch/` and
  [../docs/LIMITATIONS.md](../docs/LIMITATIONS.md) §7. Use `cplus_alloc` +
  `cplus_check_live()` (see `classic_bug2_uaf`) when an explicit
  dangling-pointer check is wanted.
- `missing_terminator.c` — `strncpy` into a buffer with no room for `'\0'`.
  C+ does not check string termination; reserve `strlen + 1` bytes as in
  `classic_bug8_terminator`.
- `macro_double_eval.c` — `SQUARE(i++)` expands to `((i++) * (i++))`.
  **Caught by the backend:** `multiple unsequenced modifications to 'i'
  [-Werror,-Wunsequenced]`, `c+ check` exit 1, because warnings are fatal by
  default. `--no-werror` lets it through, so this is a backend warning rather
  than a C+ rule; an inline function avoids it.
- `abi_mismatch/file1.c` + `file2.c` — cross-translation-unit declaration
  mismatch (`int` vs `double`) links cleanly in C. C+ compiles one TU at a
  time and has no whole-program ABI check, so this remains undetected.
- `heuristics/classic_bug10_reassign_leak.c` — **now rejected** by the flow
  check: `[CPLUS-SAFECC] memory leak: allocation held by 'buf' is overwritten
  without being released`, `c+ check` exit 1. The old token heuristic that
  fired on valid C (`c4.c`) stays removed; the replacement only reports a name
  that owns a live allocation on every path and is handed a new allocation.
- `heuristics/classic_bug51_bitfield.c` — the C+ rejection was removed (the
  code is valid C). It still fails the default check through the backend's
  `-Wsingle-bit-bitfield-constant-conversion` warning-as-error; `--no-werror`
  compiles it.
- `heuristics/classic_bug20_signconvert.c` — signed/unsigned comparison needs
  real type information; the token heuristic produced false positives on valid
  C and was removed. Clang's `-Wsign-compare` remains as a warning.
- `heuristics/classic_bug13_literal_write.c` — **now rejected**:
  `[CPLUS-FFI] write to string literal 'str'`, `c+ check` exit 1 in both
  modes. The earlier concern (breaking valid legacy C such as `c4.c`) no
  longer holds in the current suite.
- `heuristics/classic_bug34_longjmp.c` — `setjmp`/`longjmp` are valid C but
  bypass deterministic cleanup. They produce `[CPLUS-RAII]` and `[CPLUS-FFI]`
  warnings, which are fatal under the default warning policy and compile with
  `--no-werror`; RAII is not guaranteed across non-local jumps.
- `allocator_reuse.c` — **rejected in this shape**: `[CPLUS-OWNER] double free
  of 'a'`, `c+ check` exit 1. The remaining limitation is the stale handle that
  leaves the translation unit: after a reuse, releasing it through another TU
  silently frees the live block (no capability/generation metadata, #289 design
  write-up).

## bugcat8 — VLA with a side effect in its extent (verified known gap, 2026-11-25)

`tests/compile_fail/bugcat8.c` used to be a hard compile-time rejection. The
combined compiler now lowers the VLA safely rather than rejecting the program,
so `c+ check` exits 0. `tests/run_tests.sh` treats this as a **verified known
gap**: it compiles the source with `--no-werror` and runs the resulting binary
under `timeout 10`; the case passes only when the lowered program executes
successfully (`tests/out/bugcat8.runlog`). This is not a silent skip and does
not weaken any other negative fixture. Evidence: `CPlusRewriter.cpp` VLA
lowering section and the runner branch above.
