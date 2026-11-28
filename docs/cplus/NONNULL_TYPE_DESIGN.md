# Non-null by default in C+: feasibility and staged design

**Status:** design record only. No compiler feature is implemented by this
document. All capability statements below are from probes or source inspection
at the base recorded here; nothing is inferred from a successful build.

**Scope / provenance:** isolated worktree `/tmp/nonnull_design`, branch
`nonnull_design`, base commit `4e97dcef8f113f6ddea8b6164ca2b1c0d534025b`
(2026-11-29). No push, merge, or compiler source change is part of this work.
Probes use the prebuilt driver
`/Users/haseeb-mir/Documents/Code/Cpp/c-plus-stdlib/build-alpha/c+`,
SHA-256 `3664b5d0a9a60b730697d26fe998b5e64eb6b20987f06fba475f4cb65f3951fa`,
reporting `C+ 0.2.0` / `Backend: host Clang/LLVM`. The full test suite was
**not** run; no new pass was compiled. Treat results as data.

## 1. The proposal (recorded as given)

Make non-null the default for primitives, structs, classes, references, raw
pointers, containers, parameters and returns; spell explicit nullable as
`T*?` (or `std::optional<T>`); have the compiler enforce it; add two
compatibility modes (existing C/C++ vs new strict "C+"); and encode nullability
in the **type system**, not in runtime checks.

## 2. What the compiler actually accepts (measured)

Command for every row unless noted:
`build-alpha/c+ check --default --sanitize=none <probe>.cp`. Output is trimmed
to the first diagnostic; `rc` is the driver exit status.

| # | Probe source (whole translation unit body) | Observed result | rc |
| --- | --- | --- | --- |
| P0 | `int main(void){int x=1; int *p=&x; return *p-1;}` | `check: ... ok` | 0 |
| P1 | `int* p = 0;` | `check: ... ok`, **no nullability diagnostic** | 0 |
| P1s | P1 with `--strict --sanitize=none` | `check: ... ok`, still no diagnostic | 0 |
| P1l | P1 with `--legacy-c` | `check: ... ok` | 0 |
| P2 | `int*? p;` | `error: expected identifier or '('` at `?`; `use of undeclared identifier 'p'` | 1 |
| P3 | `int x=1; int& r = x;` | `error: expected identifier or '('` at `&`; `use of undeclared identifier 'r'` | 1 |
| P4 | `std::optional<int> o;` | `use of undeclared identifier 'std'`; `expected ';' after expression`; `expected expression`; `use of undeclared identifier 'o'` | 1 |
| P5 | `int* p = nullptr;` | `[CPLUS-FFI] C23 nullptr is not supported; use NULL` | 1 |
| P6 | `class User { public: int id; };` | `error: type name requires a specifier or qualifier` at `public:`; `expected expression` | 1 |
| P7 | `class User { int id; };` | `check: ... ok`; `--emit-c` yields `struct User { int id; };` + `typedef struct User User;` | 0 |
| P8 | `int* p = 0; return *p;` | `[CPLUS-SAFECC] definite null dereference of 'p'` and `[CPLUS-LIFETIME] null pointer dereference` | 1 |
| P9 | `#define cplus_nullable` then `cplus_nullable int* p = 0;` | `check: ... ok` — accepted, but the token has **no meaning** | 0 |
| P10 | `__attribute__((annotate("cplus_nullable"))) int* p = 0;` | `check: ... ok` — Clang accepts the attribute; nothing consumes it | 0 |

Additional observation: `#include <stddef.h>` + `int* p = NULL;` is accepted
(rc=0) in default mode. Existing protection is at the **use site**: P8 is
diagnosed at `*p`, not at the `= 0` assignment in P1.

## 3. Why the full proposal is not implementable as described

Architecture findings (source inspection, `compiler/` at this base):

* C+ is a **source-to-C rewriter**, not a new type system. `SemaCPlus.h` states
  C+ syntax is recognised by "source-level rewrites performed *before* Clang
  sees the buffer"; `rewriteCPlusSource` lexes tokens and lowers them to
  annotated C, then Clang/LLVM compiles that C. The backend is C
  (`-std=gnu17`, `-std=gnu89` under `--legacy-c`), not C++.
* `Sema/CPlusLexer.h` token kinds are only `Identifier, Number, StringLit,
  CharLit, Punct, Comment, Whitespace, EndOfFile`. There are no type or
  qualifier tokens, and no rewrite rule for `?` as a type qualifier (P2).
* `LangFeatures.h` defines exactly `resource, class, owned, managed, move,
  borrow, cplus_new, self, cplus_dealloc` and modes `Safe`/`LegacyC`. There is
  no nullable, optional, `?`, reference or non-null keyword.
* No C++ references (P3), no `std::` namespace or templates (P4), no `nullptr`
  (P5, explicitly rejected), no C++ access specifiers (P6). `stdlib/bool.hp`
  already documents `nullptr` as unsupported and directs callers to `NULL`.
* Containers are value wrappers over `void *` handles with concrete element
  types (`stdlib/cplus_stl/vector.hp` is `int`-specialised). The only
  type-parameterisation mechanism is macro token-pasting
  (`stdlib/stl/assoc_api.hp`: `prefix##_##T##_##U##_##P`). There is no
  `optional<T>` in C+ sources; the `std::optional` in
  `Analysis/OwnershipAnalysis.cpp` belongs to the **host compiler's** C++.
* `nullableArgs` / `optional` in `Analysis/libc_contracts.json` are metadata
  describing external libc functions, not a source-level nullable type.
* Existing null handling is either flow-sensitive analysis
  (`Sema/AstSafetyCheck.cpp`: `nullVars_`, `isNullConstant`, definite null
  dereference) or **runtime instrumentation**: `CPlusRewriter.cpp` recovers
  unguarded `*p` / `p->f` / `p[i]` sites and injects
  `cplus_check_nonnull(...)`. This is a check at use, not a property of a type.

Consequences:

* A real `T*?` qualifier or a non-null-by-default pointer type requires Clang
  Sema/AST changes (an out-of-tree fork) or a new frontend. The current
  rewriter cannot make Clang parse `?` or propagate a qualifier through
  assignments, calls, casts, fields, returns and containers.
* "Non-null by default" would silently change the meaning of every existing C
  declaration (`int* p;`); the proposal also requires existing C/C++ meaning
  to be preserved. These two goals conflict unless the new rule is a separate
  opt-in mode.
* Repository rule 5 forbids changing `sizeof`/`alignof` of C structs, unions
  or raw pointers, so nullability cannot be stored in the pointer
  representation. Any metadata must stay out-of-band.

**Finding:** full Rust-style nullability is **NOT_IMPLEMENTED and not achievable
here without a compiler rewrite**. The four items in §4 are achievable.

## 4. What IS achievable now

### (a) Static diagnostic pass for obvious null assignments — opt-in strict mode

Add a pass that reports assignments/initialisers/returns whose RHS is an
obvious null constant (`0`, `NULL`, `(void*)0`) for a pointer-typed target
binding, parameter or return. Two viable insertion points, both existing:

* token-level, beside `checkLexicalPointerSafety` in `CPlusRewriter.cpp`
  (runs from `rewriteCPlusSource` on every TU); or
* AST-level, in `checkAstSafety` / `TypeChecker::run`, which already have
  Clang types and the `nullVars_` flow state.

Gating: a new explicit flag (proposed `--nonnull-strict`), combined with the
existing `--strict`; **off** in `Mode::Safe` default and `Mode::LegacyC`.
Diagnostics use a new code, e.g. `[CPLUS-NONNULL]`, and never suppress existing
diagnostics (repository rule 4). Honest limits: this is a syntactic/heuristic
check, not a type discipline — unknown initialisers, values from external
functions and casts are false negatives; intentionally-null out-parameters are
false positives unless annotated (item b). It must not be advertised as
"nullability in the type system".

### (b) `cplus_nullable` annotation token / macro shims

P9 and P10 show an empty macro and a Clang `annotate` attribute both compile
today as no-ops. Feasible work: add the spelling to `LangFeatures.h::kw`, a
shim macro in `runtime/include/cplus/cplus.h`, and a consumer in the pass from
(a). Until a consumer exists, the annotation is advisory only. Use the
`cplus_` prefix (never `T*?`, which P2 rejects); attach to declarations, not
to the pointer representation, so ABI/layout is unchanged.

### (c) `optional<T>` as a checked `.hp` wrapper

Provide per-type tagged wrappers, e.g. `struct optional_int { int present; int
value; };`, with state-checking `get` helpers and an absent constructor, in a
new `stdlib/cplus_optional.hp`. Generate families with the `assoc_api.hp`
token-pasting macro pattern; this is **not** a template and not
`std::optional`. Absence is tracked as data in the wrapper and enforced by the
wrapper API; misuse is a runtime/API diagnostic, not a compile-time type error.
No `std::` dependency, no change to C layout rules.

### (d) Compatibility mode added without changing existing meaning

Keep `Mode::Safe` and `Mode::LegacyC` byte-for-byte in behaviour; add a third
opt-in mode (or a flag-gated pass) selected only by the new switch. Under the
existing modes every probe in §2 keeps its recorded result, including
`int* p = 0;` → rc=0. No new reserved keyword may change the meaning of a
valid C identifier; all new spellings use the `cplus_` prefix.

## 5. NOT_IMPLEMENTED / rejected in this design

| Item | Status | Reason from evidence |
| --- | --- | --- |
| `T*?` / `?` type qualifier | NOT_IMPLEMENTED | P2 parse error; no qualifier in lexer/rewriter |
| C++ references `T&` | NOT_IMPLEMENTED | P3 parse error; backend is C |
| `std::optional<T>`, `std::`, templates | NOT_IMPLEMENTED | P4 parse errors; no template facility |
| `nullptr` | REJECTED BY COMPILER | P5 `[CPLUS-FFI]`; use `NULL` |
| `public:` / C++ access control | NOT_IMPLEMENTED | P6 parse errors; C+ `class` lowers to C `struct` |
| Non-null default for all types, params, returns | NOT_IMPLEMENTED | requires whole-language semantic change; conflicts with (d) |
| Nullability encoded and propagated in the type system | NOT_IMPLEMENTED | requires Clang Sema/AST or new frontend |
| Nullability bits in pointers / struct layout | FORBIDDEN | repository ABI rule; P1/P7 layout must not change |
| Runtime-only checks claimed as type safety | NOT CLAIMED | P8 is a use-site check; §4(c) is a wrapper |

## 6. Five-phase staged plan (each gate is exit criteria)

1. **Evidence lock (this document).** Gate: probe table reproducible with the
   pinned driver hash and base commit; every unsupported item listed in §5.
   Exit: doc committed; no compiler change; no push/merge.
2. **Opt-in plumbing.** Gate: `--nonnull-strict` parsed and accepted; no
   diagnostic changes for any existing fixture; a new test asserts
   `sizeof`/`alignof` unchanged for representative C structs and pointers;
   existing `check`/`build` corpus still rc=0. Exit: zero behaviour change
   without the flag.
3. **Obvious-null diagnostics.** Gate: new `tests/compile_fail/` fixtures for
   `int* p = 0;`, `int* f(void){return 0;}`, and a call passing `0` to a
   pointer parameter, each emitting `[CPLUS-NONNULL]` with file:line:column;
   matching `compile_ok` fixtures (initialised from `&x`, guarded paths) stay
   rc=0; no new diagnostics in default mode; existing compile_fail corpus has
   zero regressions. Exit: gate passes only with the flag enabled.
4. **Annotation consumed by the pass.** Gate: `cplus_nullable` suppresses the
   §4(a) diagnostic on an annotated declaration; unannotated still fails; both
   `.c` and `.cp` inputs work; ABI test from phase 2 still passes; shim
   compiles under `--legacy-c`. Exit: documented as advisory annotation, not a
   type qualifier.
5. **Decision gate for checked wrappers / full type system.** Gate for §4(c):
   `cplus_optional.hp` compiles with `c+ check`, present/absent API tests pass,
   `get` on absent is a deterministic failure (not UB), no `std::`
   dependency, and docs state explicitly that this is a wrapper, not a type.
   Full type-system nullability is **not phased for implementation**: starting
   it requires a funded Clang/AST frontend change and a new ABI/semantics
   proposal. Exit at this phase is a written decision, not a shipped feature.

## 7. Reproducing the evidence

```sh
CPLUS=/path/to/build-alpha/c+
$CPLUS --version
$CPLUS check --default --sanitize=none probe.cp
$CPLUS check --strict --sanitize=none probe.cp
$CPLUS check --legacy-c probe.cp
$CPLUS check --default --sanitize=none --emit-c lowered.c probe.cp
```

Nothing in the document body was produced by modifying or rebuilding the
compiler; the proposed pass, annotation consumer and `.hp` wrapper do not
exist at this base and are described as design, not as delivered
functionality.

## 8. Vec-like string collections: template syntax is NOT_SUPPORTED

C++ `vector<string>` (and `std::vector<std::string>`) cannot be written in
this compiler: P4 in section 2 shows `std::` and template arguments are parse
errors, and C+ classes lower to plain C structs with no template facility.
The C+-achievable spelling is the concrete facade `vector_string` in
`stdlib/vector_string.hp`, not a bespoke view-list name.

`vector_string` stores a fixed-capacity inline array of `string` values plus
a bounded byte arena; it performs no `malloc`/`realloc`/`free`. Its API is
`push_back`, `size()`/`len()`, `at(index)`, `first()`, `last()`,
`is_empty()`, `clear()` and `drop()`. `at()` returns a read-only `string`
value that borrows the vector's inline bytes, so it is valid while the
vector lives; bind it to a local before calling `c_str()`, because a method
call on a returned class value is not lowered by the rewriter.

Because a C+ class method must be defined inline and a vector of string
needs `string` to be complete, declaring a `string` method that returns
`vector_string` would create a circular `.hp` include. The rewriter lowers
`text.split_whitespace()` to the free function
`string_split_whitespace(string *)` defined in `stdlib/vector_string.hp`;
the method spelling is unchanged for callers. This is a concrete wrapper,
not template syntax and not a change to the type system. Verification is the
gate `tests/cplus_syntax/run_split_words.sh` and example
`examples/cplus_syntax/C+_064_SplitWhitespace.cp`.
