# C+ Compiler API — implementation plan and status

Issue [#291](https://github.com/haseeb-heaven/c-plus). Owner directive
(2026-12-23): the online compiler API is priority 1; contract first, then a
compile service that can be isolated cleanly today, and execution only when it
can be isolated for real.

| Stage | Scope | Status |
| --- | --- | --- |
| 0 | `/v1` contract + threat model + invocation audit | **done** (docs in this folder) |
| 1 | `version`, `health`, `check`, `compile`, artifact download, in `services/api/` | **done**, verified against a real `build/c+` |
| 2 | Machine-readable diagnostics in the `c+` CLI | **flag implemented** (`--diagnostics-format=json`); the service still parses text and the swap is the next commit |
| 3 | `/v1/run` execution under a capability sandbox | not started — `/v1/run` returns `NOT_RUN` today |
| 4 | Auth hardening, quotas, rate limits, observability | partial — bearer auth + concurrency cap exist; no quotas or per-tenant limits |
| 5 | CI job + deployment notes for a hosted surface | not started |

Each stage stays independently reviewable and revertable: 1 is a new directory,
2 would be an additive CLI flag, 3 adds a separate worker binary, 4–5 add
configuration and CI.

## Stage 1 — compile service (implemented)

`services/api/`: Node ≥ 20, `node:http` only, no packaged dependencies, nothing
added to the CMake build.

Endpoints: `GET /v1/version`, `GET /v1/health`, `POST /v1/check`,
`POST /v1/compile`, `GET /v1/artifacts/{id}`, `POST /v1/run` (compiles, never
executes).

Design decisions that the code enforces:

| # | Decision | Why |
| --- | --- | --- |
| D1 | One child process per request, in its own process group | Compiler crashes and hangs are contained; killing the group also kills the backend `clang` the compiler spawned |
| D2 | No execution in stage 1 | macOS has no reviewable native sandbox; `/v1/run` reports `NOT_RUN` instead of pretending |
| D3 | Closed request schema, typed options only | No flag injection, no path input, no analysis/compile divergence |
| D4 | `200` + `status` for verdicts, `4xx/5xx` for transport | A compile failure is not a transport failure; `UNSUPPORTED`/`UNKNOWN` stay visible |
| D5 | Opaque 128-bit artifact ids | Removes traversal and cross-request access as a class |
| D6 | Worker environment built from scratch | `CPLUS_ROOT`/`CPLUS_CLANG`/`CPLUS_RUNTIME_LIB`/… are a toolchain-substitution surface (threat model §6) |
| D7 | Service outside the CMake build | The compiler build stays byte-identical for other workstreams |

Verification (commands and recorded results are in the pull request body):
`node --test test/` plus `python3 test/check_responses.py test/.out`, which
validates every captured response against this folder's `openapi.yaml`.

What stage 1 proves: a real request against a real `c+` build produces a
contract-valid body, verdicts are classified from real toolchain behaviour, and
no code path executes a submitted program (a fixture that would write a marker
file is compiled and served by `/v1/run` without the marker ever appearing).

What it does **not** prove: memory or CPU limits (not enforced — no reliable
macOS primitive short of a container), kernel-level sandboxing of the compiler,
execution safety, per-tenant quotas, or multi-tenant isolation of artifacts
beyond file permissions and random ids.

## Stage 2 — machine-readable diagnostics in the CLI

**Status: implemented on this branch.** `c+ -fsyntax-only main.cp --diagnostics-format=json`
emits one record on stdout with `schema`, `command`, `input`, `status`
(`PASS`/`FAIL`/`INCOMPLETE`), `exit_code`, `diagnostics[]` (`severity`, `code`
split out of the `[CPLUS-…]` tag, `message`, `file`, `line`, `column`, `help`,
`origin`, nested `notes`) and `backend_log` captured from the backend's stderr.
`INCOMPLETE` means the run stopped with neither a structured diagnostic nor
backend output; a backend rejection is `FAIL` with the text in `backend_log`.
Exit codes and the human transcript are unchanged; the flag is refused with
`run`, where the record would be indistinguishable from program output. The
contract test is `tests/cli/diagnostics_json_test.sh`.

Still open: switching `services/api/src/diagnostics.js` to consume the record
(the parser stays as the fallback for builds that predate the flag).

Background: today `services/api/src/diagnostics.js` parses the rendered text
(`file:line:col: severity: [CPLUS-CODE] message` + snippet + `help:`). That works
and is tested, but it is a parser coupled to a human format, and backend (clang)
diagnostics are only separable by the absence of a `CPLUS-` tag.

Proposal — one opt-in flag, no behaviour change by default:

```sh
c+ -fsyntax-only main.cp --diagnostics-format=json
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

Rules: exit codes unchanged; human output unchanged when the flag is absent;
exactly one JSON object on stdout when it is present; `code` derived from the
existing `[CPLUS-…]` tag at serialization time so no producer changes; backend
stderr captured into `backend_log` (head-truncated) with `origin: backend`.

Two commits, each under 300 lines: (a) JSON record for front-end diagnostics,
(b) backend stderr capture with a drained pipe. Acceptance: `tests/run_tests.sh`
unchanged, JSON parses, and the human transcript is byte-identical without the
flag.

Then `diagnostics.js` shrinks to a thin mapping from that record, and the
service stops depending on presentation text.

## Stage 3 — execution under a capability sandbox

`/v1/run` becomes real only for `target: wasm32-wasi`, executed by a separate
worker process that does not link the compiler:

- no network, one private scratch preopen, read-only toolchain;
- wasmtime fuel budget for CPU and an epoch deadline for wall clock (both, since
  fuel alone does not bound wall time);
- linear-memory cap; output capped by killing, not by truncating a live process;
- traps/times/limits mapped to `ExecutionStatus`, never to `EXITED 0`;
- `execution.isolation: wasmtime_capability` and the frontend parity flag set to
  `reduced_lowering_only`, because the wasm path skips the native AST safety and
  ownership analysis.

Gate before public exposure: the abuse suite T1–T9 and T17 in the threat model
green in CI on the deployment host, plus an independent review of the sandbox
configuration. Native execution stays disabled: Docker on macOS gives a Linux VM
boundary, but `c+` has no `linux-*` target, so there is nothing to run inside it.

## Stage 4 — auth, quotas, observability

Present today: bearer keys (`CPLUS_API_KEYS`), refusal to start unauthenticated
on a non-loopback bind, a global concurrency cap, `Retry-After` on 429.

Missing: per-tenant quotas (CPU-seconds, request counts), token-bucket rate
limits with `RateLimit-*` headers, structured operational logs with a
source-free retention policy, and a documented audit record for 5xx and
`UNKNOWN` outcomes.

## Stage 5 — CI and deployment

CI job: build `c+` (`--parallel 2`, `nice`), run `node --test services/api`,
run the response-vs-contract check, validate `openapi.yaml`, and fail on schema
drift. Deployment notes: local dev (one command), CI (compile-only, no auth), and
the hosted preconditions in threat model §9.

## Open decisions

| # | Decision | Alternative | Why |
| --- | --- | --- | --- |
| D8 | Synchronous requests, cancel on disconnect | async job queue with `202` | Smaller surface; `request_id` and `timing` are already in the contract so jobs can be added later |
| D9 | No include paths or multi-file uploads in v1 | workspace upload API | Needs its own threat model (archive extraction, symlinks, include graph) |
| D10 | `cpu_time_ms` accepted but reported `null` and unenforced | silently ignore the field | The contract says a null means "not enforced"; echoing a limit that is not enforced would be a lie |
| D11 | Text-parsing diagnostics until stage 2 | block stage 1 on a compiler change | The parser is tested against real output; waiting would delay the service for a presentation concern |
