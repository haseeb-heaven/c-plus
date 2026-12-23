# C+ Compiler API — v1 design

**Status: design contract. Nothing here is implemented.** There is no service,
no `/v1/*` endpoint and no change to the `c+` CLI in this workstream yet. This
folder is the reviewable specification for
[issue #291](https://github.com/haseeb-heaven/c-plus); implementation is staged
in [IMPLEMENTATION_PLAN.md](IMPLEMENTATION_PLAN.md) and starts only after the
maintainer approves this contract and the current bug-fix wave lands.

| Document | What it answers |
| --- | --- |
| [openapi.yaml](openapi.yaml) | The exact wire contract: paths, schemas, error model, examples |
| [CLI_INVOCATION_AUDIT.md](CLI_INVOCATION_AUDIT.md) | What the `c+` driver actually does today: commands, flags, exit codes, streams — measured, not assumed |
| [ISOLATION_AND_THREAT_MODEL.md](ISOLATION_AND_THREAT_MODEL.md) | The execution boundary, resource limits, and an explicit list of what is **not** safe |
| [IMPLEMENTATION_PLAN.md](IMPLEMENTATION_PLAN.md) | Six narrow PRs, sequenced, each with an acceptance test and a "what it proves" |
| [`validate_contract.py`](validate_contract.py) | Dependency-free structural check used by CI and by the author |

## The five endpoints

| Endpoint | Purpose | Can execute submitted code |
| --- | --- | --- |
| `GET /v1/version` | Exact compiler build, targets, capabilities, limits | No |
| `GET /v1/health` | Readiness per dependency, queue depth | No |
| `POST /v1/check` | Analyse source, no artifact | No |
| `POST /v1/compile` | Analyse and produce an artifact (executable, object, lowered C, assembly) | No |
| `POST /v1/run` | Compile, then execute **`wasm32-wasi` only** in a capability sandbox | Sandboxed wasm only |
| `GET /v1/artifacts/{id}` | Download a compile artifact by opaque capability | No |

## The result model, in one table

This is the part of the design that matters most: the toolchain can end a
request in five genuinely different ways, and collapsing them into "HTTP 500" or
"compile failed" loses information clients need.

| Situation | HTTP | Body |
| --- | --- | --- |
| Source has errors | `200` | `status: FAIL` + diagnostics |
| Source is fine | `200` | `status: PASS` + diagnostics/artifact |
| Valid request, unavailable capability (e.g. MSan on arm64) | `200` | `status: UNSUPPORTED` + `reason` |
| Analysis budget/crash; no verdict | `200` | `status: UNKNOWN` + `reason` |
| Request is malformed or violates the contract | `4xx` | `application/problem+json` + field pointers |
| The service failed | `5xx` | `application/problem+json` + `retryable` |
| Program ran and exited | `200` | `execution.status: EXITED`, `exit_code` |
| Program died from a signal/trap | `200` | `execution.status: SIGNALED` |
| Program hit a limit | `200` | `execution.status: TIMEOUT` / `RESOURCE_EXCEEDED` |
| Program did not run (compile failed, native disabled) | `200` | `execution.status: NOT_RUN` + `reason` |

`UNSUPPORTED` and `UNKNOWN` are deliberately distinct from both `PASS` and
`FAIL`, because "we could not answer" is not "your program is wrong". A client
that treats `UNKNOWN` as `PASS` is making a safety claim the toolchain never
made.

## Reuse of the existing front ends

No second compiler is invented. Two real front ends already exist, and the
contract reports which one produced a verdict instead of hiding the difference:

- **`native_cplus`** — `build/c+`, the full lowering plus AST safety and
  ownership analysis. `safety.memory_safety_checked: true`.
- **`wasm_frontend_llvm_free`** — the browser pipeline under
  `website/playground/cplus-wasm/`. Real lowering, real clang-wasm, real
  execution — but by its own `FEASIBILITY.md` it does **not** run the native AST
  safety checks or ownership analysis. `frontend.parity:
  reduced_lowering_only`, `safety.memory_safety_checked: false`.

v1 executes only the second. That is a sandbox-honesty decision (see the threat
model), and it has a real cost in compiler parity which the response states
rather than implies.

## Reviewing this contract

Useful questions, in the order they are worth asking:

1. Is every `PASS`/`FAIL`/`UNSUPPORTED`/`UNKNOWN` distinction reachable from a
   real toolchain observable? (Cross-check with the audit's exit-code table.)
2. Can any request field smuggle a filesystem path or a backend flag? (See the
   threat model §5.1; `options` is a closed set with `additionalProperties:
   false` and a grammar on `defines`.)
3. Does the contract promise anything the toolchain cannot do — for example
   structured backend diagnostics, or native execution?
4. Is the "not safe yet" list in the threat model complete enough that a
   later PR cannot quietly upgrade a claim?

## Validate the document locally

```sh
# Structural invariants: refs resolve, unique operationIds, enum discipline.
python3 docs/api/validate_contract.py

# Full OpenAPI 3.1 validation (optional tool, not a project dependency).
python3 -m venv /tmp/oa && /tmp/oa/bin/pip install openapi-spec-validator
/tmp/oa/bin/openapi-spec-validator docs/api/openapi.yaml
```

Both commands are expected to exit `0`; the recorded transcript is in
[CLI_INVOCATION_AUDIT.md § Validation status](CLI_INVOCATION_AUDIT.md#10-validation-status-of-this-document).
Runtime probes of the compiler were deliberately **not** run for this pass (the
host is under load): the audit cites source lines instead and lists the six
claims that still need a measured exit code in its §9.
