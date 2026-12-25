# C+ Compiler API — v1

**Status:** the `/v1` contract is specified here and implemented in
[`services/api/`](../../services/api/README.md): `version`, `health`, `check`,
`compile`, artifact download, and `run`. On Linux, `/v1/run` executes submitted
programs inside an OS-enforced sandbox (user/mount/net/pid/ipc/uts namespaces,
seccomp denylist, non-root identity, private workspace); elsewhere execution is
off by default or local-only and explicitly reported as
`bounded_child_process`, never sandboxed.

Issue: [#291](https://github.com/haseeb-heaven/c-plus), sandbox follow-up
[#408](https://github.com/haseeb-heaven/c-plus/issues/408). See
[ISOLATION_AND_THREAT_MODEL.md](ISOLATION_AND_THREAT_MODEL.md) for what is
enforced, and the non-claims.

| Document | What it answers |
| --- | --- |
| [openapi.yaml](openapi.yaml) | The wire contract: paths, schemas, error model, examples |
| [CLI_INVOCATION_AUDIT.md](CLI_INVOCATION_AUDIT.md) | What the `c+` driver does today: commands, flags, exit codes, streams — read from source, with the six claims still awaiting a measured exit code |
| [ISOLATION_AND_THREAT_MODEL.md](ISOLATION_AND_THREAT_MODEL.md) | The execution boundary, resource limits, and an explicit list of what is **not** safe |
| [IMPLEMENTATION_PLAN.md](IMPLEMENTATION_PLAN.md) | Staged PRs, what each proves, and what each does not |
| [`validate_contract.py`](validate_contract.py) | Dependency-light structural and example-conformance checks used by CI |
| [`services/api/`](../../services/api/README.md) | The stage-1 service, its enforced limits and its non-enforced ones |

## The endpoints

| Endpoint | Implemented | Can execute submitted code |
| --- | --- | --- |
| `GET /v1/version` | yes | No |
| `GET /v1/health` | yes | No |
| `POST /v1/check` | yes | No |
| `POST /v1/compile` | yes | No (an explicit sanitizer makes the toolchain run its own generated probe — reported in `safety.sanitizer_probe_executed`) |
| `POST /v1/run` | yes, Linux sandbox where available | Yes under the OS sandbox; `NOT_RUN` when disabled or sandbox setup fails |
| `GET /v1/artifacts/{id}` | yes | No |

The hosted serverless surface (`/api` on `cplus-api.vercel.app`) is described
in [`api/README.md`](../../api/README.md) and in the `hosted`-tagged paths of
[openapi.yaml](openapi.yaml): it returns wasm artifact metadata only by default,
makes inline bytes opt-in (`inline_artifact: true`), and serves
`GET /api/artifacts/{artifact_id}` from a bounded, caller-bound per-instance
store.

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
| Program did not run | `200` | `execution.status: NOT_RUN` + `reason` |

`UNSUPPORTED` and `UNKNOWN` are deliberately distinct from both `PASS` and
`FAIL`, because "we could not answer" is not "your program is wrong". A client
that treats `UNKNOWN` as `PASS` is making a safety claim the toolchain never
made.

## Reuse of the existing front ends

No second compiler is invented. Two real front ends exist, and the contract
reports which one produced a verdict instead of hiding the difference:

- **`native_cplus`** — `build/c+`, the full lowering plus AST safety and
  ownership analysis. `safety.memory_safety_checked: true`. This is what stage 1
  serves.
- **`wasm_frontend_llvm_free`** — the browser pipeline under
  `website/playground/cplus-wasm/`. Real lowering, real clang-wasm, real
  execution — but by its own `FEASIBILITY.md` it does **not** run the native AST
  safety checks or ownership analysis, so `frontend.parity:
  reduced_lowering_only` and `safety.memory_safety_checked: false`. A `PASS`
  from that path means less, and the response says so.

`c+` itself has no non-host target, so `/v1/compile` with
`target: wasm32-wasi` returns `UNSUPPORTED` / `target_unavailable` today.

## Reviewing this contract

1. Is every `PASS`/`FAIL`/`UNSUPPORTED`/`UNKNOWN` distinction reachable from a
   real toolchain observable? (Cross-check the audit's exit-code table and
   `services/api/src/pipeline.js`.)
2. Can any request field smuggle a filesystem path or a backend flag?
   (`options` is a closed set with `additionalProperties: false`; `defines` has
   an identifier grammar; `source.filename` is a validated label.)
3. Does the contract promise anything the toolchain cannot do — for example
   structured backend diagnostics, event-loop CPU limits, or native execution?
4. Do the stage-1 non-claims in `services/api/README.md` stay honest as code
   changes?

## Validate locally

```sh
python3 docs/api/validate_contract.py          # refs, enums, example conformance
openapi-spec-validator docs/api/openapi.yaml   # full 3.1 validation (optional tool)

cd services/api
node --test test/                              # behaviour against a real build/c+
python3 test/check_responses.py test/.out      # captured responses vs this contract
```

Recorded results for the current tree are in
[CLI_INVOCATION_AUDIT.md § Validation status](CLI_INVOCATION_AUDIT.md#10-validation-status-of-this-document)
and in the pull request body.
