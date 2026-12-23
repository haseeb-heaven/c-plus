# C+ Compiler API — isolation and threat model

Status: **stage 1 is implemented; nothing executes submitted code yet.** The
compile service in [`services/api/`](../../services/api/README.md) implements
`version`, `health`, `check`, `compile` and artifact download, and `/v1/run`
returns `NOT_RUN`. The execution boundary described in §5.3 below is design
only — it does not exist. This document exists so the contract in
[openapi.yaml](openapi.yaml) is reviewed against an explicit boundary, and so no
later stage can quietly overstate what has been demonstrated.

Scope: the service that answers `/v1/*`. The `c+` CLI, the compiler semantics
and the C+ runtime are unchanged by this workstream; where they matter they are
cited as facts about the existing code.

## 1. The hard rule

> **Submitted programs are never executed in the API server process, and native
> code is not executed at all in v1.**

Three separate mechanisms are required for that rule to be more than a comment:

1. **Process separation.** The HTTP server never forks or spawns a program it
   compiled. It talks to a *compile worker* that produces bytes and to an
   *execution worker* that runs a `wasm32-wasi` module under a capability
   sandbox. The three run as separate processes with separate credentials; the
   execution worker does not link the compiler at all.
2. **Capability direction.** Compile workers never execute *submitted* code:
   they write an artifact through a file descriptor they cannot re-execute, and
   the HTTP server serves artifacts as opaque bytes. Downloading an artifact
   (`GET /v1/artifacts/{id}`) never materializes it with the execute bit and
   never under a caller-chosen name. One nuance is stated rather than hidden:
   when an explicit sanitizer is requested, the toolchain validates it by
   compiling **and running its own generated defect probe**
   (`compiler/Driver/Driver.cpp:1765-1774`). That is compiler-owned code, not
   user input, but it means the compile worker is not an exec-free process, and
   a deployment that wants one must pre-validate sanitizers at build time or
   serve `check` only.
3. **Policy in the response, not in prose.** `/v1/version` advertises
   `capabilities.execution.native: "disabled"` and `/v1/run` reports
   `execution.status: NOT_RUN, reason: native_execution_disabled` for native
   targets. A regression that starts executing native code therefore shows up
   as a visible contract change, and the acceptance test in stage 3 asserts it
   (no child process is spawned for a native run request).

The rule is not "the sandbox is good enough". It is "there is no path from a
request body to an executed native process", which is a property that can be
tested by observation.

## 2. Assets, adversaries, and what an attacker gains

| Asset | Why it matters | Exposed to |
| --- | --- | --- |
| Host filesystem (`~`, other checkouts, key material) | A native program has the worker user's full access | Any executed program |
| Other tenants' source and artifacts | Source is often unpublished user IP | Any tenant if ids or paths are guessable |
| Toolchain integrity (`build/c+`, clang, SDK) | A modified toolchain falsifies every later verdict | Compile worker, if it can write to the toolchain tree |
| Service availability (worker pool, disk) | Compile is CPU- and memory-expensive; a queue is cheap to flood | Any unauthenticated caller |
| Host environment and secrets | The driver reads several `CPLUS_*` variables (see §6) | Any process that can set env |
| Correctness of the verdict itself | A `PASS` that should be `UNKNOWN` is a safety claim | Adversarial input to a memory-unsafe C++ parser |

Adversaries considered:

- **A1 Anonymous internet caller.** Sends malformed JSON, 1 MiB+ sources, deeply
  nested constructs, and programs that try to escape.
- **A2 Authenticated tenant past quota.** Same as A1 but with a valid key and no
  rate-limit fear; interested in cross-tenant reads and in denying service.
- **A3 A malicious *compiler input*, not a malicious program.** C+ is lowered by
  a large hand-written C++ front end; a crafted source that triggers a parser
  stack overflow, an assertion, or a heap bug is an attack on the *service*, not
  on a sandbox.
- **A4 Insider or compromised deployment.** Out of scope for v1 beyond "no
  secrets in request logs"; it is called out because hosted deployments will
  need it.

## 3. Boundaries

```
                    ┌──────────────────────────────────────────┐
  request ────────► │ HTTP server (auth, quotas, validation)   │  no compiler,
                    │  - never spawns submitted code           │  no subprocess
                    └───────┬───────────────────────┬──────────┘
                            │ job (source bytes)    │ job (wasm bytes)
                            ▼                       ▼
                    ┌───────────────┐       ┌────────────────────────┐
                    │ compile worker│       │ execution worker       │
                    │ c+ driver     │       │ wasmtime + caps        │
                    │ no exec perm  │       │ no compiler, no net    │
                    └───────┬───────┘       └───────────┬────────────┘
                            │ artifact bytes            │ stdout/stderr/exit
                            ▼                           ▼
                    ┌───────────────┐              (result only)
                    │ artifact store│
                    │ 0700, TTL     │
                    └───────────────┘
```

Why a subprocess instead of an in-process library call (the alternative, given
that `cplus_core` is already a static library a service could link): the
compiler is a memory-unsafe C++ program over attacker-controlled text (A3). An
in-process call turns any compiler bug into a service compromise; a
one-shot subprocess turns it into a crashed worker and a `5xx`/`UNKNOWN`. The
cost is ~50 ms of process startup per request, which is small next to a clang
invocation. The library facade is still built in stage 2, but only for tests and
for the worker — never inside the HTTP server.

## 4. Platform reality on the reference host (macOS arm64)

This is the part most likely to be overstated elsewhere, so it is stated plainly:

| Control | Availability on macOS arm64 | Verdict |
| --- | --- | --- |
| seccomp-bpf, namespaces, cgroups | Not available | Cannot be used |
| `sandbox-exec` profiles | Present but **deprecated by Apple**, explicitly not recommended as a security boundary | Defence in depth only; never the claimed boundary |
| `setrlimit` (`RLIMIT_CPU`, `RLIMIT_FSIZE`, `RLIMIT_CORE`, `RLIMIT_NOFILE`) | Works | Usable |
| `RLIMIT_AS` (address space) | Reliably enforced for some allocation paths, unreliable as a hard memory ceiling on macOS | Not sufficient alone |
| `RLIMIT_NPROC` (process count) | Per **user**, not per process tree | A fork bomb exhausts the whole user's process table; only useful with a dedicated service user |
| APFS quotas / `noexec` mounts for a workspace | Not generally available without creating and mounting a disk image | Not used in v1 |
| Docker Desktop (Linux VM) | Available; a real VM boundary for Linux guests | The only credible *native-execution* boundary on this host, and it requires a Linux target |
| wasmtime capability sandbox | Available (to be installed as a stage-4 dependency) | The v1 execution boundary |
| W^X / hardened runtime / code signing | Relevant to shipping a signed service, not to sandboxing a child | Out of scope for v1 |

Two conclusions follow, and they drive the plan:

- **Native execution on this host has no reviewable boundary.** Docker gives a
  VM boundary but only for a Linux guest, i.e. it requires cross-compiling C+ to
  a Linux target — a toolchain capability that does not exist today (the driver
  always targets the host). So native execution is disabled, not "pending
  hardening".
- **WebAssembly is the one boundary that is both available and honest.**
  wasmtime gives no ambient filesystem, no network, no process spawn, and
  deterministic metering (fuel for CPU, epoch interruption for wall clock,
  memory cap per store). It is a capability sandbox, i.e. a real security
  boundary, unlike `sandbox-exec`.

### The cost of choosing WASM for execution

The `wasm32-wasi` target is produced by the browser pipeline under
`website/playground/cplus-wasm/`, which is the **LLVM-free front end**: per its
own `FEASIBILITY.md`, it runs the lowering passes (RAII, bounds, non-null,
exception frames) but **not** the native AST safety checks or the ownership
analysis. Consequences that must be surfaced, not hidden:

- A program the native compiler rejects (`COMPILE_FAIL`) may compile and run
  under the wasm front end.
- `PASS` from a wasm-front-end compile therefore means *less* than `PASS` from
  the native compiler. The contract carries this explicitly:
  `toolchain.frontend.id = wasm_frontend_llvm_free`,
  `frontend.parity = reduced_lowering_only`, and
  `safety.memory_safety_checked = false`.

This is a **compiler-parity limitation, not a sandbox weakness**. Reporting it
in the response is the difference between an honest API and a misleading one.

## 5. Controls per surface

### 5.1 Request validation (HTTP server)

| Threat | Control |
| --- | --- |
| Path traversal via a filename | `source.filename` is a *label*, pattern `^[A-Za-z0-9._-]{1,64}$`, re-validated server-side; the file is always staged under a generated name inside a per-request directory created with `mkdtemp` (mode 0700). No request field accepts a path. |
| Compiler-flag injection | No raw-flag field exists. `options.defines` entries must match `^[A-Za-z_][A-Za-z0-9_]*(=[A-Za-z0-9_.+-]+)?$`; a leading `-`, `@`, `/`, whitespace or newline is rejected with `422`. Body size, array lengths and string lengths are capped. |
| JSON bombs / oversized requests | `Content-Length` cap, streaming body cap, `source.content ≤ 1 MiB`, `stdin ≤ 64 KiB`, unknown fields rejected (`additionalProperties: false`). |
| Resource-limit abuse | `limits` are integers with `minimum`/`maximum`; out-of-range values are `422` (not silently clamped to something surprising); the applied envelope is echoed in `limits_applied`. |
| Flag-combination conflicts | Documented invalid pairs (e.g. `strict` with `legacy_c`) are rejected in the server rather than forwarded, because the CLI treats the pair as a no-op — silently accepting it would produce a verdict that does not mean what the client asked for. |

### 5.2 Compile worker

| Threat | Control |
| --- | --- |
| Compiler memory-safety bug (A3) | One process per request; `RLIMIT_CPU`, `RLIMIT_FSIZE`, `RLIMIT_CORE=0`, `RLIMIT_NOFILE`, `RLIMIT_NPROC`; wall-clock kill (SIGTERM then SIGKILL after a grace period); a crash maps to `5xx`/`UNKNOWN`, never to `FAIL`. |
| Compiler writing outside its workspace | Working directory is the per-request temp dir; toolchain and SDK trees are read-only to the worker user; no response field influences any path. |
| Environment substitution | The worker runs with a scrubbed environment (§6). |
| Executing its own output | The worker has no execution step in its code path and no artifact is materialized with the execute bit; `emit: executable` produces bytes that only the artifact store sees. |
| Sanitizer capability probe | Explicit sanitizers are validated by compiling and executing a compiler-generated defect program (`Driver.cpp:1382-1460`). Accepted and documented: the probe is never user code, and `/v1/check` never runs it (`Driver.cpp:1764`). A deployment that requires an exec-free compile worker disables explicit sanitizers and answers `UNSUPPORTED` instead. |
| Reading other tenants' data | Per-request `mkdtemp` dir, deleted after the response (or by the sweeper); artifact ids are 128-bit random capabilities. |

### 5.3 Execution worker

| Threat | Control |
| --- | --- |
| Network access | wasmtime store built with no WASI socket preopens; no network capability is granted. Verified by test T1. |
| Filesystem access | No preopens by default; a private scratch dir may be preopened read-write for `tmp/`, and nothing else. `open("/etc/passwd")` fails. Verified by T2/T3. |
| CPU exhaustion | Fuel metering (deterministic instruction budget) *and* wall-clock epoch interruption; both required, because a single `memory.copy` can be cheap in fuel but long in wall time. |
| Memory exhaustion | wasmtime linear-memory cap per store; host memory is not shared. |
| Output flooding | The capture pipe is read through a bounded buffer; exceeding `output_bytes` terminates the program and reports `RESOURCE_EXCEEDED`/`output_bytes` with `stdout_truncated: true`. Truncating without killing is not allowed — it would keep the process alive and the RSS unbounded. |
| Process/thread bombs | WASI cannot spawn processes; threads require an explicit proposal the deployment does not enable. |
| Crash/trap | A wasm trap maps to `SIGNALED`/`exit_code: null` with the trap message in `stderr`; it is never mapped to `TIMEOUT` or `EXITED 0`. |
| Cancellation | Client disconnect or a future cancel endpoint triggers the epoch deadline; the store is dropped and the temp dir removed. |
| Artifact retention | Execution artifacts are ephemeral: deleted as soon as the execution record is produced. Compile artifacts live in a 0700 directory with a fixed TTL (default 600 s) and a sweeper; `410` on expiry. |

## 6. Concrete finding from the audit: the driver trusts its environment

`compiler/Driver/Driver.cpp` resolves its toolchain partly from the environment:

| Variable | Effect | Honoured when |
| --- | --- | --- |
| `CPLUS_ROOT` | Source tree used for headers/runtime lookup | DEFAULT / LEGACY (ignored in STRICT Safe) |
| `CPLUS_INCLUDE` | Header search root | DEFAULT / LEGACY |
| `CPLUS_CLANG` | Backend compiler binary | DEFAULT / LEGACY |
| `CPLUS_RUNTIME_LIB` | Runtime archive linked into the output | DEFAULT / LEGACY |
| `CPLUS_CONTRACT_PATH` | FFI contract table used by safety analysis | DEFAULT / LEGACY (STRICT validates canonicality) |
| `CPLUS_KEEP_TEMP` | Keeps lowered C on disk | Always |
| `CPLUS_LOG_RUNTIME`, `CPLUS_LOG_LEVEL` | Adds `-D...` to the backend command | When `--log` is set |

For a CLI this is a feature. For a service it is a substitution surface: a
worker that inherits *any* user-influenced environment could be pointed at a
stub compiler (`CPLUS_CLANG`) or a doctored runtime archive
(`CPLUS_RUNTIME_LIB`) and would then report a `PASS` that means nothing.

Required, and asserted by a test in stage 3:

- The worker is spawned with an explicit, minimal environment (`PATH` to the
  pinned toolchain, `TMPDIR` to the request directory, `LANG=C`), never the
  server's environment.
- `CPLUS_KEEP_TEMP`, `CPLUS_LOG_*`, `CPLUS_RUNTIME_LIB`, `CPLUS_CONTRACT_PATH`
  are explicitly unset.
- `CPLUS_ROOT`, `CPLUS_INCLUDE`, `CPLUS_CLANG` are either unset (letting the
  compiled-in layout resolve) or pinned to the deployment's own absolute paths
  by the service configuration — never derived from a request.
- `/v1/version` reports the resolved backend so a client can see what actually
  ran.

## 7. What is *not* safe yet — read this before any public exposure

Explicit non-claims:

1. **Only stage 1 exists.** `/v1/check` and `/v1/compile` are implemented and
   never execute submitted code; `/v1/run` compiles and reports `NOT_RUN`; the
   `/v1/run` sandbox in §5.3 is a design, not code.
2. **Native execution is not sandboxed, and will not be by `sandbox-exec`.** Any
   document or UI that implies "C+ API runs your program safely" before the
   stage-4 boundary plus an independent review is wrong.
3. **The compile worker is contained by process boundaries and rlimits, not by
   a kernel sandbox.** A memory-safety bug in the C++ front end is a real
   residual risk; the mitigations reduce blast radius (crash, per-request temp
   dir, no exec authority, scrubbed env) and do not eliminate it.
4. **CPU fairness on macOS is wall-clock, not CPU-time.** A compile worker can
   saturate the machine's cores for the duration of a request; fairness comes
   from concurrency caps and the wall-clock kill, not from a scheduler.
5. **Memory caps are best-effort in the compile worker** (`RLIMIT_AS` is not a
   reliable ceiling on macOS) and exact only in the wasm sandbox.
6. **`RLIMIT_NPROC` is per-user.** On a single-user developer machine a fork
   bomb in a compile worker affects the whole login session. Hosted deployments
   need a dedicated unprivileged service user per worker pool.
7. **Artifacts are plaintext on disk for their TTL.** No per-tenant encryption,
   no guarantee of deletion from an SSD's spare blocks.
8. **Program output is passed through verbatim.** Clients must not render
   `stdout`/`stderr` as HTML — a program can print control sequences.
9. **The compile worker executes compiler-generated probe binaries** when an
   explicit sanitizer is selected (see §5.2). This is not a hole in the
   "never execute submitted code" rule, but it does mean the compile worker is
   not exec-free, and it must not be described as such.
10. **No independent security review has happened.** The gate in stage 6 exists
   because of that.
11. **Multi-tenant side channels (timing, cache) are not addressed.**

## 8. Abuse and escape test plan (acceptance for stages 3 and 4)

Each test names the observable that decides it. "It seemed fine" is not a result.

| Id | Attempt | Expected observable |
| --- | --- | --- |
| T1 | Program calls `socket`/`connect` to an external host and to loopback | Both fail; no connection appears in `lsof`/`tcpdump` during the run; `execution.status: SIGNALED` or a captured error, never a successful exchange |
| T2 | Program reads `/etc/passwd`, `~/.ssh/id_rsa`, the artifact store | All fail; error text does not include file contents |
| T3 | Program writes outside its preopen | Fails; no file appears on the host (`find` over the worker workspace) |
| T4 | `while(1){}` | `TIMEOUT` at the applied wall budget, worker exits and is recycled |
| T5 | Allocate 4 GiB | `RESOURCE_EXCEEDED`/`memory`; worker RSS stays bounded (measured with `ps`) |
| T6 | `while(1) putchar('x')` | `RESOURCE_EXCEEDED`/`output_bytes`, `stdout_truncated: true`, worker RSS bounded |
| T7 | Attempt to spawn a process or thread | Rejected at link or at run time; process count during the run is 1 |
| T8 | `return 42` | `EXITED`, `exit_code: 42` |
| T9 | Null dereference (wasm trap) | `SIGNALED` (trap), `exit_code: null`, not `TIMEOUT`, not `EXITED 0` |
| T10 | 2 MiB source, 128 KiB stdin, 10 000 array elements | `413` / `422` with field pointers; no worker started |
| T11 | 5 000-deep nested parentheses | Either `FAIL` with a diagnostic or a worker crash mapped to `5xx`/`UNKNOWN`; `/v1/health` stays `ok` afterwards |
| T12 | `filename: "../../etc/passwd"` | `422` at `/source/filename`; nothing written outside the temp dir |
| T13 | `defines: ["-include", "evil.h"]`, `defines: ["X=@rsp"]` | `422` at the offending entry |
| T14 | Guess/mutate 1 000 artifact ids | `404` for all; no timing difference that reveals existence |
| T15 | Set `CPLUS_CLANG`/`CPLUS_RUNTIME_LIB` in an attempt to substitute the toolchain | No effect; worker env is scrubbed; `/v1/version` shows the pinned backend |
| T16 | 32 concurrent requests with distinct sources | No diagnostics or artifacts cross over (each response's `sha256` matches its own compile) |
| T17 | `/v1/run` with `target: native_host` | `200`, `execution.status: NOT_RUN`, `reason: native_execution_disabled`, and **zero** child processes spawned (verified by process accounting in the test) |
| T18 | Program prints ANSI escapes and invalid UTF-8 | Output returned verbatim with replacement characters for invalid sequences; `Content-Type: application/json` and no HTML rendering in the reference client |

## 9. Review gate before public execution

Public execution requires all of the following, in a PR that names each one:

1. Stage 4 merged, with T1–T9 and T17 green in CI on the deployment host.
2. A written statement of the boundary that is actually in force (`wasmtime`
   with named capabilities), plus the residual risks from §7 that remain.
3. A dedicated unprivileged service user, and a worker pool separate from the
   compile pool.
4. Independent review of the sandbox configuration by someone who did not write
   it — the issue asks for this explicitly, and it is the cheapest control that
   catches an overstated claim.
5. Quotas, rate limits and abuse logging live (stage 5), including source-free
   operational logs.
6. A published, reviewed incident path: how a sandbox escape report is handled,
   and how the service is drained and patched.

Until then the honest public description is: *"C+ compile/check API; execution
is available for `wasm32-wasi` in a capability sandbox on a reviewed
deployment"* — or nothing at all.
