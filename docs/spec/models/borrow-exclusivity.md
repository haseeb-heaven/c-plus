# Borrow and exclusivity model

Non-normative companion to
[the language specification](../cplus-0.3-spec.md) §6. It records what C+
enforces about borrows and alias exclusivity today, the model those rules
approximate, and what a checker that enforced the model would need. Normative
requirement ids (`OWN-*`) live in the specification; this page never widens
them.

## 1. What is enforced today

Every item is a diagnostic already in the compiler; the command column is the
reproduction used when this memo was written.

| Rule | Diagnostic | Where | Observed |
| --- | --- | --- | --- |
| Two arguments naming the same object (by `&x`, or by pointer aliases in the same alias class) to a callee that writes through both parameter slots | `[CPLUS-BORROW] exclusive mutable borrow violated: arguments 0 and 1 both borrow the same object passed to '<f>'` (STRICT: error, DEFAULT: warning, fatal under the default warning policy) | `compiler/Sema/AstSafetyCheck.cpp`, the `paramWriteSlots_` loop | rejected: `both(&x, &x)` |
| Borrow used after its owner was destroyed | `borrow '<b>' of '<r>' is used after that resource was destroyed` | same file | rejected |
| Borrow returned or stored past its owner's frame | `cannot escape the function` / stack-escape summaries | same file, `returnBorrowOwner_` | rejected (`tests/compile_fail/borrow_escape.c`) |
| Borrow crossing a move | `borrow of '<p>' cannot cross a move` | same file | rejected |
| Same object passed to two threads without synchronisation | `[CPLUS-BORROW] unsynchronized shared state passed to multiple threads` / `stack borrow passed to thread` | same file | rejected (STRICT) |
| Write through a pointer that aliases a `const` object | `cast discards const qualifier …` | same file | rejected |
| Live allocation overwritten, interior alias of a released block, use after move, double release | `CPLUS-OWNER` / `CPLUS-LIFETIME` diagnostics added under #289 | same file, `StaticBoundsCheck.cpp` | rejected |

The exclusivity rule is deliberately narrow: it fires when **one call** receives
the same object twice through address-of arguments and the callee is known to
write through both slots. Two *separate* calls that write through aliases are
accepted, and a pointer argument passed twice is accepted:

```c
/* rejected: exclusive mutable borrow violated */
both(&x, &x);
/* accepted today: same object as two pointer arguments */
fill(p, p);              /* void fill(int *dst, int *src) { *dst = *src + 1; } */
/* accepted today: two calls, aliases of one allocation */
write_first(p); write_second(q);   /* int *q = p; */
```

## 2. The model

For the tracked subset only (resource values and `managed` allocations, §6.1):

- **Owner** — a binding that holds a tracked value. Ownership is unique: at most
  one binding owns a value at a time (`OWN-2`, `OWN-5`).
- **Borrow** — an expression that designates a tracked value without taking
  ownership: `&x`, or a pointer value that refers to the same object (a copy, an
  interior pointer, an integer round-trip, a struct field).
- **Alias class** — the set of bindings that designate the same object at a
  program point. C+ already computes one (`aliasGroups_`, allocation identity
  `varAllocIdentity_`).
- **Mutable borrow** — a borrow the program may write through. A call borrows
  mutably through parameter slot `i` when the callee writes through it
  (`paramWriteSlots_` for defined callees, `libcEffect().writeArgs` for
  contract-known libc functions).
- **Lifetime of a borrow** — the program points between its formation and its
  last use. A borrow ends when its owner is released, moved or destroyed.

The three rules the model states:

- **B-1 (exclusivity).** Two mutable borrows of the same object may not
  overlap, and a mutable borrow may not overlap a shared borrow. C+ enforces
  only the single-call instance of this rule today (row 1 above).
- **B-2 (temporal validity).** A borrow may not be used after its owner was
  released, moved or destroyed. This is the part C+ enforces most completely
  (the `CPLUS-LIFETIME` / `CPLUS-OWNER` rules above).
- **B-3 (escape).** A borrow may not outlive the frame that owns the object.

Everything outside the tracked subset is plain C and carries no rule; the
model is about the tracked subset only.

## 3. What a checker would need

Already present in the analysis:

- alias equivalence between names (`aliasGroups_`), allocation identity across
  copies, globals and integer round-trips;
- write-effect facts for defined callees (`paramWriteSlots_`) and for
  contract-carrying libc functions (`libcEffect().writeArgs`);
- release/move state per name (`releasedVars_`, `movedVars_`), including the
  interior-pointer edge and the moved-parameter summaries added under #289.

Would still be needed for B-1 beyond a single call:

1. **Interprocedural write summaries for callees outside the TU.** A sibling
   input can be summarized (as `freedParameterSlots()` does for frees); a
   callee in a library cannot, so the rule has to stay silent or fail closed.
2. **Write effects for pointer-argument calls.** The same-call rule is
   currently wired to the `&x` form; the pointer-argument branch needs the
   owner key resolved through the alias class (`fill(p, p)` must collapse both
   arguments to one object).
3. **Borrow intervals.** Exclusivity between *separate* statements needs a
   local lifetime for each borrow (how long a pointer is kept before its last
   use). Today the analysis is per statement; there is no measure of "still
   borrowed".
4. **Escape facts for address-taken locals.** Partial today (`addressTakenVars`,
   `stackFieldOwner_`); a full rule needs every path by which a pointer value
   leaves the frame, including struct fields and out-parameters.
5. **A declaration of intent for unknown callees.** For a function with no body
   and no contract the checker cannot know whether it writes, takes ownership
   or merely reads. Only a contract (existing JSON contract mechanism) or a
   summary can supply that; guessing produces false rejections.

## 4. Does the model need a language or ABI change?

- **No ABI change.** Borrows are pointer values exactly as in C; the model's
  facts are per-name side facts in the compiler, not metadata in the value.
  Nothing in this memo touches `sizeof`/`alignof` of a C type.
- **No new syntax for a local checker.** Rules B-1 (single-call form, both
  argument shapes), B-2 and B-3 are expressible as diagnostics over existing C
  syntax and the existing analysis state.
- **A full Rust-style checker would need syntax.** Deciding that a borrow ends
  at a particular point, or that a function may borrow shared-but-not-mutable,
  requires the program to state it: a `borrow` operator, `restrict`-like
  annotation or lifetime parameters. Those are language features and are not
  in this model; `LangFeatures.h` still only *names* `borrow`/`cplus_borrow`
  as planned (`OWN-9`).

## 5. Suggested order if this is implemented

1. resolve pointer arguments through the alias class in the existing same-call
   rule (`fill(p, p)`), which closes the observed asymmetry with no new facts;
2. summarize sibling write effects the way sibling free effects are summarized;
3. only then consider borrow intervals, which need a local concept of "borrow
   still live" that the analysis does not have today.
