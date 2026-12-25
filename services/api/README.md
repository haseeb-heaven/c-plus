# C+ compiler API

A dependency-free HTTP service that wraps the `c+` toolchain. It implements the
`/v1` contract in [docs/api/openapi.yaml](../../docs/api/openapi.yaml).

There are two deployments of that vocabulary. **A public one is running now** at
`https://cplus-api.vercel.app` under `/api`, executing through the WebAssembly
compiler; its guide and its differences from this service are in
[`api/README.md`](../../api/README.md). **This page documents the native
service**, which needs a machine with the real toolchain and runs the full
compiler.

| Endpoint | Implemented | Executes submitted code |
| --- | --- | --- |
| `GET /v1/version` | yes | no |
| `GET /v1/health` | yes | no |
| `POST /v1/check` | yes | no |
| `POST /v1/compile` | yes | no |
| `GET /v1/artifacts/{id}` | yes | no |
| `POST /v1/run` | yes | **yes, in the Linux OS sandbox where available** (or `NOT_RUN` when the deployment disables it) |

`/v1/run` returns the real compile verdict and then either executes the binary
or reports `execution.status: NOT_RUN` with a reason. It never executes anything
inside the server process: the artifact is copied into a private 0700 workspace,
made executable there, and executed either under the Linux sandbox launcher
(`services/api/native/cplus-sandbox.c`) or, on loopback only, as a bounded child
process with a scrubbed environment.

Execution is a deployment decision:

| Bind | Keys configured | Default | Override |
| --- | --- | --- | --- |
| loopback | no (dev mode) | `sandboxed` when the helper probe passes, else `local` | `CPLUS_API_EXECUTION=sandboxed|local|disabled` |
| loopback | yes | `sandboxed` when available, else `disabled` | `CPLUS_API_EXECUTION=sandboxed|local|disabled` |
| non-loopback | either | startup **refused** | `CPLUS_API_EXECUTION=sandboxed` (requires the sandbox) or `disabled` |

`local` is the unsandboxed bounded child process, allowed only on loopback and
reported as `native: bounded_child_process`; it is never called `sandboxed`.

What a run actually enforces — and what it does not — is in
[docs/api/ISOLATION_AND_THREAT_MODEL.md](../../docs/api/ISOLATION_AND_THREAT_MODEL.md) §5.3,
and every response states it per run in `execution.sandbox`.

## Call the hosted API

These run as written against the public deployment (verified 2026-12-23):

```sh
BASE=https://cplus-api.vercel.app

curl -s $BASE/api/version
curl -s $BASE/api/health
curl -s -X POST $BASE/api/check -H 'content-type: application/json' \
  -d '{"source":{"content":"int main(void){int a[4]={0};return a[5];}","filename":"main.cp"},"options":{"mode":"safe"}}'
```

That second call answers `200` with `status: "FAIL"` and

```json
{"severity":"error","code":"CPLUS-BOUNDS","message":"constant array index 5 is outside the bounds of 'a'","file":"main.cp","line":1,"column":37,"help":"array contains 4 elements; valid indices are 0..3","origin":"cplus_frontend"}
```

```sh
# compile only: returns the linked module as base64 with its digest
curl -s -X POST $BASE/api/compile -H 'content-type: application/json' \
  -d '{"source":{"content":"#include <stdio.h>\nint main(void){printf(\"hi\\n\");return 0;}\n"}}'

# compile and execute, with stdin
curl -s -X POST $BASE/api/run -H 'content-type: application/json' \
  -d '{"source":{"content":"#include <stdio.h>\nint main(void){int a=0,b=0;scanf(\"%d %d\",&a,&b);printf(\"sum=%d\\n\",a+b);return 0;}","filename":"main.cp"},"stdin":"21 21\n"}'
```

The run answers `200` with `compile.status: "PASS"`, `execution.status: "EXITED"`,
`exit_code: 0` and `execution.stdout: "sum=42\n"`. The deployed functions take
`/api` paths and return `wasm_module` artifacts; they do not serve
`/v1/artifacts/{id}`. Their artifact bytes are opt-in
(`inline_artifact: true`) and their own `GET /api/artifacts/{artifact_id}`
reads a bounded per-instance memory store bound to the caller digest — see
[`api/README.md`](../../api/README.md#artifacts).

## Run the native service locally (development only)

```sh
nice -n 10 cmake --build build --target c+ --parallel 2   # if build/c+ is missing
node services/api/bin/cplus-api.js --port 8080
```

```
cplus-api listening on http://127.0.0.1:8080 (auth: dev)
toolchain: /path/to/c-plus/build/c+
```

```sh
# local development only: this base URL exists on your own machine
curl -s localhost:8080/v1/version | jq .
curl -s localhost:8080/v1/check -H 'content-type: application/json' \
  -d '{"source":{"content":"int main(void){int a[4];a[5]=1;return 0;}\n","filename":"main.cp"},"options":{"mode":"safe"}}' | jq .
```

Authentication: set `CPLUS_API_KEYS=key1,key2` and send
`Authorization: Bearer key1`. With no keys configured the service runs in dev
mode and **refuses to start** unless it is bound to loopback.

## What the service enforces

| Control | How |
| --- | --- |
| No execution inside the server process | `/v1/check` and `/v1/compile` run `c+ -fsyntax-only` / `c+` only. `/v1/run` executes a *copy* of the artifact in a fresh workspace, as a child process. |
| Compiler crash containment | Every request is one child process in its own process group; a crash is reported as `UNKNOWN`/`analyzer_crashed`, not as `FAIL`. |
| Wall clock | Timer kills the process group (SIGTERM, then SIGKILL after 250 ms), so the backend compiler it spawned dies too. |
| Output size | stdout/stderr are capped at `limits.output_bytes`; exceeding the cap kills the group and flags truncation. |
| Cancellation | A client disconnect (response closed before it finished) aborts the request and kills the worker group; a request cancelled while queued never starts. |
| Linux sandbox | `services/api/native/cplus-sandbox.c` enters an unprivileged user namespace (service uid mapped to 65534), mount/net/pid/ipc/uts namespaces, a tmpfs root containing only the request workspace plus read-only loader libraries and `/dev` nodes, a seccomp denylist for network and escape syscalls (an opt-in minimal allowlist is available via `CPLUS_API_SANDBOX_SECCOMP=allowlist`), `no_new_privs`, no capabilities and kernel rlimits; a delegated cgroup v2 directory can add kernel memory/pids/cpu quotas via `CPLUS_API_SANDBOX_CGROUP`, otherwise it reports `cgroup: rlimit_fallback`. Its `--probe` gates the mode; probe or setup failure is fail-closed (`sandbox_unavailable` / `sandbox_setup_failed`), and a sandboxed run requires the helper's explicit ready handshake. |
| Run resource limits | `RLIMIT_CPU`, `RLIMIT_FSIZE` (4 MiB), `RLIMIT_CORE=0`, `RLIMIT_AS` (4× budget, min 256 MiB, skipped for sanitizers), sampled resident-memory and process-count budgets over the program's process group, a combined stdout+stderr budget, and the request deadline; statuses are `EXITED` / `SIGNALED` / `TIMEOUT` / `RESOURCE_EXCEEDED` (`limit_kind` names the limit). |
| Per-request filesystem isolation | Each request gets `mkdtemp` 0700, uses the validated label as the file name, and the directory is removed in a `finally`. |
| Environment substitution | The worker environment is built from scratch (`PATH`, `TMPDIR`, `HOME`, `LANG`); `CPLUS_ROOT`, `CPLUS_CLANG`, `CPLUS_RUNTIME_LIB`, `CPLUS_CONTRACT_PATH`, `CPLUS_KEEP_TEMP` are never inherited. |
| Flag injection | Requests carry typed options only; `defines` must match an identifier grammar; unknown fields are rejected with a JSON Pointer. |
| Cross-request artifact access | 128-bit random capability ids, 0600 files in a 0700 directory, fixed TTL. |

## What the service does **not** enforce, and does not claim

- **Filesystem and network isolation exist only in the Linux sandbox.** On
  macOS, or on a Linux host where the helper/namespaces are unavailable, the
  local mode can read and write whatever the service user can and open sockets;
  responses say `filesystem: not_isolated` and `network: enabled`, the
  capability says `bounded_child_process`, and non-loopback binds refuse it.
  `sandbox-exec` was tried and rejected: a deny-default profile aborted a
  hello-world with SIGABRT.
- **Memory and process count are sampled as well as raised.** `memory_mb` and
  `process_count` are sampled on the program's process group every
  `CPLUS_API_SAMPLE_INTERVAL_MS` (default 50) so the response can name the limit;
  the Linux sandbox also sets `RLIMIT_AS` and `RLIMIT_NPROC` as kernel bounds.
  On macOS neither rlimit expresses the budget the same way, so the sampler is
  the bound and a program can cross it by up to one sampling interval; the
  response reports the measured `peak_memory_kb`.
- **The compile worker's limits are not the request's.** It gets the request's
  wall budget as a per-process `RLIMIT_CPU` ceiling, a fixed 4 MiB
  `RLIMIT_FSIZE`, `RLIMIT_CORE=0`, and an address-space ceiling from
  `CPLUS_API_COMPILE_MEMORY_MB` (default 4096, skipped for sanitized builds).
- **No kernel sandbox around the compiler.** A memory-safety bug in the C++
  front end running over attacker input is contained by a process boundary and
  a per-request temp directory, not by seccomp or a VM. See the threat model.
- **The compiler runs its own generated probe** when an explicit sanitizer is
  requested (`safety.sanitizer_probe_executed: true`). Never submitted code, but
  the compile worker is therefore not an exec-free process in that case.
- **Concurrency is capped per process**, not per tenant; there is no global rate
  limiter or quota accounting yet (stage 5 in the plan).

## Verify

```sh
cd services/api
npm test                                            # every suite, serially
npm run coverage                                    # + per-file coverage of src/**
python3 test/check_responses.py test/.out           # captured responses vs the contract
python3 ../../docs/api/validate_contract.py         # the contract's own invariants
```

`npm test` and `npm run coverage` need `build/c+` at the repository root, or
`CPLUS_API_TOOLCHAIN` pointing at one. The two Python checks need PyYAML and
jsonschema and report `SKIP` without them. `TESTING.md` has the exact commands,
the current coverage table, and the list of lines that cannot be reached.
