# Testing the C+ compiler API

`test/e2e.test.mjs` drives the *deployed* service: real `bin/cplus-api.js` child
processes answering HTTP requests, and the real `build/c+` compiler. The other
two suites call the same modules in-process — `test/branches.test.mjs` for
module-level decision points (configuration, classification, argument building,
stream limits) and `test/service.test.mjs` for the service and HTTP server
objects directly — because several guards are only reachable through a seam that
no HTTP client can produce deterministically. The only test double is a stub
toolchain, used where a real compiler cannot produce a deterministic failure
(see [Why a stub toolchain exists](#why-a-stub-toolchain-exists)).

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

Three suites run: `e2e.test.mjs` (HTTP end to end), `branches.test.mjs` (module
decisions in process), `service.test.mjs` (service and server in process). The
in-process suites exist for coverage, not convenience: they can hand the service
a zero TTL, an unwritable artifact directory, or a toolchain path that cannot be
executed, which an HTTP-only suite cannot arrange without racing the clock.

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

Last full run on the reference host (`C+ 0.3.2-alpha`, macOS arm64, Node 26.15):

| Command | Exit | Result |
| --- | --- | --- |
| `npm test` | 0 | 148 tests, 147 pass, 1 skipped (UNSUPPORTED, see below), 0 fail |
| `npm run coverage` | 0 | same tests, coverage table below |
| `python3 test/check_responses.py test/.out` | 0 | 9/9 captured responses conform |
| `python3 ../../docs/api/validate_contract.py` | 0 | invariants hold, 8/8 examples conform |

## Coverage

`npm run coverage` on the reference host, after the in-process suites landed:

```
---------------------------------------------------------------
file            | line % | branch % | funcs % | uncovered lines
---------------------------------------------------------------
src             |        |          |         |
 artifacts.js   | 100.00 |   100.00 |  100.00 |
 config.js      | 100.00 |   100.00 |  100.00 |
 diagnostics.js | 100.00 |    97.87 |  100.00 |
 executor.js    | 100.00 |    95.00 |  100.00 |
 pipeline.js    | 100.00 |    98.44 |  100.00 |
 problem.js     | 100.00 |   100.00 |  100.00 |
 server.js      | 100.00 |    98.68 |   93.75 |
 service.js     | 100.00 |    99.19 |  100.00 |
 toolchain.js   | 100.00 |    96.30 |  100.00 |
 validate.js    | 100.00 |   100.00 |  100.00 |
---------------------------------------------------------------
all files       | 100.00 |    98.81 |   99.17 |
---------------------------------------------------------------
```

No `/* c8 ignore */`, no `/* node:coverage ignore */`, no exclusions beyond
`test/` itself, and no assertion was weakened to reach a number. **Every line is
covered.** What remains is ten guarded fallbacks, each argued below.

### Test seams these suites needed

Four small changes to `src/`, none of which changes behaviour:

| Change | Why |
| --- | --- |
| `config.js`: `defaultToolchain(root = REPO_ROOT)` | The `"build/c+"` vs `"c+"` decision could only be exercised by moving a real build out of the tree. As a parameter, both halves are one call. |
| `config.js`: `sweepIntervalMs` config field, default `Math.min(artifactTtlMs, 60_000)` | The sweeper timer was pinned to the TTL, so proving "a sweep does not reclaim a live artifact" needed a 60 s wait. The default is unchanged. |
| `server.js`: `writeSafely` exported | Its two guards (`res.writableEnded`/`res.destroyed`, and the `writeHead` catch) are unreachable through a peer that behaves; they are now called directly with a destroyed response. |
| `toolchain.js`: `killGroup` exported | Same reason: the process-group fallback needs a dead group, which a real child cannot be made into deterministically. |

### Branches that coverage still reports as untaken

Each is a guard whose condition cannot be false given the invariant above it.
They stay because removing them turns a defensive fallback into a crash:

| Location | Code | Why it cannot run |
| --- | --- | --- |
| `diagnostics.js:34` | `match.groups.message ?? ""` | All three line patterns (`LOCATED`, `FILE_ONLY`, `UNLOCATED`) declare a required `(?<message>.*)` group, so a match without one is impossible; the fallback is a type guard over `RegExp` groups. |
| `executor.js:45` | `run.code ?? null` | Reached only when the child neither timed out, nor exceeded its output cap, nor was signalled. In that case `child_process` always reports a numeric `code`; a null code means a signal, which returns at line 44. |
| `pipeline.js:72` | second `return { status: "FAIL", reason: null }` | Dead by construction: `hadError` implies an `error`/`fatal` diagnostic, and such a diagnostic is either located (line 70 returns) or has no code and no file, so its origin is `driver` and line 71 returns `UNSUPPORTED` first. |
| `server.js:68` | `req.url ?? "/"` | `http.createServer` always parses a request target into `req.url`; a message without one is rejected by the parser before a handler runs. |
| `server.js:89` | `res.on("error", () => {})` | A response `error` fires only when a peer vanishes mid-write, and every write is already gated by `res.writableEnded`/`res.destroyed`; on this host the write to a dead socket returns instead of erroring, so the handler has nothing to observe. It stays so a vanished peer cannot crash the process. |
| `service.js:90` | `cache.sanitizers ?? []` | `refreshToolchain()` always assigns `cache.sanitizers` (to `[]` at worst, through `.catch`), and `capabilities()` is only reachable after a successful refresh. |
| `service.js:120`, `service.js:149` | `error.message ?? error` | `runToolchain` only rejects with an `Error` — a spawn failure or the child's own `error` event — so `.message` is always a string (possibly empty, which is not nullish). |
| `toolchain.js:174`, `toolchain.js:177` | `if (settled) return;` and `if (killTimer) clearTimeout(killTimer);` in the child `error` handler | A child `error` fires for a spawn failure, which happens before any timer settles the job, or for a failed kill, which `killGroup` already catches. Node does not emit `error` for a child that has been reaped, so `settled` is false whenever this handler runs. |

Two guards listed in the previous revision of this file — `writeSafely`'s
`catch` (`server.js:15-16`) and `killGroup`'s inner `try` (`toolchain.js:26-31`)
— are now covered directly rather than argued, which is why both helpers are
exported.

## What coverage does not prove

- **That the boundary is a sandbox.** `process_group_rlimits` bounds CPU, file
  size and output, and kills the process group on time or on disconnect. It does
  not deny the filesystem or the network, and it does not cap memory or process
  count. The suite asserts that the response *says* this; it cannot assert
  isolation that does not exist, so test 9 reports UNSUPPORTED rather than pass.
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

1. **`--auto-runtime` cannot link.** `compiler/Sema/CPlusRewriter.cpp` emits
   `extern void cplus_set_auto_runtime(int)` and a constructor that calls it, but
   no object in `runtime/`, `stdlib/` or `libc/` defines the symbol, so every
   `auto_runtime: true` build fails at link with
   `Undefined symbols: _cplus_set_auto_runtime`. The suite asserts the flag
   reaches the toolchain and that a `FAIL` names the symbol; it will keep passing
   when the symbol is added and the build starts to succeed. Owner: compiler /
   runtime, not this service.
2. **`fetch`'s `AbortController` does not test cancellation.** It stops waiting
   but leaves the socket open, so the server never sees a disconnect. The
   cancellation tests drop a raw TCP connection; before that change, a cancelled
   queued request stayed in the queue and was later promoted and executed.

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
request, 4 MiB file size, 1 s CPU. A GitHub runner is slower per core, so a
compile that takes 0.3 s here can take 2 s there. Two consequences, both
deliberate:

- The suite runs serially (`--test-concurrency=1`, pinned in `package.json`)
  because two C+ compiles at once exceed the wall budget on a small host and a
  correct `UNKNOWN` would read as a failure.
- Every timing assertion states what it must observe rather than assuming a
  schedule: the disconnect test requires the worker to be busy *before* the drop
  and idle *after*, inside the budget; the CPU-budget test asks for a 1 s CPU
  limit under a 10 s wall limit; the CTL compile uses the contract's 10 s
  maximum. No test asserts a duration.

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

The executable header is the only other platform-specific assertion: Mach-O on
darwin, ELF elsewhere, printed on failure.
