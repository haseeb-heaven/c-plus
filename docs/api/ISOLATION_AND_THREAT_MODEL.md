# C+ Compiler API — isolation and threat model

Status: **stage 1, the Linux OS sandbox, and local unsandboxed execution are
implemented.** The service in [`services/api/`](../../services/api/README.md)
implements `version`, `health`, `check`, `compile`, artifact download, and
`/v1/run`. On Linux, when the sandbox helper's probe passes, `/v1/run` executes
the compiled binary inside an OS-enforced sandbox (namespaces, workspace-only
root, seccomp, non-root identity, rlimits) and reports
`isolation: linux_userns_mountns_netns_seccomp_rlimits`. Elsewhere the service
may run its bounded child-process mode only on loopback, reports
`native: bounded_child_process` and `filesystem: not_isolated` /
`network: enabled`, and never calls it sandboxed. §5.3 states exactly what each
mechanism enforces and does not contain; §5.4 keeps the WebAssembly capability
design used by the hosted serverless API. This document exists so the contract
in [openapi.yaml](openapi.yaml) is reviewed against an explicit boundary, and so
no stage can quietly overstate what has been demonstrated.

Scope: the service that answers `/v1/*`. The `c+` CLI, the compiler semantics
and the C+ runtime are unchanged by this workstream; where they matter they are
cited as facts about the existing code.

## 1. The hard rule

> **Submitted programs are never executed inside the API server process. When
> a deployment executes them, they run as a child process in a bounded
> envelope, and the response states honestly what that envelope does and does
> not contain.**

Three separate mechanisms are required for that rule to be more than a comment:

1. **Process separation.** The HTTP server never runs a program it compiled in
   its own process. A run copies the artifact bytes into a fresh 0700 workspace
   as a 0700 file and executes that file as a child in its own process group,
   with a scrubbed environment, so a kill takes the whole tree and the server
   process keeps no state the program can reach.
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
   `capabilities.execution.{native, isolation, enforced_limits,
   unenforced_limits}`, and every run response carries
   `execution.isolation` and `execution.sandbox.{network, filesystem,
   ambient_env, rlimits, process_group, namespaces, seccomp, identity,
   runtime_libraries}`. A deployment with execution off reports
   `execution.status: NOT_RUN, reason: native_execution_disabled`, and the
   marker-file test asserts that no submitted program runs. A sandboxed
   deployment reports `network: denied` and `filesystem: private_workspace`; an
   unsandboxed local deployment reports `filesystem: not_isolated` and
   `network: enabled` and `native: bounded_child_process`. An upgrade or config
   change that widens or narrows the boundary is therefore visible as a contract
   field changing, not as a documentation claim.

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

## 4. Platform reality: Linux sandbox and the macOS development host

This is the part most likely to be overstated elsewhere, so it is stated plainly.

**Linux (the supported sandbox target).** `services/api/native/cplus-sandbox.c`
is a small launcher built beside the service. It uses only primitives available
to an unprivileged user on a normal Linux kernel, and its `--probe` is the
availability gate: a host that cannot enter a user namespace, build and pivot
the private root, or install the seccomp filter reports the reason and
`sandboxed` mode refuses to start.

| Control | Mechanism | Why this mechanism |
| --- | --- | --- |
| Identity | Unprivileged user namespace mapping the service uid to 65534 (`nobody`) | Inside the namespace the program owns only what the mapped uid owns (its workspace); it has no host capabilities, and `no_new_privs` plus an explicit `capset` drop prevents regaining any. This keeps the service runnable without root. |
| Host filesystem | Mount namespace + tmpfs root + `pivot_root`; bind-mount only the request workspace at `/work`, read-only loader paths (`/lib`, `/lib64`, `/usr/lib`, `/usr/lib64`) and `/dev` nodes | Deny-by-default: `/etc`, `/home`, other checkouts and the artifact store do not exist in the program's root, so `/etc/passwd` and absolute host paths fail; symlinks and `..` resolve inside the same root and cannot leave it. |
| Network | New network namespace (no interfaces) plus seccomp denying every socket syscall | Defense in depth: even a namespace misconfiguration cannot create a socket; the empty net namespace means no route or listener exists. |
| Process isolation | New PID namespace; program is PID 1; IPC and UTS namespaces | The program cannot see or signal host processes through `kill`/`/proc`; its own process tree is reaped by the namespace. Process creation itself stays allowed so `process_count` can be enforced and attributed. |
| Syscall surface | seccomp-bpf denylist returning `EPERM` for network, mount/chroot/pivot_root/unshare/setns, the new mount API (`fsopen`, `fsconfig`, `fsmount`, `fspick`, `open_tree`, `move_mount`, `mount_setattr`), `mknod`/`mknodat`, ptrace/process_vm/process_madvise/pidfd_getfd/kcmp, bpf, perf_event_open, userfaultfd, io_uring, module/reboot/keyctl/open_by_handle_at and `clone` with namespace flags; `clone3` returns `ENOSYS` so glibc falls back to filterable `clone`. An opt-in allowlist mode (`CPLUS_API_SANDBOX_SECCOMP=allowlist`) is evaluated in §4.1 | A denylist is the default because an allowlist must track every libc/runtime syscall a C+ program can issue; the mount, network and identity namespaces remain the primary boundary if a syscall slips past. |
| Environment | Service builds a fresh minimal environment (`PATH`, `TMPDIR`, `HOME`, `LANG`, `LC_ALL` with sandbox paths); loader-dangerous variables are never inherited | Removes the `CPLUS_*` toolchain-substitution surface and `LD_PRELOAD` injection. |
| Resources | `RLIMIT_CPU`, `RLIMIT_AS` (4× budget, min 256 MiB, skipped for sanitizers), `RLIMIT_FSIZE` (4 MiB), `RLIMIT_CORE=0`, `RLIMIT_NPROC`; service-side wall timer, combined output cap and resident-memory/process-count sampler; optional delegated cgroup v2 (`memory.max`, `pids.max`, `cpu.max`) when `CPLUS_API_SANDBOX_CGROUP` names a writable delegated directory | The kernel enforces hard ceilings; the sampler attributes `limit_kind: memory|process_count` and has a miss window of one sampling interval. cgroup v2 is opt-in, not required: the unprivileged GitHub-hosted CI runner has no delegated writable cgroup, so the `rlimit_fallback` path is what CI exercises; on a delegated host the configured path adds kernel quotas and a failure to use it fails closed. |

### 4.1 Seccomp denylist versus allowlist: evaluated tradeoff

The default filter is a denylist. A bypass exists if a dangerous syscall is
simply missing from it, so round 2 added the new mount API, node creation,
`process_madvise`, `pidfd_getfd`, `kcmp` and `quotactl_fd`, and added tests that
exercise them (`escape_syscalls_extra.c`).

Round 2 also implements an opt-in minimal allowlist
(`CPLUS_API_SANDBOX_SECCOMP=allowlist`, reported as `seccomp: allow_list`) and
runs the adversarial fixtures under it in the Linux CI job. Evidence from that
suite:

- `ok.cp` (an ordinary C+ program) still compiles and exits 0 under the allowlist.
- Filesystem, network and escape fixtures in `sandbox-attacks.test.mjs` are
  still denied, and `statfs_probe.c` shows the breakage: `statfs` is allowed by
  the denylist and denied by the allowlist.
- The allowlist covers libc startup, file/dir I/O, signals, futex/sched,
  threads/processes (`clone` without namespace flags) and memory mapping; it
  deliberately excludes socket, mount, keyring, io_uring, ptrace and namespace
  syscalls.

The tradeoff is therefore concrete: an allowlist shrinks the unknown-syscall
surface, but any unlisted benign syscall (including a future libc helper) fails
with `EPERM` until it is added. That is why the default remains the denylist and
the allowlist is documented as opt-in, never described as a complete security
boundary.

**macOS arm64 (development host).** The Linux sandbox does not exist here.

| Control | Availability on macOS arm64 | Verdict |
| --- | --- | --- |
| seccomp-bpf, namespaces, cgroups | Not available | Cannot be used |
| `sandbox-exec` profiles | Present but **deprecated by Apple**, explicitly not recommended as a security boundary | Defence in depth only; never the claimed boundary |
| `setrlimit` (`RLIMIT_CPU`, `RLIMIT_FSIZE`, `RLIMIT_CORE`, `RLIMIT_NOFILE`) | Works | Usable |
| `RLIMIT_AS` (address space) | Not settable at all: `setrlimit(RLIMIT_AS, …)` returns `EINVAL`, and `sh -c 'ulimit -v 65536'` exits 0 and changes nothing | Unavailable; the resident sampler is what enforces `memory_mb` here |
| `RLIMIT_NPROC` (process count) | Per **user**, not per process tree, and already at ~1300 on this host | Usable only as a value relative to the user's live count; the per-run bound is the sampler's own group count |
| APFS quotas / `noexec` mounts for a workspace | Not generally available without creating and mounting a disk image | Not used |
| wasmtime capability sandbox | Available for the serverless WASM bundle | Used by the hosted `/api` Vercel functions, not by the native service |

Two conclusions follow:

- **Native execution on macOS has no reviewable boundary.** The local mode is
  bounded child-process execution with rlimits and sampling only. It is allowed
  only on a loopback dev bind, is reported as `bounded_child_process` with
  `filesystem: not_isolated` and `network: enabled`, and is refused on a
  non-loopback bind. No response on macOS claims `network: denied`,
  `filesystem: private_workspace`, namespaces, seccomp or a delegated cgroup;
  `detectSandbox()` returns `platform darwin has no Linux sandbox`, and the
  Linux helper is not built on macOS.
- **Linux is the supported target for untrusted native execution.** The
  sandboxed mode is reported per run; a host whose probe fails keeps public
  native execution disabled rather than falling back to unsandboxed child
  processes.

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
| Compiler memory-safety bug (A3) | One process per request; `RLIMIT_CPU` at the request's wall budget, `RLIMIT_FSIZE` (4 MiB), `RLIMIT_CORE=0`, and an address-space ceiling from `CPLUS_API_COMPILE_MEMORY_MB` (4096) where the host can set one, all inherited by the backend it spawns; wall-clock kill (SIGTERM then SIGKILL after a grace period); a crash maps to `5xx`/`UNKNOWN`, never to `FAIL`. The ceiling is skipped when the request names a sanitizer, whose runtime reserves its own shadow address space. |
| Compiler writing outside its workspace | Working directory is the per-request temp dir; toolchain and SDK trees are read-only to the worker user; no response field influences any path. |
| Environment substitution | The worker runs with a scrubbed environment (§6). |
| Executing its own output | The worker has no execution step in its code path and no artifact is materialized with the execute bit; `emit: executable` produces bytes that only the artifact store sees. |
| Sanitizer capability probe | Explicit sanitizers are validated by compiling and executing a compiler-generated defect program (`Driver.cpp:1382-1460`). Accepted and documented: the probe is never user code, and `/v1/check` never runs it (`Driver.cpp:1764`). A deployment that requires an exec-free compile worker disables explicit sanitizers and answers `UNSUPPORTED` instead. |
| Reading other tenants' data | Per-request `mkdtemp` dir, deleted after the response (or by the sweeper); artifact ids are 128-bit random capabilities. |

### 5.3 Execution worker: what a run enforces today

Execution is a deployment policy with three modes:

- `sandboxed` — Linux only, enabled when `cplus-sandbox --probe` passes. This is
  the default on a loopback dev bind and the only mode allowed on a non-loopback
  bind.
- `local` — the bounded child process without filesystem or network isolation.
  Allowed only on a loopback bind; reported as `native: bounded_child_process`.
  It is never labelled sandboxed.
- `disabled` — `/v1/run` compiles and returns `NOT_RUN`,
  `reason: native_execution_disabled`.

A deployment that asks for `sandboxed` on a host that fails the probe refuses
to start; a runner whose probe passes but whose setup fails at run time returns
`NOT_RUN` with `reason: sandbox_setup_failed` and `stdout: ""` (fail-closed via
the helper's fd 3 status pipe). It never falls back to the unsandboxed child.

#### Sandboxed Linux run (`isolation: linux_userns_mountns_netns_seccomp_rlimits`)

| Threat | Control | Enforced? |
| --- | --- | --- |
| Host filesystem reads | New mount namespace with a tmpfs root and `pivot_root`; only `/work` (the request workspace), read-only runtime libraries and `/dev` nodes exist. `/etc/passwd`, `/etc/hosts`, the home directory and the artifact store are absent. | yes (adversarial `fs_escape.c`, `symlink_escape.c`) |
| Host filesystem writes | The only writable mount is the private `/work` workspace; host absolute paths outside it do not exist in the root. | yes (`fs_escape.c` leaves the host marker unchanged) |
| Symlink and path traversal | Symlinks and `..` are resolved inside the sandbox root; a link to `/etc/passwd` or `../../../../etc/passwd` fails. | yes (`symlink_escape.c`) |
| Network | New empty network namespace plus seccomp `EPERM` on `socket`/`socketpair`/`connect`/`bind`/`listen`/`accept*`/`send*`/`recv*`/`setsockopt`/`getsockopt` and related calls. | yes (`socket_escape.c`; no loopback connection observed) |
| Escape syscalls | seccomp `EPERM` on `mount`, `umount*`, `pivot_root`, `chroot`, the new mount API (`open_tree`, `move_mount`, `fsopen`, `fsconfig`, `fsmount`, `fspick`, `mount_setattr`), `mknod`/`mknodat`, `unshare`, `setns`, `ptrace`, `process_vm_*`, `process_madvise`, `pidfd_getfd`, `kcmp`, `bpf`, `perf_event_open`, `userfaultfd`, `io_uring_*`, module/reboot/keyctl/quotactl/acct/syslog calls and `clone` with namespace flags; `clone3` returns `ENOSYS` to reach the filtered `clone`. | yes (`escape_syscalls.c`, `escape_syscalls_extra.c`) |
| Orphaned children | The PID-namespace PID 1 reaper waits for the program and exits; the kernel kills the remaining namespace when PID 1 exits. | yes (`orphan.c`, host-side `ps` sees no survivor) |
| File size | `RLIMIT_FSIZE` 4 MiB; a larger write terminates with `SIGXFSZ` and reports `RESOURCE_EXCEEDED` / `file_size`. | yes (`file_limit.c`) |
| Setup fail-closed | The helper must write `cplus-sandbox: ready` to fd 3 after installing seccomp; a missing marker or any error line becomes `NOT_RUN` / `sandbox_setup_failed`. | yes (`sandbox.test.mjs` fake helpers; `sandbox-attacks.test.mjs` end to end) |
| Host process visibility/signalling | New PID namespace (program is PID 1), IPC and UTS namespaces; host PIDs are not addressable. | yes (`escape_syscalls.c` `kill_host=denied`) |
| Identity and privilege gain | User namespace maps the service uid to 65534, `no_new_privs` is set, capabilities are explicitly cleared with `capset`; there is no host capability. | yes (`sandbox.identity: unprivileged_uid_65534`) |
| Environment injection | Helper is spawned with a freshly built environment (`PATH`, `TMPDIR=/work`, `HOME=/work`, `LANG`, `LC_ALL`); server environment and request fields cannot set variables. | yes (`env_probe.c`; requests with `env` are `422`) |
| Wall-clock exhaustion | Service timer sends SIGTERM to the process group, SIGKILL 250 ms later; helper propagates signals from its PID 1 child. | yes (`TIMEOUT`, `timed_out_at_ms`) |
| CPU exhaustion | `RLIMIT_CPU` in the sandbox plus the request's CPU budget; `SIGXCPU` is reported as `RESOURCE_EXCEEDED`/`cpu_time`. | yes |
| Memory exhaustion | `RLIMIT_AS` at `max(4 × memory_mb, 256 MiB)` (skipped for sanitizers) and the group resident-memory sampler, which attributes `limit_kind: memory` and reports measured `peak_memory_kb`. | yes (sampled, kernel backstop) |
| Process/thread bombs | New PID namespace; `RLIMIT_NPROC`; sampler counts the group including the helper wrapper and stops past the budget with `limit_kind: process_count` for both `fork` and `pthread_create`. | yes (sampled, kernel backstop) |
| Output flooding | One stdout+stderr budget in the service, truncation flags set, no more than `output_bytes` retained. | yes (`RESOURCE_EXCEEDED`/`output_bytes`) |
| File size and core dumps | `RLIMIT_FSIZE` 4 MiB and `RLIMIT_CORE=0` set by the helper. | yes |
| Cancellation | A client disconnect aborts the request and kills the process group; a queued request never starts. | yes |
| Argument injection | `args[]` are passed as distinct argv entries to `execv`, never through a shell. | yes |
| Workspace cleanup | The workspace is a per-request `mkdtemp` 0700 directory removed in `finally`; the mounted root tmpfs is private to the run. | yes |

#### Unsandboxed local run (`isolation: process_group_rlimits`)

Everything in the table below is resource bounding and process separation; it
is honestly reported as `filesystem: not_isolated` and `network: enabled`.

| Threat | Control | Enforced? |
| --- | --- | --- |
| Wall clock, output, file size, core | Service timer + stream readers; `ulimit -f`/`-c`; `ulimit -t` CPU where the host applies it. | yes |
| Memory and process count | Sampler over the process group, with `RLIMIT_AS`/`RLIMIT_NPROC` as host-specific backstops and `limit_kind` attribution. | yes (sampled) |
| Filesystem and network | None; the program has the service user's access. Reported per response and refused on non-loopback binds. | **no** |
| Cancellation, args, environment, workspace | Process-group kill, direct argv, scrubbed environment, private 0700 workspace. | yes |

### 5.4 Hosted WebAssembly path (the Vercel `/api` deployment)

The serverless deployment in [`api/`](../../api/README.md) executes the
`wasm32-wasi` lowering under a WASI shim and reports its own isolation; the
table below is the capability design for that path. The native Linux service
uses the OS sandbox in §5.3 instead.

| Threat | Control |
| --- | --- |
| Network access | wasmtime store built with no WASI socket preopens; no network capability is granted. Verified by test T1. |
| Filesystem access | No preopens by default; a private scratch dir may be preopened read-write for `tmp/`, and nothing else. `open("/etc/passwd")` fails. Verified by T2/T3. |
| CPU exhaustion | Fuel metering (deterministic instruction budget) *and* wall-clock epoch interruption; both required, because a single `memory.copy` can be cheap in fuel but long in wall time. |
| Memory exhaustion | wasmtime linear-memory cap per store; host memory is not shared. |
| Process/thread bombs | WASI cannot spawn processes; threads require an explicit proposal the deployment does not enable. |
| Crash/trap | A wasm trap maps to `SIGNALED`/`exit_code: null` with the trap message in `stderr`; it is never mapped to `TIMEOUT` or `EXITED 0`. |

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

1. **Unsandboxed local mode is bounded, not isolated.** Where the Linux sandbox
   is unavailable, `/v1/run` may run only on loopback as a child process with
   CPU-time, resident-memory, process-count, file-size, output and wall-clock
   limits, its own process group and a scrubbed environment. It can reach the
   filesystem and network, reports `isolated: false` values
   (`filesystem: not_isolated`, `network: enabled`) and
   `native: bounded_child_process`, and is refused on a non-loopback bind.
   It is never called sandboxed, and `sandbox-exec` is not used because a
   deny-default profile aborted a hello-world with SIGABRT in testing.
2. **The sandbox is a kernel boundary, not a hypervisor.** The Linux sandbox
   shares the host kernel; a kernel bug reachable through the allowed syscall
   surface is a residual risk. The default seccomp filter is a denylist, not a
   provably minimal allowlist; the opt-in allowlist is tested but can reject
   benign syscalls (see §4.1). Read-only system libraries are still readable
   inside the root. Without a delegated cgroup (`cgroup: rlimit_fallback`) there
   is no per-tenant CPU quota; fairness comes from the concurrency gate and
   wall/CPU limits, and a program can still fill the writable workspace up to
   the per-file 4 MiB ceiling with many files. No independent external review or
   security certification has happened (see §9).
3. **The compile worker is contained by process boundaries and rlimits, not by
   a kernel sandbox.** A memory-safety bug in the C++ front end is a real
   residual risk; the mitigations reduce blast radius (crash, per-request temp
   dir, no exec authority, scrubbed env) and do not eliminate it.
4. **CPU fairness on macOS is wall-clock, not CPU-time.** A compile worker can
   saturate the machine's cores for the duration of a request; fairness comes
   from concurrency caps and the wall-clock kill, not from a scheduler.
5. **Memory caps are best-effort in the compile worker** (`RLIMIT_AS` cannot be
   set at all on macOS, so there is no address-space ceiling there); in the
   Linux sandbox `RLIMIT_AS` is a kernel backstop at four times the budget and
   the resident sampler is what attributes the stop.
6. **Memory and process count are sampled, with a miss window.** In the sandbox
   `RLIMIT_AS`, `RLIMIT_NPROC` and the PID namespace bound bursts, but the
   reported limit and peak still come from a `CPLUS_API_SAMPLE_INTERVAL_MS`
   sample of the process group, so overshoot up to one tick is possible. The
   helper wrapper is counted by the sampler and one slot is reserved for it.
   `RLIMIT_NPROC` is per real user on the host, not per sandbox, so its
   effective headroom depends on how many processes the service user owns; the
   sampler's group count is the limit that is reported. A host with a delegated
   cgroup can set `CPLUS_API_SANDBOX_CGROUP` for kernel `memory.max`,
   `pids.max` and `cpu.max` quotas; the CI runner has no delegated cgroup and
   exercises the documented `rlimit_fallback` path.
7. **Artifacts are plaintext on disk for their TTL.** No per-tenant encryption,
   no guarantee of deletion from an SSD's spare blocks.
8. **Program output is passed through verbatim.** Clients must not render
   `stdout`/`stderr` as HTML — a program can print control sequences.
9. **The compile worker executes compiler-generated probe binaries** when an
   explicit sanitizer is selected (see §5.2). This is not a hole in the
   "never execute submitted code" rule, but it does mean the compile worker is
   not exec-free, and it must not be described as such.
10. **No independent security review or certification has happened.** Passing
    the adversarial tests is evidence of the tested behaviors, not a third-party
    security audit or certification. The gate in stage 6 exists because of that.
11. **Multi-tenant side channels (timing, cache) are not addressed.**

## 8. Abuse and escape test plan (acceptance for stages 3 and 4)

Each test names the observable that decides it. "It seemed fine" is not a result.
The Linux adversarial suite is `services/api/test/sandbox-attacks.test.mjs`
(plus the fail-closed cases in `services/api/test/sandbox.test.mjs`), run in
the `linux-x86-64-api` CI job only where the helper probe passes; it reports
`UNSUPPORTED` where no Linux sandbox exists (macOS). Round 2 adds the extended
syscall fixture (`escape_syscalls_extra.c`), orphan reaping (`orphan.c`), the
file-size ceiling (`file_limit.c`), the allowlist experiment
(`statfs_probe.c`), and the ready-handshake fail-closed tests; the tests are
reproducible on the documented CI job. The table below predates
the Linux sandbox and keeps the original host-neutral plan; the per-capability
evidence is in the PR and `TESTING.md`.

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
| T17 | `/v1/run` on a deployment with execution disabled | `200`, `execution.status: NOT_RUN`, `reason: native_execution_disabled`, and **zero** child processes spawned (asserted by a marker-file program that never appears) |
| T19 | `/v1/run` on an executing deployment | The program's own stdout is returned verbatim, `EXITED` with its exit code; a crash is `SIGNALED` with the signal named; a hang is `TIMEOUT`; a flood is `RESOURCE_EXCEEDED`/`output_bytes` |
| T20 | Program reads `/etc/hosts` and writes beside itself, with isolation absent | Succeeds, and the response says `filesystem: not_isolated`; the suite marks any isolation assertion UNSUPPORTED rather than passing it |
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

Until then the honest public description is: *"C+ compile and check API;
`/v1/run` executes in a resource-bounded child process with no filesystem or
network isolation, intended for loopback and trusted operators"* — or, for a
public audience, nothing about execution at all.
