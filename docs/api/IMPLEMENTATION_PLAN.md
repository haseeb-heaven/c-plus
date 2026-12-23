# C+ Compiler API — staged implementation plan

Status: **proposal, not scheduled.** Issue [#291](https://github.com/haseeb-heaven/c-plus/issues/291).

Sequencing constraint from the owner: this workstream begins **after** the
current bug-fix wave (Agent A #288, Agent B #292, Agent C #290). Only stage 1
touches compiler sources, and it is an additive output mode that requires an
explicit go-ahead; every later stage lives in a new `api/` tree behind a CMake
option that defaults to `OFF`, so the compiler build is unaffected.

Ground rules inherited from the repository: small atomic commits (< 300 lines),
one concern per PR, no new language features or keywords, no weakening of tests,
C ABI untouched, and every claim backed by a command with an exit code.

## Shape of the work

| Stage | PR | Touches | Proves | Size |
| --- | --- | --- | --- | --- |
| 0 | this one | `docs/api/**` | The contract is coherent, versioned and reviewable | docs only |
| 1 | `cli: machine-readable diagnostics` | `compiler/Main.cpp`, `compiler/Driver/*`, `compiler/Diagnostics.*`, `tests/cli/**` | Diagnostics can be consumed without scraping ANSI text | ~150 lines + tests |
| 2 | `api: typed client over the CLI` | `api/core/**`, `api/test/**` | Every JSON field the service will serve maps to a real toolchain observable | ~250 lines + tests |
| 3 | `api: compile service` | `api/server/**`, `api/cmake/**` | `check`/`compile` work with per-request isolation, real limits, and a documented error model | ~900 lines + tests |
| 4 | `api: wasm execution service` | `api/exec/**` | Execution has a reviewable boundary and survives the abuse suite | ~600 lines + tests |
| 5 | `api: auth, quotas, observability` | `api/server/**` | Abuse controls work and logs carry no source | ~400 lines + tests |
| 6 | `api: CI + deployment tutorial` | `.github/workflows/**`, `docs/api/DEPLOYMENT.md` | The contract suite runs on every PR; local dev is one command | ~150 lines |

Each stage is independently revertable: 1 is a CLI flag, 2–5 are additive files,
6 is CI config.

---

## Stage 0 — contract (this PR)

Deliverables: [openapi.yaml](openapi.yaml),
[ISOLATION_AND_THREAT_MODEL.md](ISOLATION_AND_THREAT_MODEL.md),
[CLI_INVOCATION_AUDIT.md](CLI_INVOCATION_AUDIT.md), this plan, and
[README.md](README.md).

Acceptance:

```sh
python3 -c "import openapi_spec_validator" 2>/dev/null || pip install openapi-spec-validator
openapi-spec-validator docs/api/openapi.yaml     # exit 0
python3 docs/api/validate_contract.py            # exit 0, checks refs/enum invariants
```

Proves: the surface, the result model and the threat model are reviewable
without running anything. Does **not** prove any of it is implemented.

## Stage 1 — machine-readable diagnostics in the `c+` CLI

The audit shows there is no structured output mode today: diagnostics are
rendered as colourised text with source snippets on stderr, and the C
compiler's own diagnostics pass straight through to the inherited stderr.

Proposal: one opt-in flag, no behaviour change by default.

```sh
c+ check main.cp --diagnostics-format=json
```

```json
{"schema":"cplus.diagnostics/1","command":"check","input":"main.cp",
 "status":"FAIL","exit_code":1,
 "diagnostics":[{"severity":"error","code":"CPLUS-SAFE-BOUNDS",
                 "message":"constant array index 5 is out of bounds for array of size 4",
                 "file":"main.cp","line":4,"column":12,"help":null,
                 "origin":"cplus_frontend","notes":[]}],
 "backend_log":"","backend_log_truncated":false}
```

Rules that keep it safe to add:

1. **Exit codes are unchanged.** `0` success, `1` diagnostic/usage failure,
   backend failure codes propagated as today.
2. **Human output is unchanged when the flag is absent** — not one byte.
3. With the flag, exactly one JSON object goes to stdout and the human rendering
   is suppressed on stdout (it is still mirrored to stderr, so interactive use
   is not blinded).
4. `code` is derived from the existing `[CPLUS-…]` category tag at serialization
   time, so no diagnostic producer changes and no message text changes.
5. `origin` distinguishes C+ front-end diagnostics from backend ones. Backend
   diagnostics are unstructured text today, so they arrive in `backend_log`
   (head-truncated) with their raw text preserved — `code` stays null. This is
   the honest mapping; pretending the clang output is structured would be
   wrong.
6. Capturing backend stderr requires piping and draining it in the child-wait
   loop (no deadlock at the pipe buffer limit). That is the only non-trivial
   part of the change and deserves its own commit.

Two commits, each under 300 lines:

- `cli: emit C+ diagnostics as JSON --diagnostics-format=json` (front-end
  diagnostics, `code` derivation, JSON writer, human output unchanged).
- `cli: capture backend diagnostics into the JSON record` (pipe/drain, head
  truncation, `backend_log_truncated`).

Acceptance:

```sh
CPLUS_BIN="$PWD/build/c+" sh tests/run_tests.sh            # unchanged pass set
python3 - <<'PY'                                           # JSON parses, 1 object
import json,subprocess
out=subprocess.run(["build/c+","check","tests/cases/bounds_vec.cp","--diagnostics-format=json"],
                   capture_output=True,text=True)
json.loads(out.stdout)
PY
diff <(build/c+ check good.cp 2>&1) <(build/c+ check good.cp --diagnostics-format=json 2>&1) >/dev/null
# expected: differs only by the JSON line, human text still on stderr
```

Proves: the service can obtain structured diagnostics without scraping text, so
stage 3 needs no compiler surgery. Does **not** prove backend diagnostics are
structured (they are not) and does not add a `code` field to `Diag` itself.

Alternative rejected: link `cplus_core` in-process and read
`DiagnosticEngine` directly. Cheaper to write, but it puts a memory-unsafe
parser inside the HTTP server (see the threat model, A3) and `Driver.cpp` keeps
mutable globals (`g_strictSafePaths`, logging state) that make concurrent
in-process use unsafe. Subprocess + JSON keeps the boundary.

## Stage 2 — typed client (`api/core`)

A small typed layer that maps request objects to a `c+` invocation and parses
the stage-1 JSON back into the contract's types, including the mapping decisions
the contract depends on:

| Toolchain observable | Contract result |
| --- | --- |
| exit 0, no diagnostics | `PASS` |
| exit 1, `error`/`fatal` diagnostics | `FAIL` |
| documented flag conflict or unavailable sanitizer/target | `UNSUPPORTED` + `reason` |
| worker killed / crash / budget exhausted | `UNKNOWN` + `reason` |
| spawn failure | infrastructure error (never a verdict) |

The mapping is the product here: it is where `PASS`-vs-`UNKNOWN` mistakes are
made, so it gets a table-driven test over the existing corpora
(`tests/compile_pass`, `tests/compile_fail`, `tests/known_gaps`).

Acceptance: for every case in a fixed corpus, the facade's `status` agrees with
the CLI exit code under the documented mapping, and the raw CLI record is
retained in the test output as evidence. `api/` is not part of the default
build (`-DCPLUS_BUILD_API=ON` builds it), and no compiler source changes.

## Stage 3 — compile service

`/v1/version`, `/v1/health`, `/v1/check`, `/v1/compile`,
`/v1/artifacts/{id}`. Runtime: **Node ≥ 24 with `node:http` and no packaged
dependencies**, because the repository already requires Node for
`website/tests/**` and a zero-dependency service adds nothing to the compiler
build. Compilation happens in a spawned `c+` process per request:

- per-request `mkdtemp` workspace (0700), removed on completion, sweeper for
  orphans;
- scrubbed environment (threat model §6), pinned toolchain paths;
- `RLIMIT_*` set in the child, wall-clock kill, bounded output capture;
- artifact store: 128-bit id → bytes in a 0700 directory, TTL 600 s, `410` on
  expiry, `404` and `410` indistinguishable in shape;
- error model exactly as in the contract (RFC 9457 problems, `retryable`).

Acceptance:

1. Schema conformance: every response from a matrix of ~40 requests validates
   against the JSON Schema extracted from `openapi.yaml` (dev-only Python
   `jsonschema`; not a service dependency).
2. Model separation: a `FAIL` program returns `200` with `status: FAIL`; a
   malformed request returns `422` with a JSON Pointer; a killed worker returns
   `5xx`, never a verdict. Asserted individually.
3. Isolation: T10–T16 from the threat model, including T17 (a native `/v1/run`
   request spawns no child process).
4. No source in logs: run a canary source containing a unique marker, then
   assert the marker appears in no log line.
5. `make -C . api-test` green plus `ctest` unchanged.

Proves: compile/check is usable and honest, with per-request containment.
Does **not** prove execution is safe — stage 3 cannot execute anything.

## Stage 4 — wasm execution service

`/v1/run` for `target: wasm32-wasi` only, in a separate process that does not
link or invoke the compiler:

- compile via the existing browser pipeline entry point
  (`website/playground/cplus-wasm/compiler.js`), or via `c+` once a native
  `wasm32-wasi` target exists — *the contract is stable either way, but the
  front-end parity flag must report which one ran*;
- execute with wasmtime: no network, one private scratch preopen, fuel budget
  for CPU, epoch deadline for wall clock, linear-memory cap;
- map traps/limits/times to `ExecutionStatus`, never to `EXITED 0`;
- verify the exact wasmtime flags/embedding calls **at that stage** — this plan
  deliberately does not assert flag names it has not run.

Acceptance: threat-model tests T1–T9 and T17; `execution.status` distinct for
exit/signal/timeout/memory/output; a compiler crash mapped to `5xx`/`UNKNOWN`
with `/v1/health` still `ok` afterwards.

Proves: an execution boundary that is a capability sandbox, with metered
resources. Does **not** prove parity with the native compiler (it is lower) and
does **not** permit native execution.

## Stage 5 — auth, quotas, observability

Bearer API keys (hashed at rest, per-tenant quotas), token-bucket rate limits
with `RateLimit-*` headers and `Retry-After`, concurrency caps per tenant,
separate limits for anonymous (`/v1/version`, `/v1/health`, and loopback-only
`check`) versus authenticated traffic. Operational logs record route, status,
compiler build, timing, request id and *no* source or program output; a
retention config makes that a documented choice rather than an accident.

Acceptance: `401`/`403`/`429` paths tested with exact problem types; quota
exhaustion returns `urn:cplus:problem:quota-exceeded`; log-redaction canary test
from stage 3 extended to execution output.

## Stage 6 — CI and deployment tutorial

CI job: build `c+` (existing matrix), build `api/` with
`-DCPLUS_BUILD_API=ON`, start the service on loopback, run the stage-3/4
contract suites, validate `openapi.yaml`, fail on any schema drift.
`docs/api/DEPLOYMENT.md`: local dev (one command), CI usage (compile-only,
no auth), and the hosted precondition list from the threat model §9.

---

## Open decisions for the reviewer

| # | Decision in this contract | Alternative | Why this one |
| --- | --- | --- | --- |
| D1 | One-shot subprocess per request | in-process library call | Contains compiler memory-safety bugs; no shared mutable driver state |
| D2 | v1 executes `wasm32-wasi` only | native execution under `sandbox-exec` | No reviewable native boundary on macOS; `sandbox-exec` is deprecated and not a security boundary |
| D3 | Synchronous requests, cancellation on disconnect | async job queue with `202` | Smaller v1; the contract already carries `request_id` and `timing` to add jobs later without breaking clients |
| D4 | Typed `options` allowlist | pass-through compiler flags | Flag injection and analysis/compile divergence are the two easiest ways to make a verdict meaningless |
| D5 | `200` + `status` for outcomes, `4xx/5xx` for transport | HTTP status per outcome | Compile failure is not a transport failure; collapsing it loses `UNSUPPORTED`/`UNKNOWN` and encourages retry loops |
| D6 | Opaque 128-bit artifact ids | path-based artifact URLs | Removes traversal and cross-request access as a class |
| D7 | `api/` outside the CMake default build | service target in the main build | Keeps stabilization-mode compiler builds byte-identical |
| D8 | No include paths / multi-file uploads in v1 | workspace upload API | Needs its own threat model (archive extraction, symlinks, include graph); deferred with a named gap |

## Known gaps this plan does not close

- **Cross-target compilation does not exist.** The driver always targets the
  host triple, so a hosted Linux deployment cannot produce Linux binaries from
  the current toolchain. This blocks the Docker/VM native-execution route until
  a `linux-*` target and sysroot exist.
- **`c+ run` conflates compile and execution.** The service must therefore never
  call `c+ run`; it calls `build` and then executes separately. Documented so
  nobody "simplifies" it back.
- **Backend diagnostics stay unstructured** until a later stage; `backend_log`
  is the honest interim representation.
- **Async jobs, artifact sharing, multi-file projects, and include paths** are
  deliberately out of v1.
