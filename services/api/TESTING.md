# Testing the C+ compiler API

`test/e2e.test.mjs` and `test/resource-exhaustion.test.mjs` drive the *deployed*
service: real `bin/cplus-api.js` child processes answering HTTP requests, and the
real `build/c+` compiler. The other suites call the same modules in-process —
`test/branches.test.mjs` for module-level decision points (configuration,
classification, argument building, stream limits, limit plumbing),
`test/limits.test.mjs` for the kernel-limit probe, the process-group sampler and
the classification of a breached run, `test/service.test.mjs` for the service
and HTTP server objects directly, and `test/unit.test.mjs` /
`test/diagnostics.test.mjs` for the pieces those two lean on — because several
guards are only reachable through a seam that no HTTP client can produce
deterministically. The only test double is a stub toolchain,
used where a real compiler cannot produce a deterministic failure (see
[Why a stub toolchain exists](#why-a-stub-toolchain-exists)).

## Commands

Run from `services/api/`. They need Node >= 20, `build/c+` at the repository
root (or `CPLUS_API_TOOLCHAIN` pointing at one), and about two minutes.

```sh
npm test              # every suite, serially
npm run coverage      # same suites, with per-file coverage of src/**
```

The pinned commands, which is what `npm test` / `npm run coverage` invoke:

```sh
node --test --test-concurrency=1 --test-timeout=90000 test/*.test.mjs
node --test --test-concurrency=1 --test-timeout=90000 \
     --experimental-test-coverage --test-coverage-include=src/** test/*.test.mjs
```

The `test/*.test.mjs` glob is expanded by the shell and passed as explicit
files on purpose: `engines` allows Node >= 20, and on Node 20 and 22 a bare
directory argument is resolved as a module (`Cannot find module …/test`) instead
of being scanned. CI runs on Node 22, which is how that was found.

Ten files run. HTTP end to end: `e2e.test.mjs` (every endpoint, both library
surfaces, cancellation), `resource-exhaustion.test.mjs` (the executed program's
CPU, memory, process-count and output limits), and
`sandbox-attacks.test.mjs` (the Linux sandbox's adversarial suite, skipped as
UNSUPPORTED where the sandbox helper probe fails). In process:
`sandbox.test.mjs` (probe-based availability, mode policy, fail-closed helper
behaviour), `branches.test.mjs` (module decisions), `limits.test.mjs` (limit
probe, sampler, classification), `service.test.mjs` (service and server),
`unit.test.mjs`, `diagnostics.test.mjs`, and `contract.test.mjs` (which also
writes `test/.out/manifest.json` for the two validators below). The older text
below predates the sandbox files and lists eight:
`branches.test.mjs` (module decisions), `limits.test.mjs` (limit probe, sampler,
classification), `service.test.mjs` (service and server), `unit.test.mjs`,
`diagnostics.test.mjs`, and `contract.test.mjs` (which also writes
`test/.out/manifest.json` for the two validators below). The in-process suites
exist for coverage, not convenience: they can hand the service a zero TTL, an
unwritable artifact directory, a toolchain path that cannot be executed, or a
sampler that reports a breach on demand, which an HTTP-only suite cannot arrange
without racing the clock.

`--test-concurrency=1` is deliberate: this host has 8 cores and 8 GiB, and two
test files compiling at once makes a C+ compile exceed the contract's maximum
wall budget, which turns a correct `UNKNOWN` into a test failure. `npm test`
exits `0` when everything passes; `npm run coverage` exits `0` as well, and
prints a table plus `ℹ tests … ℹ pass … ℹ fail …`.

Two further checks need `build/c+` as well, and Python with PyYAML +
`jsonschema` (`SKIP`, exit `0`, without them):

```sh
node --test --test-concurrency=1 test/contract.test.mjs   # writes test/.out/manifest.json
python3 test/check_responses.py test/.out                 # captured responses vs openapi.yaml
python3 ../../docs/api/validate_contract.py               # contract invariants + examples
```

Last full run on the reference host (`C+ 0.3.3-alpha`, macOS arm64, Node 26.15):

| Command | Exit | Result |
| --- | --- | --- |
| `npm test` | 0 | 174 tests, 173 pass, 1 skipped (UNSUPPORTED, see below), 0 fail |
| `npm run coverage` | 0 | same tests, coverage table below |
| `python3 test/check_responses.py test/.out` | 0 | 10/10 captured responses conform |
| `python3 ../../docs/api/validate_contract.py` | 0 | invariants hold, 10/10 examples conform |

## The Linux OS sandbox

On Linux the API executes a submitted program through
`services/api/native/cplus-sandbox.c`. Build it beside the service before the
suite:

```sh
cc -O2 -Wall -Wextra -Werror -std=c11 \
  native/cplus-sandbox.c -o bin/cplus-sandbox
bin/cplus-sandbox --probe
```

The CI job `linux-x86-64-api` does this and lifts Ubuntu 24.04's AppArmor
unprivileged-user-namespace restriction for the runner before the probe. Where
the probe fails (macOS, or a locked-down Linux host), sandboxed mode refuses to
start and the adversarial suite reports `UNSUPPORTED` with the probe reason.

| Attack / limit | Fixture | Test (in `sandbox-attacks.test.mjs`) | Observable |
| --- | --- | --- | --- |
| Host file read/write | `fs_escape.c` | filesystem reads and writes outside the workspace are denied | `/etc/passwd`, `/etc/hosts`, a host marker read and write all fail; workspace write succeeds; marker unchanged |
| Sockets / loopback | `socket_escape.c` | socket creation is denied and no loopback connection is made | `inet_socket=denied`, `unix_socket=denied`, zero accepted connections |
| Symlink / traversal | `symlink_escape.c` | symlinks and path traversal cannot escape the workspace | `symlink_etc`, `traversal`, `proc_root`, `symlink_host` all denied |
| Environment injection | `env_probe.c` | environment injection in the server process does not reach the program | every injected `CPLUS_*`/`LD_PRELOAD`/custom variable is `unset`; request `env` is `422` |
| Escape syscalls | `escape_syscalls.c` | escape syscalls and signalling a host process are denied | `unshare`, `mount`, `chroot`, `ptrace`, `kill_host` all denied; server still alive |
| Processes / threads | `forkbomb.c`, `thread_bomb.c` | process and thread creation are bounded by the process-count limit | both end `RESOURCE_EXCEEDED`/`process_count` |
| Wall/CPU/memory/output | `spin_check.cp`, `burn.cp`, `hog.c`, `flood.cp` | wall time, CPU time, memory and output limits each stop the program under the sandbox | `TIMEOUT`, `cpu_time`, `memory` with measured peak, `output_bytes` with truncation |
| Cancellation | `spin_check.cp` | cancelling a running sandboxed program frees the worker before its wall budget | worker returns to `0/2 busy` well before 5000 ms |
| Fail closed | fake helper | a helper that passes probe but fails setup produces NOT_RUN, not an unsandboxed run | `execution.status: NOT_RUN`, `reason: sandbox_setup_failed`, empty stdout |
| Fail closed handshake | fake helpers in `sandbox.test.mjs` | a silent helper exit is NOT_RUN; only a helper that writes `cplus-sandbox: ready` is trusted | `ready handshake` setup error; ready helper yields `EXITED 0` |
| Startup refusal | missing/probe-failing helper | a sandboxed deployment refuses to start when the helper is missing or `--probe` fails | non-zero startup, `sandbox is unavailable` |
| Extended syscalls | `escape_syscalls_extra.c` | the extended denylist blocks the new mount API, foreign namespaces, node creation and host paths | `clone_ns`, `open_tree`, `mount_setattr`, `mknod`, `lib_write`, `proc_status`, `host_bin` denied; `clone3=enosys` |
| Orphan reaping | `orphan.c` | a child left behind cannot outlive the sandboxed run | host `ps` finds no survivor |
| File size | `file_limit.c` | a write larger than the fixed 4 MiB ceiling is stopped | `RESOURCE_EXCEEDED` / `file_size` |
| Seccomp allowlist (opt-in) | `CPLUS_API_SANDBOX_SECCOMP=allowlist` | ordinary C+ runs, escape fixtures stay denied, and a benign `statfs` call is denied where the denylist allows it | `sandbox.seccomp: allow_list`; `statfs=denied` under allowlist, `statfs=allowed` under denylist |
| Delegated cgroup | `CPLUS_API_SANDBOX_CGROUP` | opt-in cgroup v2 quotas; absent on the unprivileged CI runner so the documented rlimit fallback is exercised | `sandbox.cgroup: rlimit_fallback` in CI; `v2_delegated` when configured |

The sandbox report now also carries `sandbox.cgroup` (`rlimit_fallback` or
`v2_delegated`) and `sandbox.seccomp` (`deny_list` or `allow_list`). Linux-only
tests are reported as `UNSUPPORTED` on macOS, where the helper cannot run.

Every response in those tests also asserts the capability report: `isolation:
linux_userns_mountns_netns_seccomp_rlimits`, `sandbox.network: denied`,
`sandbox.filesystem: private_workspace`, `sandbox.identity:
unprivileged_uid_65534`, `sandbox.seccomp: deny_list` and the six namespaces.
The unsandboxed local mode is covered by `sandbox.test.mjs` and reports
`bounded_child_process` / `process_group_rlimits` / `not_isolated` / `enabled`;
it is never labelled sandboxed.

## The limits on an executed program

A submitted program runs as a child process in its own process group under the
limits below. Each is a request field with a documented default (`/v1/version`
advertises the ranges); every response echoes what was applied in
`limits_applied` and what was actually in force in `execution.sandbox`.

| Limit | Field (default) | Enforced by | A stopped run reports |
| --- | --- | --- | --- |
| Wall clock | `wall_time_ms` (4000) | this process's timer: SIGTERM to the group, SIGKILL after 250 ms | `TIMEOUT`, `timed_out_at_ms` |
| CPU time | `cpu_time_ms` (2000) | `ulimit -t` (`RLIMIT_CPU`, one-second granularity) | `RESOURCE_EXCEEDED`, `limit_kind: cpu_time`, the kernel's signal |
| Resident memory | `memory_mb` (256) | sampler on the process group every `CPLUS_API_SAMPLE_INTERVAL_MS` (50 ms) | `RESOURCE_EXCEEDED`, `limit_kind: memory`, `peak_memory_kb` |
| Process count | `process_count` (32) | the same sampler, with `ulimit -u` (`RLIMIT_NPROC`) as a kernel backstop | `RESOURCE_EXCEEDED`, `limit_kind: process_count` |
| Output | `output_bytes` (65536) | the stream readers, across stdout+stderr together | `RESOURCE_EXCEEDED`, `limit_kind: output_bytes`, `*_truncated` |
| File size | fixed 4 MiB | `ulimit -f` (`RLIMIT_FSIZE`) | `RESOURCE_EXCEEDED`, `limit_kind: file_size` |
| Core dumps | fixed 0 | `ulimit -c` | — |

**Why two mechanisms.** `setrlimit` cannot express the two limits that matter
most on the hosts this service runs on:

- `RLIMIT_AS` is refused outright on darwin — `setrlimit(RLIMIT_AS, …)` returns
  `EINVAL`, and `sh -c 'ulimit -v 65536'` exits 0 and changes nothing — so an
  address-space ceiling there would be a claim with nothing behind it. The
  resident sampler is what makes `memory_mb` real on both hosts, and it is also
  what lets the response *attribute* the stop: a program that dies because
  `mmap` failed looks exactly like a program that segfaulted, and reporting a
  limit breach as `SIGNALED` would be a guess.
- `RLIMIT_NPROC` counts every process the *user* owns, not the program's
  children. A fixed value would either cap the whole login session or cap
  nothing, so the kernel value is "what this user already has, plus this run's
  budget, plus 8": it bounds a fork bomb's growth, and the sampler's own count of
  the group is what produces `limit_kind: process_count`.

`src/limits.js` probes each `ulimit` keyword on the host once and only uses the
ones the shell proves it applies, which is why `execution.sandbox.rlimits` is
computed per host rather than assumed.

**The miss window.** Sampling has a granularity: a program can cross `memory_mb`
or `process_count` between two ticks. Two things bound the overshoot — the
kernel `ulimit -u` above caps how many processes can exist at all, and on linux
the address-space ceiling (`max(4 × memory_mb, 256 MiB)`) stops an allocation
burst that outruns a tick. On darwin there is no address-space ceiling and `ps`
reports a freshly `exec`'d process's resident size only after a few hundred
milliseconds, so the memory ceiling there is the budget *plus* whatever the
program allocates in that window. The allocation-loop test states what it
observes rather than a bound it cannot have: status `RESOURCE_EXCEEDED` with
`limit_kind: memory`, `timed_out_at_ms: null`, a wall time far below the budget,
and a reported peak of at least the budget.

**The compile worker** is limited classically, on its own budgets: `RLIMIT_CPU`
at the request's wall budget, `RLIMIT_FSIZE`, `RLIMIT_CORE=0`, and an
address-space ceiling from `CPLUS_API_COMPILE_MEMORY_MB` (4096). It has no
process-count limit (the compiler's process model is not request-controlled) and
no sampler. The address-space ceiling is *not* applied when the request asks for
a sanitizer: a sanitizer runtime reserves a shadow address space of its own
(ASan maps tens of terabytes before `main`), so a ceiling would refuse to start
every sanitized program and report a working sanitizer as unusable.
`execution.sandbox.rlimits` leaves `address_space` out for those runs.

**The tests.** `test/resource-exhaustion.test.mjs` drives the deployed server and
asserts, per limit, that the response names *that* limit. Each of these would
fail if the limit did not fire, and each asserts `compile.status: PASS` so a
resource stop can never be read as a compile or program failure:

| Test | Fixture | What it proves |
| --- | --- | --- |
| Allocation loop | `hog.c` | `RESOURCE_EXCEEDED`/`memory` well before the wall budget, with the measured peak |
| Fork bomb | `forkbomb.c` | `RESOURCE_EXCEEDED`/`process_count`, and `ps` shows no process carrying the run's marker afterwards |
| CPU spin | `burn.cp` | `RESOURCE_EXCEEDED`/`cpu_time` from the **default** budget (`limits_applied.cpu_time_ms: 2000`) |
| Bounded program | `ok.cp` | `EXITED`/0, no `limit_kind`, every applied limit echoed, a real `peak_memory_kb` |

`forkbomb.c` is bounded on purpose (200 forks, then it pauses) so that a broken
limit cannot take the host down with the test, and it never returns early: the
parent process has to stay alive long enough to be counted and killed.

## Coverage

`npm run coverage` on the reference host, with the resource-limit suite in:

```
----------------------------------------------------------------
file            | line % | branch % | funcs % | uncovered lines
----------------------------------------------------------------
src             |        |          |         |
 artifacts.js   | 100.00 |   100.00 |  100.00 |
 config.js      | 100.00 |   100.00 |  100.00 |
 diagnostics.js | 100.00 |    97.87 |  100.00 |
 executor.js    | 100.00 |    97.44 |  100.00 |
 limits.js      | 100.00 |   100.00 |  100.00 |
 pipeline.js    | 100.00 |    98.46 |  100.00 |
 problem.js     | 100.00 |   100.00 |  100.00 |
 server.js      | 100.00 |    98.68 |   93.75 |
 service.js     | 100.00 |    99.22 |  100.00 |
 supervisor.js  | 100.00 |    91.43 |  100.00 |
 toolchain.js   | 100.00 |    94.29 |  100.00 |
 validate.js    | 100.00 |   100.00 |  100.00 |
----------------------------------------------------------------
all files       | 100.00 |    98.26 |   99.32 |
----------------------------------------------------------------
```

No `/* c8 ignore */`, no `/* node:coverage ignore */`, no exclusions beyond
`test/` itself, and no assertion was weakened to reach a number. **Every line is
covered.** What remains is a set of guarded fallbacks, each argued below.

### Test seams these suites needed

Four small changes to `src/`, none of which changes behaviour:

| Change | Why |
| --- | --- |
| `config.js`: `defaultToolchain(root = REPO_ROOT)` | The `"build/c+"` vs `"c+"` decision could only be exercised by moving a real build out of the tree. As a parameter, both halves are one call. |
| `config.js`: `sweepIntervalMs` config field, default `Math.min(artifactTtlMs, 60_000)` | The sweeper timer was pinned to the TTL, so proving "a sweep does not reclaim a live artifact" needed a 60 s wait. The default is unchanged. |
| `server.js`: `writeSafely` exported | Its two guards (`res.writableEnded`/`res.destroyed`, and the `writeHead` catch) are unreachable through a peer that behaves; they are now called directly with a destroyed response. |
| `toolchain.js`: `killGroup` exported | Same reason: the process-group fallback needs a dead group, which a real child cannot be made into deterministically. |
| `limits.js`: `canSet(keyword, value, shell)` | The "this host's shell cannot be executed at all" answer is a `catch`, so the shell is a parameter and one test passes a path that does not exist. |
| `toolchain.js`: `limitSupport` option | When no `ulimit` keyword is supported there is no wrapper, and a missing program then arrives as the child's `error` event instead of the pre-flight `accessSync`. Without the seam that path is unreachable on a host with a shell. |
| `executor.js`: `sandboxReport()` is a function | The `rlimits` list is now per host *and* per run (a sanitized run has no address-space ceiling), so it has to be callable with and without `address_space` rather than read as a constant. |

### Branches that coverage still reports as untaken

Each is a guard whose condition cannot be false given the invariant above it.
They stay because removing them turns a defensive fallback into a crash:

| Location | Code | Why it cannot run |
| --- | --- | --- |
| `diagnostics.js:34` | `match.groups.message ?? ""` | All three line patterns (`LOCATED`, `FILE_ONLY`, `UNLOCATED`) declare a required `(?<message>.*)` group, so a match without one is impossible; the fallback is a type guard over `RegExp` groups. |
| `executor.js:90` | `run.code ?? null` | Reached only when the child neither timed out, nor exceeded its output cap, nor was signalled, nor hit a sampled limit. In that case `child_process` always reports a numeric `code`; a null code means a signal, which is handled above. |
| `pipeline.js:75` | second `return { status: "FAIL", reason: null }` | Dead by construction: `hadError` implies an `error`/`fatal` diagnostic, and such a diagnostic is either located (line 73 returns) or has no code and no file, so its origin is `driver` and line 74 returns `UNSUPPORTED` first. |
| `server.js:68` | `req.url ?? "/"` | `http.createServer` always parses a request target into `req.url`; a message without one is rejected by the parser before a handler runs. |
| `server.js:89` | `res.on("error", () => {})` | A response `error` fires only when a peer vanishes mid-write, and every write is already gated by `res.writableEnded`/`res.destroyed`; on this host the write to a dead socket returns instead of erroring, so the handler has nothing to observe. It stays so a vanished peer cannot crash the process. |
| `service.js:114` | `cache.sanitizers ?? []` | `refreshToolchain()` always assigns `cache.sanitizers` (to `[]` at worst, through `.catch`), and `capabilities()` is only reachable after a successful refresh. |
| `service.js:144`, `service.js:174` | `error.message ?? error` | `runToolchain` only rejects with an `Error` — a spawn failure or the child's own `error` event — so `.message` is always a string (possibly empty, which is not nullish). |
| `toolchain.js:152`, `toolchain.js:153` | `supervise.memoryBytes ?? null`, `supervise.processCount ?? null` | Both are always present when `supervise` is given: `executeProgram` builds that object from the applied limits, which are numbers by validation. The fallback is a type guard so a caller that omits one gets "no budget" rather than `undefined > 0` being false by accident. |
| `supervisor.js:63` | `typeof process.getuid === "function" ? … : null` | On every POSIX host `getuid` exists; the other arm exists so a platform without it reports "no relative process count" instead of throwing, which would turn a missing kernel backstop into a failed request. |

Three guards listed in earlier revisions of this file are now covered directly
rather than argued: `writeSafely`'s `catch` (`server.js:15-16`),
`killGroup`'s inner `try` (`toolchain.js:26-31`), and both guards in the child
`error` handler (`toolchain.js:193-196`), which the `limitSupport` seam reaches
by spawning without a shell.

## What coverage does not prove

- **That the boundary is a sandbox on every host.** On Linux with the helper
  probe green, `sandbox-attacks.test.mjs` proves the denied filesystem, network,
  syscalls, process namespaces and fail-closed setup. On macOS (or a host whose
  probe fails) only the unsandboxed local mode exists; there the suite reports
  the filesystem test as UNSUPPORTED and the response says
  `bounded_child_process`, `filesystem: not_isolated`, `network: enabled`.
- **That the kernel itself is free of escape bugs.** The sandbox shares the
  host kernel; the proof is the denied capability tests, not a hypervisor claim.
- **That a limit is a hard ceiling on darwin.** Memory is sampled there, not set
  by the kernel (see [the miss window](#the-limits-on-an-executed-program)): the
  suite proves the program is stopped and attributed, not that it never touched a
  byte more than the budget.
- **That every verdict is correct.** The suite asserts that each verdict is
  *classified* the way the contract defines it (a located error is `FAIL`, a
  driver refusal is `UNSUPPORTED`, a budget overrun is `UNKNOWN`), not that the
  compiler's judgement about a program is right. Compiler correctness is covered
  by `tests/` at the repo root.
- **That the artifact is a working binary.** The suite checks the Mach-O magic,
  the digest and the size; `/v1/run` executes the artifact, which is the real
  check that the bytes are a program.
- **That concurrency scales.** At most three child processes are in flight, and
  the CPU budget test needs a loaded machine to be slow enough to observe.
- **Anything about a public deployment.** No quota, no tenancy, no rate limit
  beyond the in-process admission cap of `4 × maxConcurrentJobs`.

## Why a stub toolchain exists

The stub (`writeStubToolchain()` in `e2e.test.mjs`) is a `sh` script that
answers `--version` / `--print-sanitizers`, records the argv it was given, and
reproduces selected failures. It covers two things a real compiler cannot:

1. **Flag plumbing.** It records the exact argv, which is the only way to prove
   that every `CompileOptions` field becomes the documented flag rather than
   being accepted and dropped.
2. **Deterministic failure branches.** `exit 0` with no `check: … ok` line
   (`verdict_not_reported`), a non-zero exit with no located diagnostic
   (`unclassified_failure`), driver-level refusals, toolchain I/O failures, and
   `build` claiming success without writing an artifact are all unreachable
   through a working compile.

It is never used to make a claim about compiler behaviour: every behavioural
assertion in this directory runs against `build/c+`.

## Contract decisions recorded here

- **Oversized source is `413`, not `422`.** `openapi.yaml` documents `413` for
  "source, stdin or header exceeded the documented limit", and two of the three
  ways to exceed it (declared `Content-Length`, streamed body) already returned
  `413`. Only the narrow window between `limits.source_bytes` and the transport
  cap returned `422`, which made the status depend on how far over the limit a
  caller was. The service now answers `413` on all three paths and still returns
  `errors[]` with the offending field, so a caller loses nothing.
- **`execution.status` uses the contract's vocabulary.** The owner asked for
  `COMPLETED` / `FAILED_EXIT` / `CRASH` / `OUTPUT_LIMIT`; the published enum is
  `EXITED` (with `exit_code` distinguishing success from failure), `SIGNALED`
  (named signal), `TIMEOUT`, `RESOURCE_EXCEEDED` (with `limit_kind`), so every
  distinction survives without breaking the contract that was already reviewed.
- **`/v1/version` lists sanitizer *names*, not a promise.** All seven names come
  from `c+ --print-sanitizers`, but five of them (`address`, `memory`, `thread`,
  `leak`, `cfi`) are refused by the backend's own compile-and-run probe on this
  host. The contract text now says membership is not a promise and that a
  refusal is `UNSUPPORTED`, and the suite asserts, per sanitizer, that the API
  verdict matches a direct CLI probe.
- **`emit` kinds.** `executable`, `object`, `assembly` and `lowered_c` are all
  reachable and tested. The CLI's `-E` (preprocess) output is **not** reachable
  through the API: there is no `emit` value for it, and `lowered_c` is `--emit-c`
  (the lowered C+ source), which is a different artefact. Adding a field for it
  would be a contract change, so it is reported as a gap rather than implemented.
- **Library selection.** The modern C+ surface (`stdlib/ctl/*.hp`, `string<policy>`,
  CTL containers) is selected by the *source's includes*, not by a compiler flag.
  The API expresses it as `mode: safe` plus `defines` (for example `CPLUS_NO_HEAP`),
  and the suite compiles and runs a `vector<int, arena>` program and a plain C
  program through the same endpoints.
- **`args` are not shell input.** They are passed as distinct argv entries to
  `exec "$@"`; the suite asserts that `two words`, `a;b$(whoami)` and `q'uote`
  arrive intact.
- **The warning policy.** `options.warnings_as_errors: false` reaches the
  toolchain as `--no-werror`, so a safe-mode program that only warns (an
  unannotated `argv[i]`, for example) compiles without `legacy_c`. The suite
  asserts the same program is `PASS` with the field and `FAIL` without it, that
  the downgraded warning is still listed in `diagnostics`, and that
  `strict: true` with `false` is `422` rather than a silent no-op. It is a
  diagnostic policy only: no test treats it as evidence of safety.

## Known defects this suite pins rather than fixes

1. **`fetch`'s `AbortController` does not test cancellation.** It stops waiting
   but leaves the socket open, so the server never sees a disconnect. The
   cancellation tests drop a raw TCP connection; before that change, a cancelled
   queued request stayed in the queue and was later promoted and executed.

`--auto-runtime` used to be listed here: `compiler/Sema/CPlusRewriter.cpp` emitted
`extern void cplus_set_auto_runtime(int)` while no object defined it, so every
`auto_runtime: true` build failed at link. That is fixed on `develop` (b673ae26,
"runtime: define cplus_set_auto_runtime"), and the test at `test/e2e.test.mjs`
("auto_runtime: the flag reaches the toolchain…") now observes a `PASS` on this
host instead of a `FAIL` naming the symbol — it accepts either, because its
subject is that the flag reaches the toolchain and that whatever comes back is a
verdict rather than an `UNSUPPORTED`.

## In CI

The `linux-x86-64-api` job in `.github/workflows/compiler.yml` runs this suite on
every push to the integration branch (`develop`) and every PR against it: it installs clang, LLVM,
cmake, ninja and Node 22, builds the `c+` driver (only that target — the suite
compiles its own fixtures), and runs `npm test` with `CPLUS_API_TOOLCHAIN`
pointing at the binary it just built. Any non-zero exit fails the job. The two
contract validators run after it in the same job, so a contract drift fails next
to the suite that produced the responses it checks.

It is a separate job rather than a step in `linux-x86-64-cplus` so that a
service regression never reads as a compiler regression, and a compiler
regression still fails its own job.

**Host sensitivity, stated rather than hidden.** The suite was written on an
8-core/8 GiB host and its budgets are the contract's maxima: 10 s wall clock per
request, 4 MiB file size, 2 s CPU (1 s where a test asks for it), 32 processes.
A GitHub runner is slower per core, so a compile that takes 0.3 s here can take
2 s there. Two consequences, both deliberate, plus one for the sampled limits:

- The suite runs serially (`--test-concurrency=1`, pinned in `package.json`)
  because two C+ compiles at once exceed the wall budget on a small host and a
  correct `UNKNOWN` would read as a failure.
- Every timing assertion states what it must observe rather than assuming a
  schedule: the disconnect test requires the worker to be busy *before* the drop
  and idle *after*, inside the budget; the CPU-budget test asks for a 1 s CPU
  limit under a 10 s wall limit; the CTL compile uses the contract's 10 s
  maximum. No test asserts a duration.
- The resource-limit tests assert *which* limit the response names, not how
  quickly the sampler noticed it, so a slower runner makes them slower rather
  than flaky; the allocation-loop test only requires the run to end well inside
  the 10 s wall budget.

If a verdict that genuinely depends on host speed ever reports `UNKNOWN` in CI,
that test gets an explicit environmental skip with the reason in this file — the
suite is not to be narrowed silently.

### What differs by platform, and what the suite asserts instead

The first Linux run failed four tests. None of them were Linux bugs; each was a
darwin fact written as a universal one, so each is now stated as the property
that actually holds:

| Test | darwin | linux | What is asserted now |
| --- | --- | --- | --- |
| requested `sanitizers: ["address"]` | refused, `UNSUPPORTED` | linked, `PASS` | a sanitizer is built or refused, **never a `FAIL`**; the reason, null artifact and driver-only diagnostics are checked on the refusal side, an executable artifact and no diagnostics on the other |
| `RLIMIT_CPU` overrun | killed by `SIGXCPU` | killed by `SIGKILL` (`ulimit -t N` sets hard == soft, and Linux kills at a hard limit) | `RESOURCE_EXCEEDED` with `limit_kind: cpu_time`, plus the signal that platform's kernel uses |
| 100 ms wall budget | a 74-byte unit exceeds it | the same unit checks in ~47 ms | a 100-function unit whose analysis takes ~1 s here, with a companion request at the contract's 10 s maximum that must `PASS`, so `UNKNOWN` is attributable to the budget alone |
| caller disconnect | `fetch` abort left the socket open | the compile finished before the abort fired | a raw socket destroyed mid-request, then a health check and a compile that must `PASS` |
| requested `limits.memory_mb` | sampled resident size only: no `RLIMIT_AS` exists (`setrlimit` returns `EINVAL`) | `RLIMIT_AS` at `max(4 × memory_mb, 256 MiB)` behind the sampler | `RESOURCE_EXCEEDED` with `limit_kind: memory`, `timed_out_at_ms: null`, and a measured `peak_memory_kb` — never a `TIMEOUT` or a `SIGNALED` |
| requested `limits.process_count` | `RLIMIT_NPROC` relative to the user's live process count, plus the sampler | same | `RESOURCE_EXCEEDED` with `limit_kind: process_count`, and no process of the run's group survives the response |
| `execution.sandbox.rlimits` | `address_space` absent | `address_space` present | the list is compared against what `src/limits.js` probed, not against a literal, so a host that gains or loses a keyword changes the response rather than the test |

The executable header is the only other platform-specific assertion: Mach-O on
darwin, ELF elsewhere, printed on failure.
