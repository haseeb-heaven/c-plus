# Independent verification with ESBMC (issue #285)

An opt-in bridge that hands **lowered C+** (`c+ build --emit-c`) to
[ESBMC](https://esbmc.github.io), an independent bounded model checker, and
compares its verdict with a written expectation for each case. The point is
evidence about the C+ safety story from a tool that is not the C+ compiler.

Nothing here runs as part of `tests/run_tests.sh`, `ctest`, or a C+ build. A
missing verification tool skips; it never fails the normal suite.

## Why the lowered C, and which lowered C

`c+ check --emit-c` and `c+ build --emit-c` do not emit the same program: only
`build` writes the safety instrumentation (`__cplus_bounds_check`,
`CPLUS_NONNULL`, allocation registration). The runner therefore always lowers
with `c+ build -c --emit-c`, which stops before linking so programs can call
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

Frama-C is **not** available on this machine and is not wired up: Homebrew has
no `frama-c` formula, and the only supported install path is an opam switch that
builds OCaml and Frama-C from source (opam is not installed here either). See
the feasibility notes in issue #285 for the versioned install recipe.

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
`c+ build -c --emit-c`, requires both the tool and its adapter in
`tools/verify/backends/`, and reports `UNAVAILABLE` with exit code `3` when
nothing is installed. The ESBMC adapter is `tools/verify/backends/esbmc.sh`;
the **Frama-C backend is NOT AVAILABLE in this environment** — no adapter is
shipped, so Frama-C is discovered but always reported `UNAVAILABLE`.

## Known limitations

* No Frama-C Eva/WP/E-ACSL backend, no ACSL contract mapping, and no runtime
  instrumentation builds. Only the ESBMC half of issue #285 is implemented;
  `c+ verify --backend frama-c` reports `UNAVAILABLE`, and `--runtime` reports
  `UNSUPPORTED` from the ESBMC adapter.
* The model covers `__cplus_bounds_check`, `cplus_check_nonnull`, the
  allocation registry passthroughs, `__cplus_checked_size_mul` and the checked
  signed add/sub/mul helpers. `cplus_check_bounds`,
  `cplus_check_ptr_formation`, the checked div/rem/shift/narrow helpers and the
  float-to-int conversions are **not** modelled; a program needing them reports
  `UNSUPPORTED` (see `pointer_arithmetic.cp`).
* The checked-arithmetic helpers appear in the emitted prelude but the current
  rewriter does not route ordinary expressions through them, so overflow in
  safe mode is a front-end diagnostic rather than a runtime check.
* Nine rows over small programs say nothing about C+ as a whole, and nothing
  here verifies the C+ compiler itself.

## CI

The orchestrator's status, report and exit-code contract is checked with stub
tools (`verify_cli_test.sh`), so CI tests it without any verifier installed.
The only step that runs a real external tool is the ESBMC corpus step below.

The `macos-arm64-cplus` job runs this suite as a separate step: it tries to
download ESBMC 8.9 and install `llvm@21`, and **skips with exit 0** when either
step fails (no network, changed asset name, brew problem). It fails only when
the tool is genuinely available and a row disagrees with its expectation — the
job therefore reports a real regression or a real skip, never a false green.
