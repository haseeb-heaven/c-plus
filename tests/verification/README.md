# Independent verification with ESBMC (issue #285)

An opt-in bridge that hands **lowered C+** (`c+ --emit-c`) to
[ESBMC](https://esbmc.github.io), an independent bounded model checker, and
compares its verdict with a written expectation for each case. The point is
evidence about the C+ safety story from a tool that is not the C+ compiler.

Nothing here runs as part of `tests/run_tests.sh`, `ctest`, or a C+ build. A
missing verification tool skips; it never fails the normal suite.

## Why the lowered C, and which lowered C

`c+ -fsyntax-only --emit-c` and `c+ --emit-c` do not emit the same program: only
`build` writes the safety instrumentation (`__cplus_bounds_check`,
`CPLUS_NONNULL`, allocation registration). The runner therefore always lowers
with `c+ -c --emit-c`, which stops before linking so programs can call
`__VERIFIER_nondet_int()` and be linked to nothing.

The emitted C keeps `#line` directives pointing back at the `.cp` source, so
backend diagnostics and counterexample traces name the original line and file.

## Requirements

| Tool | Version used | Notes |
| --- | --- | --- |
| ESBMC | 8.9.0 | Prebuilt `esbmc-macos.zip` / `esbmc-linux.zip` from the GitHub release |
| LLVM runtime for ESBMC on macOS | `llvm@21` (brew) | The macOS build links `/opt/homebrew/opt/llvm@21/lib/libclang-cpp.dylib`; ESBMC aborts on launch without it |
| c+ | `build/c+` | `CPLUS_BIN` overrides |

```sh
# macOS arm64
brew install llvm@21
curl -LO https://github.com/esbmc/esbmc/releases/download/v8.9/esbmc-macos.zip
unzip esbmc-macos.zip            # release/bin/esbmc
ESBMC_BIN=$PWD/release/bin/esbmc sh tests/verification/run_esbmc.sh
```

Frama-C is **not** installed on the macOS development machine (no Homebrew
formula; the x86_64 Nix build hangs under Rosetta). The Frama-C Eva backend is
verified on the `linux-x86-64-cplus` GitHub Actions runner with the pinned
Ubuntu 24.04 package:

```sh
sudo apt-get update
sudo apt-get install -y frama-c-base=20220511-manganese-5build7
CPLUS_BIN="$PWD/build/c+" sh tests/verification/run_frama_c.sh --require 1
```

`tests/verification/run_frama_c.sh` uses
[tools/verify/backends/frama-c.sh](../../tools/verify/backends/frama-c.sh) and
the manifest [framac_manifest.txt](framac_manifest.txt). WP and E-ACSL are not
delivered and not claimed (see below).

## Running it

```sh
CPLUS_BIN="$PWD/build/c+" ESBMC_BIN=/path/to/esbmc \
  sh tests/verification/run_esbmc.sh [--report out.md] [--json out.json]
```

| Flag | Meaning |
| --- | --- |
| `--require 1` | exit 3 when ESBMC is missing instead of skipping (CI use) |
| `--case <name>` | run the manifest rows for one case file |
| `--unwind <n>` | loop unwinding bound (default 12) |
| `--timeout <s>` | per-case limit (default 120) |

Exit codes: `0` every row agrees with the manifest (or a clean skip), `1` a
disagreement or an infrastructure error, `2` usage/build setup error, `3`
ESBMC missing with `--require 1`.

The corpus and its expectations are in [cases/manifest.txt](cases/manifest.txt):
one row per case *and mode*, so `heap_uaf.cp` appears twice — once as a program
the C+ front end must reject, once as legacy C where only the backend can catch
the use-after-free.

## Statuses, and what each one actually says

| Status | Meaning |
| --- | --- |
| `BOUNDED_PASS` | No violation at the given unwind bound. **Not a proof**, and silent about longer executions. |
| `FAIL` | The backend produced a counterexample. |
| `UNKNOWN` | Inconclusive: hit the time limit, or the bound cut a loop short (ESBMC's unwinding-assertion failure is mapped here, never to `FAIL`). |
| `UNSUPPORTED` | The lowered program calls a C+ runtime entry point the model does not implement, so no claim is made. Checked before any verdict: an unmodelled entry point has an unconstrained body, and a "failure" through it could be spurious. |
| `REJECTED` | `c+` refused to lower the program at all (a C+ diagnostic, not a verification result). |
| `ERROR` | Verification infrastructure failed: not a verdict on the code. |

A row only passes when the observed status equals the manifest expectation. The
suite never turns a tool exit code into a C+ safety claim.

## What a verdict is worth

The model in [model/cplus_runtime_model.c](model/cplus_runtime_model.c) asserts
exactly the abort conditions of the real entry points in
`runtime/cplus_runtime.c` and returns what the real code returns otherwise.
Nothing is stubbed to make a proof easier, and the registry side table is left
unmodelled rather than approximated.

Read the C+ verdicts with these obligations separated:

* **Safe mode** lowers `a[i]` to `a[__cplus_bounds_check(i, 4, "a")]` and
  `p->f` to `CPLUS_NONNULL(p)->f`. What gets checked is therefore *"no C+
  runtime abort is reachable within the bound"* on code that is still plain C
  for everything else. That is a different obligation from "this C has no
  undefined behaviour": overflow, aliasing and pointer arithmetic inside the
  lowered expressions remain the backend's own checks.
* **Legacy C mode** (`--legacy-c`) has no C+ checks at all, so ESBMC's own
  array-bounds, invalidated-object and (with `--overflow-check`) arithmetic
  checks apply directly. This is where a case like `signed_overflow.cp` is
  falsified, and it is the mode that says anything about plain C compatibility.
* **Assumptions baked into every run**: `--force-malloc-success` (the corpus
  does not check `malloc` results; without the flag every allocation is a
  possible NULL dereference), one fixed unwind bound, and the fidelity of the
  model above. Concurrency, leaks beyond the bound, and anything under an
  unmodelled runtime entry point are outside what these rows can say.

## `c+ verify` (unified orchestrator)

`c+ verify` drives the same backend from a unified command (see
[docs/VERIFICATION.md](../../docs/VERIFICATION.md) for the full contract):

```sh
c+ verify tests/verification/cases/arrays_safe.cp
c+ verify --backend esbmc --runtime --report json tests/verification/cases/arrays_safe.cp
```

It discovers installed backends (`esbmc`, `frama-c`), lowers with
`c+ -c --emit-c`, requires both the tool and its adapter in
`tools/verify/backends/`, and reports `UNAVAILABLE` with exit code `3` when
nothing is installed. The ESBMC adapter is `tools/verify/backends/esbmc.sh`;
the Frama-C Eva adapter is `tools/verify/backends/frama-c.sh` (verified on
Linux CI; `UNAVAILABLE` on macOS where Frama-C is not installed). On any host
without Frama-C, `c+ verify --backend frama-c` reports `UNAVAILABLE` and exits
3.

## Known limitations

* Frama-C Eva is implemented. Frama-C WP is not invoked because C+ has no ACSL
  contract syntax and the lowered C carries no contracts to translate. E-ACSL
  is not delivered: `--runtime` reports `UNSUPPORTED` from the Frama-C adapter
  (the pinned Ubuntu package ships no `e-acsl-gcc.sh` runtime driver, and C+
  has no source annotation mapping), and from the ESBMC adapter.
* The model covers `__cplus_bounds_check`, `cplus_check_bounds`,
  `cplus_check_ptr_formation`, `cplus_check_nonnull`, the allocation registry
  passthroughs, `__cplus_checked_size_mul` and the checked signed add/sub/mul
  helpers. The checked div/rem/shift/narrow helpers, the float-to-int helper
  and the exception-runtime entry points are **not** modelled; a program
  needing them reports `UNSUPPORTED` (see `narrow_runtime.cp`).
* The checked-arithmetic helpers appear in the emitted prelude but the current
  rewriter does not route ordinary expressions through them, so overflow in
  safe mode is a front-end diagnostic rather than a runtime check.
* Eighteen rows over small programs say nothing about C+ as a whole, and
  nothing here verifies the C+ compiler itself.

## Frama-C Eva coverage review (issue #383 round 2)

The manifest is a regression harness for the adapter plus a small corpus of
alarm classes, not a verification of C+.

**Alarm classes the corpus exercises:**

| Alarm class | Rows |
| --- | --- |
| C+ array-bounds assertion (`__cplus_bounds_check`) | `arrays_oob.cp`, `multi_function_oob.cp` |
| C+ non-null assertion (`cplus_check_nonnull`) | `pointer_null.cp`, `struct_pointer_null.cp` |
| C+ pointer-formation assertion (`cplus_check_ptr_formation`) | `pointer_arithmetic.cp` (pass), `pointer_oob.cp` (alarm) |
| C+ checked arithmetic model (`__cplus_checked_*`) | `narrow_runtime.cp` (narrowing), `checked_div_zero.cp` (zero divisor), `checked_shift_ok.cp` (in range), `checked_size_add_overflow.cp` (size overflow) |
| C+ index guard and resource-borrow model (`cplus_check_index`, `cplus_resource_check_borrow`) | `check_index_oob.cp` |
| C+ front-end rejection (no Eva run) | `heap_uaf.cp` safe |
| Dangling pointer / use-after-free (legacy C) | `heap_uaf.cp` legacy |
| Signed integer overflow (legacy C) | `signed_overflow.cp` |
| Uninitialized read (legacy C) | `uninitialized_read.cp` |
| Division by zero (legacy C) | `division_by_zero.cp` |
| Out-of-range / NaN float-to-int conversion | `float_to_int.cp` |
| In-bounds and defined-behaviour controls | `arrays_safe.cp`, `heap_lifetime.cp`, `struct_array.cp`, `multi_function.cp`, `unsigned_wrap.cp` |
| Unmodelled runtime entry point (must be `UNSUPPORTED`) | `exception_raise.cp` (exception lowering), `dangling_check.cp` (live-allocation side table) |

**What the rows prove:** Eva raises (or does not raise) an alarm of the named
class for these 24 small programs under the pinned Frama-C 25.0-beta and the
modelled C+ runtime checks, including interprocedural bounds propagation into a
callee (`multi_function_oob.cp`). It also proves the adapter maps each Eva
outcome (PASS / FAIL / REJECTED / UNSUPPORTED) to the manifest expectation.

**What the rows do not prove:**
* They are alarms about *possible* errors, not counterexamples or proofs; a
  `PASS` is absence of an alarm in Eva's analyzed scope under
  `-eva-no-alloc-returns-null` and unconstrained external calls.
* Alarm classes that no row exercises: signed overflow in safe mode, invalid
  shifts, floating-point overflow, pointer arithmetic through struct/array
  members, leaks, termination, data races, and anything in the C+ compiler
  itself.
* Programs that reuse a C+ runtime entry point without a model report
  `UNSUPPORTED`; the row count of such helpers is not exhaustive.
* Pointer bounds inside callees that receive a plain pointer parameter are not
  runtime-checked by the current lowering (the length is unknown), so those
  rows say nothing about dynamic pointers.
* Only single-TU programs with one `main` are checked; multi-TU linking,
  function pointers and libraries without models are outside the corpus.
* The model asserts the abort condition of each entry point but does not verify
  that C+'s check itself matches the language specification.

**Proof boundaries (exact scope of an Eva result):**

* **Exception lowering is unmodelled.** `try`/`catch`/`throw` lowers to
  `cplus_exception_enter`, `cplus_exception_raise`, `cplus_exception_pop`
  and friends; a program that reaches any of them is `UNSUPPORTED`
  (`exception_raise.cp`), never `PASS`.
* **The live-allocation side table is unmodelled.** `cplus_check_live`,
  `cplus_release`, `cplus_register_allocation`, `cplus_realloc_registered`
  and `cplus_free_registered` are not represented as a table; the register /
  realloc wrappers return their pointer argument and the free wrapper calls
  `free()`. Registry-only aborts (tracked double free, dangling live query)
  are therefore outside the model and `cplus_check_live` is `UNSUPPORTED`
  (`dangling_check.cp`). Front-end ownership analysis, not Eva, covers those.
* **Unknown-length callee pointer bounds.** A callee taking `T *p, size_t n`
  lowers `p[i]` to a check against the caller-supplied `n`; Eva proves only
  that this declared bound holds. It does not know the real allocation extent
  behind `p`, so it cannot prove the length argument is truthful.
* **Checked arithmetic helpers are modelled, but the model is not a proof of
  the helper implementation.** It asserts the documented abort condition of
  add/sub/mul/div/rem/shift/narrow/f2i and the size helpers, and mirrors their
  defined-result behaviour. Any divergence between model and
  `runtime/cplus_runtime.c` would make the model unsound, and the model does
  not verify that C+'s chosen checks match the language specification.
* **Single translation unit, single `main`.** Multi-TU linking, ABI manifests,
  ownership sidecars and function pointers resolved at link time are not part
  of the Eva run.
* **Everything else remains plain C.** Overflow, aliasing, pointer arithmetic
  inside lowered expressions, logging/print/scan entry points, mutex/TLS and
  all standard-library behaviour are analyzed only as far as Eva's own C
  semantics and standard-library models go.
* **PASS is not an ACSL proof.** Eva is a sound abstract interpreter, so
  absence of alarms is evidence for the analyzed scope under
  `-eva-no-alloc-returns-null` and unconstrained external calls, not a whole
  program proof; a FAIL alarm may be a false positive.

## Frama-C WP evaluation (decision: not implemented)

WP proves ACSL contracts. The lowered C+ output carries **no contracts**, and
C+ has no source-level contract or annotation syntax. A sound WP integration
would need all of the following, none of which exists today:

1. A C+ contract surface (pre/postconditions, loop invariants, assigns/frame
   clauses, memory-separation predicates) with a defined semantics relative to
   C+ ownership and bounds checks.
2. A translation that preserves contracts across the rewriter: any contract
   must be restated over the lowered C+ runtime checks (`__cplus_bounds_check`,
   `cplus_check_nonnull`, pointer formation) and the modelled runtime, and the
   ownership/RAII transformations must keep their proof obligations.
3. Loop invariants and termination measures for every loop WP must analyze,
   plus a memory model for the heap (WP's typed memory model vs. C+ malloc
   tracking).
4. Contracts on the C+ runtime helper model and a trusted specification for
   any unmodelled helper. Synthesising postconditions from the lowered
   implementation would be tautological and prove nothing about C+ safety.

That is a language-feature effort (explicitly out of scope under `AGENTS.md`'s
stabilization guardrail), not a backend wiring change. **Decision: do not
implement WP in this round or speculatively; keep Eva as the delivered Frama-C
backend, report WP as not delivered, and revisit only if a C+ contract syntax
is specified first.**

## CI

The orchestrator's status, report and exit-code contract is checked with stub
tools (`verify_cli_test.sh`), so CI tests it without any verifier installed.
The only step that runs a real external tool is the ESBMC corpus step below.

The `macos-arm64-cplus` job runs this suite as a separate step: it tries to
download ESBMC 8.9 and install `llvm@21`, and **skips with exit 0** when either
step fails (no network, changed asset name, brew problem). It fails only when
the tool is genuinely available and a row disagrees with its expectation — the
job therefore reports a real regression or a real skip, never a false green.
