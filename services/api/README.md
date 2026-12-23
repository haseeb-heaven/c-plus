# C+ compiler API — stage 1

A dependency-free HTTP service that wraps the `c+` toolchain. It implements the
`/v1` contract in [docs/api/openapi.yaml](../../docs/api/openapi.yaml):

| Endpoint | Implemented | Executes submitted code |
| --- | --- | --- |
| `GET /v1/version` | yes | no |
| `GET /v1/health` | yes | no |
| `POST /v1/check` | yes | no |
| `POST /v1/compile` | yes | no |
| `GET /v1/artifacts/{id}` | yes | no |
| `POST /v1/run` | compiles, **never executes** | no |

`/v1/run` is present and honest: it returns the real compile verdict plus
`execution.status: NOT_RUN` with `reason: native_execution_disabled`. There is no
code path in this service that spawns a submitted program. Execution arrives in
a later stage behind a sandbox, and the reasoning is in
[docs/api/ISOLATION_AND_THREAT_MODEL.md](../../docs/api/ISOLATION_AND_THREAT_MODEL.md).

## Run it

```sh
nice -n 10 cmake --build build --target c+ --parallel 2   # if build/c+ is missing
node services/api/bin/cplus-api.js --port 8080
```

```
cplus-api listening on http://127.0.0.1:8080 (auth: dev)
toolchain: /path/to/c-plus/build/c+
```

```sh
curl -s localhost:8080/v1/version | jq .
curl -s localhost:8080/v1/check -H 'content-type: application/json' \
  -d '{"source":{"content":"int main(void){int a[4];a[5]=1;return 0;}\n","filename":"main.cp"},"options":{"mode":"safe"}}' | jq .
```

Authentication: set `CPLUS_API_KEYS=key1,key2` and send
`Authorization: Bearer key1`. With no keys configured the service runs in dev
mode and **refuses to start** unless it is bound to loopback.

## What stage 1 actually enforces

| Control | How |
| --- | --- |
| No execution of submitted code | Compile/check run `c+ check` / `c+ build` only; nothing spawns the artifact. `/v1/run` reports `NOT_RUN`. |
| Compiler crash containment | Every request is one child process in its own process group; a crash is reported as `UNKNOWN`/`analyzer_crashed`, not as `FAIL`. |
| Wall clock | Timer kills the process group (SIGTERM, then SIGKILL after 250 ms), so the backend compiler it spawned dies too. |
| Output size | stdout/stderr are capped at `limits.output_bytes`; exceeding the cap kills the group and flags truncation. |
| Cancellation | Client disconnect aborts the in-flight request and kills the group. |
| Per-request filesystem isolation | Each request gets `mkdtemp` 0700, uses the validated label as the file name, and the directory is removed in a `finally`. |
| Environment substitution | The worker environment is built from scratch (`PATH`, `TMPDIR`, `HOME`, `LANG`); `CPLUS_ROOT`, `CPLUS_CLANG`, `CPLUS_RUNTIME_LIB`, `CPLUS_CONTRACT_PATH`, `CPLUS_KEEP_TEMP` are never inherited. |
| Flag injection | Requests carry typed options only; `defines` must match an identifier grammar; unknown fields are rejected with a JSON Pointer. |
| Cross-request artifact access | 128-bit random capability ids, 0600 files in a 0700 directory, fixed TTL. |

## What stage 1 does **not** enforce, and does not claim

- **No CPU-time limit.** `cpu_time_ms` is accepted by the schema and reported as
  `null` in `limits_applied`, because macOS has no reliable per-process CPU cap
  short of `RLIMIT_CPU` (which the compiler does not set). Wall clock is the
  real limit.
- **No memory limit.** `memory_mb` is echoed, not enforced. A worker that
  allocates without bound can pressure the host until the wall-clock kill.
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
node --test test/                                   # service behaviour
python3 test/check_responses.py test/.out           # responses vs the published contract
```

The second command needs PyYAML and jsonschema; it reports `SKIP` when they are
missing. Together they check that a real request produces a body the contract
accepts, that `check`/`compile` classify PASS/FAIL/UNSUPPORTED/UNKNOWN as
documented, and that a program which would write a marker file never runs.
