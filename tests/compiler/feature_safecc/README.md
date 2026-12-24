# Feature: SafeCC-style CFG dataflow verification (issue #180)

Regression suite for the additive compile-time dataflow pass in
`compiler/Sema/StaticBoundsCheck.cpp` (`Checker::checkCfgDataflow`).

The pass is a structured CFG over the C+ token stream:

- `if` / `else` fork the must-fact state and join at the merge point;
- `while` / `for` close a back-edge that is iterated to a fixed point;
- unknown shapes, calls, `switch`, `goto` and address-taking kill facts rather
  than being guessed.

Two findings are provable and therefore rejected:

1. `[CPLUS-SAFECC] definite null dereference of '<name>'` — a pointer is
   `NULL` on *every* path reaching a `*p`, `p->f` or `p[i]` access.
2. `[CPLUS-SAFECC] definite memory leak: allocation held by '<name>'` — a
   raw `malloc`/`calloc` result is still live on *every* function exit path.

Both are compile-time only: no runtime check, pointer representation, struct
layout or C ABI symbol is changed.

## Running

```sh
CPLUS_BIN=/path/to/c+ python3 tests/compiler/feature_safecc/run_suite.py
```

`neg_*` cases must be rejected with the asserted `[CPLUS-SAFECC]` fragment;
there is deliberately no fallback to the older `[CPLUS-LIFETIME]` null-deref
diagnostic, so a case that only trips the lifetime pass fails the suite.
`pos_*` cases must compile cleanly. The suite uses `c+ -fsyntax-only --sanitize=none`
only — no build, network, game assets or live injection.

A second, additive implementation of issue #180 lives in
`compiler/Sema/AstSafetyCheck.cpp` (`SafetyVisitor::runCfgSafetyDataflow`).
It builds a real `clang::CFG` for each function body and runs:

- a forward must/may lattice over lock and ownership state (join = intersection
  for must facts, union for may facts, iterated to a fixpoint over the CFG),
  used to suppress false double-free diagnostics on mutually exclusive arms and
  to report `[CPLUS-CFG] conditional ... leak` findings; and
- a backward liveness pass over the same CFG, used to prove that a pointer
  assigned the address of an inner-block local is still live after the block
  ends (`[CPLUS-CFG] ... escapes through pointer ...`).

New findings use the distinct `[CPLUS-CFG]` category so the existing
`[CPLUS-SAFECC]` diagnostics and their wording stay byte-compatible. Cases
`pos_double_free_exclusive_goto.c`, `neg_leak_conditional.c`,
`neg_lock_conditional_leak.c` and `neg_escape_inner_block.c` exercise these
paths.

Coverage notes:

- `neg_null_deref_arrow.c` and `neg_null_deref_arrow_join.c` exercise the `->`
  dereference path in `Checker::analyzeFlowRange` (`StaticBoundsCheck.cpp`).
  The join variant proves the fact via the CFG merge, which the lifetime pass
  does not model.
- `pos_sizeof_star_no_eval.c`, `pos_sizeof_subscript_no_eval.c` and
  `pos_sizeof_arrow_no_eval.c` exercise `Checker::flowInsideSizeof` for
  `sizeof *p`, `sizeof(p[0])` and `sizeof(p->x)` respectively. Each makes `p`
  must-NULL at the `sizeof` so the pass would report a defect if it forgot that
  the operand is unevaluated.
