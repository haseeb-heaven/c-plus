# Vendored engineering rule sets

Task-scoped engineering guidance for agents and humans working in this
repository, vendored unmodified from
[mattpocock/agent-rules-books](https://github.com/mattpocock/agent-rules-books)
(MIT, v0.5 — see [LICENSE-mattpocock-agent-rules-books](LICENSE-mattpocock-agent-rules-books)).

Each file is the upstream `mini` variant of one book's rule set. Per upstream
[`docs/USAGE.md`](https://github.com/mattpocock/agent-rules-books/blob/main/docs/USAGE.md),
`mini` is the version intended to be loaded for one task at a time — as a skill
body or an on-demand rule — rather than as a repo-wide always-on layer. The
`full` variants are reference material and are deliberately absent.

**The repository-specific distillation is [../CODE_QUALITY.md](../CODE_QUALITY.md).**
Read that first; these files are the source material behind it, not a second
set of rules to satisfy.

Two rules for using this directory:

- Load at most one or two files for the task in front of you. Loading the set
  is not a quality improvement; it is context spent.
- These files are upstream prose. Where they disagree with
  [`AGENTS.md`](../../../AGENTS.md) or with observed behaviour of this
  codebase, `AGENTS.md` and the code win.

## Index

| Book | Bias it corrects | Reach for it here when |
| --- | --- | --- |
| [A Philosophy of Software Design](a-philosophy-of-software-design.md) | Working code, small pieces, and extra layers do not make a design simple when they raise cognitive load or leak knowledge. | Adding or changing a module in `compiler/Sema`, `compiler/Analysis` or `compiler/Driver`: is the new public function narrower than the knowledge it hides? |
| [Clean Architecture](clean-architecture.md) | Details must not become the architecture; dependencies point inward and volatile mechanisms stay replaceable. | Deciding what belongs in the driver versus a pass, or whether the front end may learn about the host C compiler, temp files or CLI flags. |
| [Clean Code](clean-code.md) | Working code is not automatically clean code. | Reading a pass file that has grown past a few thousand lines (`CPlusRewriter.cpp`, `AstSafetyCheck.cpp`) before adding to it. |
| [Code Complete](code-complete.md) | Construction quality is not accidental; a clever idiom is not finished construction. | Writing `runtime/`, `libc/` or `stdlib/` code: routine size, defensive checks, naming, error paths. |
| [Designing Data-Intensive Applications](designing-data-intensive-applications.md) | Data behaviour is not local, ordered, fresh, and exactly-once just because it looks that way. | Designing any state the planned online compiler API (#291) keeps — jobs, queues, caches, timeouts — or persistence in `website/` and `apps/`. |
| [Domain-Driven Design](domain-driven-design.md) | Domain behaviour, code, tests and team language must stay aligned inside explicit boundaries. | Naming a C+ surface concept, or deciding whether two existing terms mean the same thing. |
| [Domain-Driven Design Distilled](domain-driven-design-distilled.md) | Model the business capability and the local language before the tactical patterns. | Rarely. Only when a new subsystem boundary needs agreeing on before code exists. |
| [Implementing Domain-Driven Design](implementing-domain-driven-design.md) | Practical modelling is not renamed CRUD; keep invariants small and translate at boundaries explicitly. | Rarely. The translation layer between C+ source syntax and lowered C is the closest analogue. |
| [Patterns of Enterprise Application Architecture](patterns-of-enterprise-application-architecture.md) | Do not invent architecture per feature, and do not let the framework or schema choose the design. | The service layer and packaging (`packaging/`, `scripts/`) where a process boundary is being introduced. |
| [Refactoring](refactoring.md) | Refactoring is behaviour-preserving work in small steps, not a rewrite or a hidden feature change. | Before and during any structural change to a lowering or checking pass, where output must stay byte-identical. |
| [Refactoring.Guru](refactoring-guru.md) | Refactoring is a smell-driven treatment with verification and a stop condition, not general cleanup. | A pass or helper has accumulated a specific smell and you need a named, small technique instead of a rewrite. |
| [Release It!](release-it.md) | A passing happy path is not production readiness. | The compiler API service, its timeouts and resource limits, and anything that ships to users (`packaging/`, release gates). |
| [The Pragmatic Programmer](the-pragmatic-programmer.md) | Do not optimize for the local edit; own the outcome and prove assumptions early. | General change work, and whenever a "quick" fix spans more than one subsystem. |
| [Working Effectively with Legacy Code](working-effectively-with-legacy-code.md) | Gain control before improving design: understand current behaviour, protect it, then cut the smallest useful seam. | Touching `compiler/Sema/*` code that has little or no fixture coverage, where the first job is a seam that makes the behaviour observable. |

## How the set maps onto this repository

The compiler is a source-to-C lowering front end: it rewrites, checks, lowers
and then hands the result to a host C compiler. That shape decides which books
carry real decision pressure here.

- **Compiler passes → deep modules and information hiding.** Every pass owns a
  body of knowledge (array extents, non-null obligations, cleanup obligation
  placement) that call sites must not re-derive. Philosophy of Software Design
  and Clean Architecture are the load-bearing pair; `CODE_QUALITY.md` states
  how they apply to specific headers.
- **Lowering and diagnostics → Refactoring, Refactoring.Guru, legacy code.**
  Lowering is the part of this codebase where a change can silently alter
  generated C for programs nobody in the room has tested. Behaviour-preserving
  discipline and a seam-first approach are the relevant skills.
- **Runtime and stdlib → Code Complete, Pragmatic Programmer.** C-level
  construction quality, error paths and defensive checks are decided here, and
  most defects that reach users are constructed in this layer.
- **API service and release gates → Release It!, DDIA.** The online compiler
  API executes untrusted programs, so failure semantics, demand limits and
  isolation are design inputs, not hardening work after the fact.
- **The three DDD books** have the least to say about a compiler and the most
  to say about vocabulary. Use them as a tie-breaker when naming, not as a
  modelling method to impose on a codebase that is not domain-shaped.

## Provenance

Vendored from `mattpocock/agent-rules-books` v0.5 (released 2026-05-04) on
2026-12-23. The files are byte-identical to the upstream `<book>/<book>.mini.md`;
only the provenance note in the licence file was added. Upstream is MIT
licensed; the copyright holder named in the licence is the author of the rule
sets.
