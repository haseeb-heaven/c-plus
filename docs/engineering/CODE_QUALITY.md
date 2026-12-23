# Code quality in C+

Engineering judgement for this codebase, distilled from the vendored rule sets
in [`rules/`](rules/README.md). It exists to settle the arguments that come up
while changing a lowering front end — not to add a second set of policies.

**Scope.** The five non-negotiable guardrails live in [`AGENTS.md`](../../AGENTS.md)
and are not restated here. That file is the source of truth; this one only
explains how to make the design decisions it does not cover. If the two appear
to disagree, `AGENTS.md` wins and this file needs a fix.

## Deep modules, small public surfaces

This repository is a source-to-C lowering front end: rewrite, check, lower,
then hand the result to a host C compiler. Almost every module in `compiler/`
hides a body of knowledge — array extents, non-null obligations, where cleanup
obligations go — that call sites must never re-derive.

The headers already show the shape worth keeping: `compiler/Sema/NonNullCheck.h`
is nine lines exposing one function, `StaticBoundsCheck.h` is 41 lines over
roughly 7.8k of implementation, `AstSafetyCheck.h` is 19 over roughly 10k, and
`Driver.h` keeps a 2.3k-line driver behind 119 lines. A new pass should look
like that — the header says what a caller must know, the `.cpp` carries
everything the caller should not. In `compiler/Sema`, `compiler/Analysis` and
`compiler/Driver` that means:

- A pass takes what it needs (source text, the facts it analyses, a
  `DiagnosticEngine`, a filename), not the driver's option struct or pipeline
  state. The existing pass signatures are the pattern.
- New public surface is a new obligation. Keep a helper in its `.cpp` until a
  second caller exists, and when an interface must grow, grow the knowledge
  behind it rather than widening the signature: one added parameter is reader
  burden at every call site, an internally smarter pass is none.

`compiler/Analysis/OwnershipAnalysis.h` is the counter-example to learn from,
not to imitate: its `FunctionEffect` struct carries eight scalar effects plus
three argument-index fields, then a second, "precise v2" representation of
several of the same facts, kept only so existing diagnostics stay unchanged.
That constraint is honestly documented, but the interface now holds two answers
to one question. Do not add a third; use the precise lists for new logic, keep
the rendered diagnostic text stable, and leave the migration legible.

## One term per concept

The compiler's diagnostics and tests are its user interface, so a drifting noun
becomes a drifting interface. The repository already has a working vocabulary;
use it instead of inventing near-synonyms, and before adding a noun to a
diagnostic, struct or test comment, grep for the concept first.

- **cleanup obligation** — the scope-exit action a `resource`/`managed` binding
  creates, recorded and discharged in `compiler/Sema/RaiiLowering.cpp`. An
  explicit destructor call *discharges* an obligation; it does not "cancel",
  "suppress" or "consume" one.
- **binding** — a name introduced by a declaration, as opposed to a value, a
  handle or a variable at use sites.
- **lowering** / **rewrite** — the source-to-C transformation and the token-level
  step inside it. Not interchangeable with "transpile" or "compile".
- **diagnostic category** — the stable string a diagnostic is filed under, e.g.
  `CPLUS-SAFE-FFI` in `compiler/Analysis/OwnershipAnalysis.h`. Categories are
  contract; their prose is not.
- **policy container** — a standard-library container held by a C+ class, as in
  `tests/cases/class_stl_field.cp`.

## Local reasoning over clever lowering

Lowering is text rewriting, so the invariants a pass relies on are local — token
order, what has already been rewritten, which annotations were emitted. Any
construct that makes a reader hold two scopes of reasoning at once (a generic
visitor hierarchy, a tagged union of rewrite modes threaded through twelve
functions, a callback registered far from where it fires) makes the pass
unmaintainable however elegant the abstraction looks. Prefer the shape where a
maintainer answers "what does this change for input X?" by reading one function:
`NestingDepth`, `#line` bookkeeping, and lowering order are exactly the facts
that must be visible in place rather than inferred from a dispatch table.

When a pass reaches for a helper cleverer than its callers, turn the question
around: does this make the *pass* simpler, or only this one call site shorter?

## Tests through the observable surface

A lowering front end has four observable surfaces, and every one of them is a
fixture convention already in the repository:

| Surface | Convention |
| --- | --- |
| Program stdout | `tests/cases/<name>.c` or `.cp` + `<name>.expected` |
| Diagnostic text | `tests/compile_fail/<name>.c` + `<name>.err` (message substring) |
| Runtime failure | `tests/runtime_fail/<name>.c` + `<name>.exit` (default 134) and `.stderr` |
| Generated C | `--emit-c`, to inspect what a lowering pass produced |

Write tests against these, not against internal helpers: a test on a private
function's output pins an implementation detail and turns a behaviour-preserving
refactor into a test rewrite, while a test that compiles a program and compares
stdout survives that refactor untouched — which is the whole point.

Name fixtures after the behaviour they protect, and after the issue when there is
one (`raii_explicit_drop_once.cp` for #288). Let the case comment state the
invariant in the repo's vocabulary — "the automatic cleanup obligation of the
binding is discharged by the call instead of being replayed on a zeroed handle"
— because that comment is where the next reader learns what the fixture protects.

`tests/run_tests.sh` already models the honesty this needs: a known, documented
limitation is reported as a GAP, counted separately, never counted as a pass.
Keep that distinction. A case that cannot pass today is a recorded gap, not a
loosened expectation.

## No speculative abstraction

Build the abstraction the current caller needs. A seam with exactly one adapter
is a hypothetical seam: a layer of indirection a reader must cross today in
exchange for a second implementation that may never arrive. Reject, unless a
second caller exists in the same change, an interface class with one
implementation, a `std::function` hook nobody plugs, template parameters over a
backend choice that has one backend, and "pluggable" pass registries. Working
Effectively with Legacy Code's seam advice still applies, but a seam earns its
place by making behaviour observable to a test *now* — that test is the second
caller.

Generality is warranted only where an external dependency already exists: the
host C compiler, Clang's AST for the safety checks, and the contract JSON in
`compiler/Analysis/libc_contracts.json`. Those boundaries exist for an observed
reason; keep them narrow rather than widening them for a feature nobody asked
for.

## Refactors separated from behaviour changes

In a lowering pass, "behaviour-preserving" has a precise meaning: for every
input program, the emitted C is byte-identical and every diagnostic is
word-identical. That is checkable, and it should be checked:

```sh
# before the refactor, for every fixture that exercises the pass
./build/c+ --emit-c /tmp/before/<name>.c tests/cases/<name>.c
# run the same command into /tmp/after after the refactor, then
diff -r /tmp/before /tmp/after
```

A commit that mixes restructuring with a diagnostic rewording, or with a
lowering fix that changes emitted C for *any* fixture, can no longer say which
change caused which effect — including in a bisect months later. Land the pure
restructuring first with emitted C unchanged, then the behaviour change with its
fixture, each commit stating what is preserved and what is meant to change.

## What this file deliberately leaves out

Release readiness and operational failure semantics belong to
[`rules/release-it.md`](rules/release-it.md) and become binding when the online
compiler API lands; data-handling questions for that service belong to
[`rules/designing-data-intensive-applications.md`](rules/designing-data-intensive-applications.md).
The DDD and enterprise-pattern books in `rules/` are indexed but carry little
decision pressure in a compiler; do not import their vocabulary.
