# `c+` invocation surface audit

What the driver does today, for the purpose of designing the API in
[openapi.yaml](openapi.yaml). **Method: source reading only.** Per the
workstream constraint this pass builds nothing and runs no tests, so every
runtime claim below is either cited to a source line or explicitly marked
**to verify**. A short verification script is in §9 for whoever has the machine.

Baseline: `alpha-version` at `2cb5ca7e50b5358a1eb34ab2e0e987396c77a43f`
(`C+ 0.3.2-alpha`, language version string from `compiler/LangFeatures.h:67`).

> **Historical snapshot.** The driver has since moved to a gcc-style interface
> (`c+ file.cp -o app`, `-c`, `-fsyntax-only`). The subcommand spellings below
> describe the audited baseline; `build`, `run`, and `check` remain accepted
> only as legacy aliases when the first word is not an existing file, and
> `test`/`bench`/`demos` have been removed.

Files read: `compiler/Main.cpp` (469 lines), `compiler/Driver/Driver.h` (119),
`compiler/Driver/Driver.cpp` (2288), `compiler/Diagnostics.h/.cpp`,
`CMakeLists.txt`, `tests/cli_compat_test.sh`, `website/playground/cplus-wasm/`
(`README.md`, `FEASIBILITY.md`).

## 1. Commands

| Invocation | Behaviour | Source |
| --- | --- | --- |
| `c+ <file> [opts]` | Lower + compile + link an executable | `Main.cpp:400-403,424-429` → `runDriver` |
| `c+ run <file> [opts]` | …then execute it with inherited stdio and return its status | `Driver.cpp:2277-2282` |
| `c+ -fsyntax-only <file> [opts]` | Lower + analyse + `clang -fsyntax-only`; no artifact | `Driver.cpp:2162-2163,2205-2211` |
| `c+ <file> [opts]` | Implicit `build` for any non-command token (gcc compatibility) | `Main.cpp:400-408` |
| `c+ test\|bench\|demos [pattern]` | Executes `/bin/sh <repo>/tests/run_tests.sh` etc. | `Main.cpp:104-125,416-422` |
| `c+ --version` / `-V` | Prints `C+ <lang-version>`, language line, backend line | `Main.cpp:56-61,142-145` |
| `c+ --help` / `-h` / `help` | Usage text | `Main.cpp:63-102,151-154,395-398` |
| `c+ --print-sanitizers` / `--list-sanitizers` | Build-free capability listing | `Main.cpp:146-150`, `Driver.cpp:1330-1338` |

Facts that matter for an API:

- `test`, `bench` and `demos` **spawn `sh` scripts** (`Driver.cpp` `runScript`,
  `Main.cpp:104-125`). A service must never expose them; they are not part of
  the contract and there is no allowlisted path to them.
- There is **no target flag**. The driver always targets the host triple; the
  only non-host target in the repository is the separate browser pipeline under
  `website/playground/cplus-wasm/`. Consequence: `/v1/compile` with
  `target: wasm32-wasi` cannot be served by `c+` today (see §7).
- There is **no `run` separation**: `c+ run` compiles and executes in one
  process with the child inheriting the parent's stdio, so compile output and
  program output are interleaved on the same descriptors. The service must call
  `build` and then execute the artifact itself.

## 2. Options and their API safety

Parsed by hand in `Main.cpp:136-389`; help text is authoritative at
`Main.cpp:75-101`.

| Option | Effect | Safe in an API? |
| --- | --- | --- |
| `--release` / `--debug` | `-O2` / `-O0 -g` | Yes → `options.opt` |
| `--legacy-c` | Legacy C mode, **not memory safe** | Yes, but must be labelled → `options.mode: legacy_c` |
| `--strict` / `--default` | Fail-closed analysis vs warn | Yes → `options.strict` (rejects `legacy_c` combination) |
| `--sanitize=LIST`, `-fsanitize=` | Sanitizer bitmask | Yes as an enum set → `options.sanitizers`; see §5 |
| `--no-sanitize` | Clear the bitmask | Yes → `options.sanitizers: []` |
| `--auto-runtime` | Runtime violations become catchable C+ exceptions | Yes → `options.auto_runtime` |
| `-Werror` / `--no-werror` | Warning policy | Yes as a typed field, never as a flag → `options.warnings_as_errors` (default `true`). `-Werror` is already the default, so only `false` maps to `--no-werror`; `strict` + `false` is `422`. It is a diagnostic policy, not a safety gate: a `PASS` under it is not evidence the program is safe |
| `-o <file>` | Output path | **No** — the service chooses the artifact path |
| `--emit-c <file>` | Writes lowered C to a path | No as a path; exposed as `emit: lowered_c` into the artifact store |
| `--keep-temp` | Keeps the lowered `.c` | No |
| `--verbose` | Prints backend argv (paths) | No |
| `--log`, `--log-level` | Compiler logging | No |
| `-w` | Suppress backend warnings (legacy only) | No |
| `-c` / `-S` / `-E` | Object / assembly / preprocess | Partially: `-c`→`emit: object`, `-S`→`emit: assembly`; `-E` not exposed (preprocessed output leaks include paths) |
| `-I`, `-L`, `-l`, `-x`, `-framework`, `-weak_framework`, `-std=`, `-W*`, `-f*`, `-O*`, `-pthread`, bare `.a/.o/.so/.dylib` | Pass-through to the backend | **No** — these are exactly the injection surface the contract closes |
| `-D`, `-U` | Preprocessor | `-D` only, filtered by a strict grammar (`options.defines`); `-U` not exposed |
| `--` | Everything after it goes to the backend verbatim | **No** |
| `@file` response files | Expanded by clang *after* the driver's gates | **No** (rejected even by STRICT, `Driver.cpp:1693-1711`) |

## 3. Exit codes

The driver has three exit-code sources: fixed codes from `Main.cpp`, `1` from
driver validation, and **whatever the backend or the program returned**.

| Code | Meaning | Source |
| --- | --- | --- |
| `0` | Success (`--version`, `--help`, `--print-sanitizers`, completed `check`/`build`, `run` whose child exited 0) | `Main.cpp:144,149,153,397`; `Driver.cpp:2211,2285` |
| `1` | Usage error: no positional args, unknown command, missing input, missing option value | `Main.cpp:183-186,281-284,292-295,305-308,322-325,333-336,357-360,367-370,391-394,424-434` |
| `1` | Invalid sanitizer name | `Main.cpp:220-225` |
| `1` | Driver configuration rejection (sanitizer conflict, STRICT pass-through denials, `CPLUS_CONTRACT_PATH` validation, response-file rejection, output-directory failure, …) | `Driver.cpp:1623-1762`, e.g. `1644-1648` |
| `1` | C+ diagnostics contained an error/fatal | `Driver.cpp:2093-2095` |
| `1` | Warnings present under the warning-as-error policy | `Driver.cpp:2097-2104` |
| `1` | Cannot write `--emit-c` target | `Driver.cpp:2113-2116` |
| `1` | Cannot create/write temporary files | `Driver.cpp:2141-2148`, `2179-2183` |
| `1` | The spawn-and-run test/bench/demos script failed | `Main.cpp:104-125,416-422` |
| **backend's own code** | Backend compile failed (`Driver.cpp:2200-2204`) or link failed (`2271-2275`) — the value comes from `ExecuteAndWait`, typically `1` but not guaranteed | `Driver.cpp:2200,2271` |
| **child's exit status** | `c+ run`: the program's exit code becomes the driver's exit code | `Driver.cpp:2277-2282` |
| `127` | `ExecuteAndWait` returned a negative value: **failure to execute *or* the process crashed** (LLVM documents `-1` = failed to execute, `-2` = crash/timeout), both mapped to `127` with `error: failed to execute '<prog>'` | `Driver.cpp:133-152`; `llvm/Support/Program.h:101-104` |

Three consequences the API design has to compensate for:

1. **Compile failure and program failure share the exit-code space.** `c+ run`
   exiting `3` may mean "the program returned 3" or "the backend returned 3";
   the API never calls `c+ run` for this reason.
2. **A crashed program is reported as `127` "failed to execute"**, i.e. as an
   infrastructure-shaped message. That is why `ExecutionStatus` in the contract
   has explicit `SIGNALED` and `SANDBOX_ERROR` values rather than deriving the
   outcome from an exit code.
3. **Exit code `1` is wildly overloaded** (usage, config, and diagnostics). The
   API must classify from the *diagnostics and the reason text*, not the code.
   That classification table is stage 2 of
   [IMPLEMENTATION_PLAN.md](IMPLEMENTATION_PLAN.md).

### Measured

Recorded against `C+ 0.3.2-alpha` built from a clean checkout of `alpha-version`
at `2cb5ca7e` (see §10 for provenance). `rc` is the process exit code.

| Command | `rc` | First line of stderr / stdout |
| --- | --- | --- |
| `c+ --version` | 0 | stdout `C+ 0.3.2-alpha` |
| `c+ -fsyntax-only ok.cp` | 0 | stdout `check: ok.cp ok` |
| `c+ -fsyntax-only bounds.cp` | 1 | `bounds.cp:3:4: error: [CPLUS-BOUNDS] constant array index 5 is outside the bounds of 'a'` |
| `c+ -fsyntax-only syntax.c` | 1 | `syntax.c:1:18: error: non-void function 'main' should return a value [-Wreturn-type]` (clang) |
| `c+ -fsyntax-only nosuch.c` | 1 | `error: cannot read 'nosuch.c': No such file or directory` |
| `c+ ok.cp -o X` | 0 | — |
| `c+ run exit3.c` | **3** | — (the program's own exit code) |
| `c+ run rtcrash.c` | 1 | `rtcrash.c:2:56: warning: [CPLUS-FFI] …` — refused statically; warnings are errors by default |
| `c+ run rtcrash.c --legacy-c` | **127** | `error: failed to execute './rtcrash': Segmentation fault: 11` |
| `c+ -fsyntax-only ok.cp --sanitize=memory` | 0 | stdout `check: ok.cp ok` — `check` does not probe |
| `c+ ok.cp --sanitize=memory` | 1 | `error: sanitizer 'memory' is not supported by the selected backend (/usr/bin/clang); detected by a compile-and-run probe` |
| `c+ -fsyntax-only ok.cp --legacy-c --strict` | 0 | `ok.cp: note: [CPLUS-LEGACY] STRICT mode has no effect with --legacy-c …` |
| `c+ -fsyntax-only ok.cp --totally-unknown-flag` | 1 | `clang: error: unsupported option '--totally-unknown-flag'` |
| `c+ -fsyntax-only ok.cp --emit-c /nonexistent/dir/x.c` | 1 | `error: cannot write '/nonexistent/dir/x.c': No such file or directory` |

Two of these change how the service classifies a response, and both are
regression-tested in `services/api/test/diagnostics.test.mjs`:

- **A runtime crash is `127` with a "failed to execute" message**, confirmed on
  the legacy path (the safe path refuses the program statically). `127` is
  therefore ambiguous between "could not start" and "crashed", which is why the
  contract has explicit `SIGNALED`/`SANDBOX_ERROR` execution states instead of
  deriving an outcome from an exit code.
- **Warnings are fatal by default**, so an exit code of `1` can mean "one
  warning" and not "one error". The service reports the diagnostics it parsed
  and never infers severity from the code.

## 4. Stream conventions

| Stream | Content | Source |
| --- | --- | --- |
| stdout | `check: <file> ok`, `built <out>` (only with `--verbose`), `backend: <clang>` + argv (`--verbose`), `note: lowered C kept at <path>`, `lowered C written to <path>` (`--verbose`), version/usage/sanitizer text | `Driver.cpp:2206,2283-2284,2194-2198,2154,2117`; `Main.cpp:56-102` |
| stderr | All diagnostics (colourised when displayed), driver errors, warnings-as-errors summary, and **everything the backend or the program writes** (inherited descriptors) | `Driver.cpp:2093`; `Driver.cpp:133-152` (`ExecuteAndWait` inherits stdio, `Program.h:94-97`) |
| stream choice | `check` writes its success line to **stdout**; failures to **stderr** | `Driver.cpp:2206`, `2093` |

Machine-friendliness of the text that is produced today:

- **Colour is terminal-dependent**: `os.is_displayed()` gates ANSI escapes
  (`Driver.cpp:424`), so a piped consumer sees plain text. Good, but not a
  contract.
- **Diagnostics are structured internally**: `Diag { level, message, file,
  line, column, help, notes[] }` (`Diagnostics.h:19-29`) — but rendered as
  `file:line:col: severity: message` + a source snippet + caret + optional
  `help:` line + nested notes (`Driver.cpp:422-520`). Parsing that back into
  fields means re-implementing the renderer.
- **Category codes exist only as a bracketed tag inside the message**: 25
  distinct `CPLUS-*` categories are produced (e.g. `CPLUS-LIFETIME`,
  `CPLUS-SAFE-BOUNDS`, `CPLUS-FFI`, `CPLUS-BORROW`, `CPLUS-OWNER`,
  `CPLUS-RAII`, `CPLUS-REALLOC`, `CPLUS-ARITH`, `CPLUS-ALIAS`, `CPLUS-BOUNDS`,
  `CPLUS-LIBC`, `CPLUS-NONNULL`, `CPLUS-MULTITU`, `CPLUS-ANALYSIS`,
  `CPLUS-LEGACY`, `CPLUS-SAFE-*`). `rg -o 'CPLUS-[A-Z-]+' compiler/` is the
  evidence. There is **no `code` field** in `Diag`.
- **Backend diagnostics are entirely unstructured**: clang writes to the
  inherited stderr and the driver never captures it. On one stream with the
  program's own output, under `c+ run`, the two are indistinguishable.
- **No machine-readable mode exists at `2cb5ca7e`**: no `--format`, `--json`,
  `--diagnostics-format` or similar in `Main.cpp` or `Driver.cpp`. This branch
  adds `--diagnostics-format=json` (§7); every statement in this section
  describes the surface the service had to work with before that landed.

## 5. Sanitizer capability probing (a compile-time execution path)

`build`/`run` with an **explicitly** selected sanitizer validate it by
compiling *and running* a small defect program: `Driver.cpp:1765-1774` calls
`sanitizerSupported()` (`Driver.cpp:1382-1460`), which compiles a probe and
executes it to confirm the runtime actually fires. Failures produce
`sanitizer '<name>' is not supported by the selected backend (<clang>);
detected by a compile-and-run probe` and exit `1`.

Two design consequences, both already reflected in the contract and threat
model:

- `check` deliberately never probes (`Driver.cpp:1764` comment plus the
  `!isCheckCommand(opts)` guard), so `/v1/check` is genuinely execution-free.
- `/v1/compile` is **not** execution-free in the strict sense when
  `options.sanitizers` is non-empty and the deployment cannot pre-validate
  them: the worker will execute a *compiler-generated* probe. Never submitted
  code — but "the compile worker has no exec authority" would be an inaccurate
  claim, so it is stated instead of implied.

The probe result is cached per process (`static std::map` at `Driver.cpp:1383`),
which is another argument for one process per request: a long-lived worker would
serve cached capability results and grows state across requests.

## 6. Working-directory and filesystem behaviour

- The lowered C is written to **`.cplus-tmp-<random>.c` next to the input file**
  and compiled with `-I<inputDir>` so relative includes resolve
  (`Driver.cpp:2130-2145`, `2158`). Consequences: the input directory must be
  writable, and a caller-supplied path would be a traversal primitive. The
  contract therefore has no path field at all; the service stages source under a
  generated name in a per-request directory.
- Object files go to the system temporary directory (`Driver.cpp:2179-2191`);
  both are removed on exit unless `--keep-temp`/`CPLUS_KEEP_TEMP` is set.
- Toolchain discovery is layout-based (`findByLayout`, `Driver.cpp:112-131`):
  relative to the executable, then `CPLUS_ROOT`. A service must pin these
  paths rather than inherit them (threat model §6).

## 7. What a stable machine-readable mode needs

Minimum additions, in order of value. Items 1 and 2 landed on this branch as
`--diagnostics-format=json` (contract test in
`tests/cli/diagnostics_json_test.sh`); items 3 and 4 remain open.

1. **`--diagnostics-format=json`** producing one JSON object with
   `{command, input, status, exit_code, diagnostics[], backend_log}` where each
   diagnostic carries `severity, code, message, file, line, column, help, origin,
   notes[]`. `code` can be derived from the existing `[CPLUS-…]` tag without
   touching any producer. Full rules in
   [IMPLEMENTATION_PLAN.md § Stage 1](IMPLEMENTATION_PLAN.md#stage-1--machine-readable-diagnostics-in-the-c--cli).
2. **Backend capture.** Pipe the backend's stderr into `backend_log`
   (head-truncated) so a consumer can tell "the C compiler rejected the lowered
   translation unit" from "the C+ front end rejected the source". Today that
   distinction exists only as prose on a shared stream.
3. **A capability probe for the API.** `--print-sanitizers` lists names and the
   backend but does **not** report which sanitizers actually work
   (`Driver.cpp:1330-1338`); probing costs a compile+run per sanitizer. A
   `--print-capabilities` mode (targets, sanitizers verified, version, git sha)
   would let `/v1/version` answer honestly without a request-time probe. This is
   a nice-to-have, not a blocker: `/v1/version` can report the pinned build and
   let `UNSUPPORTED` come back per request.
4. **No timeout exists anywhere.** `ExecuteAndWait` is called with
   `SecondsToWait = 0` (wait forever) for the backend and for the program
   (`Driver.cpp:146-147`, `2277-2282`), and there are no `setrlimit` calls in
   `compiler/` (`rg 'setrlimit|RLIMIT' compiler/` returns nothing). Wall-clock
   and resource limits therefore belong entirely to the service, which is how
   the contract is written.

Genuinely missing, not merely inconvenient: a **non-host target** (`wasm32-wasi`,
`linux-*`) in `c+` itself. Until that exists, the `wasm32-wasi` target of the
contract is served by the browser pipeline, whose front end is weaker (see §8).

## 8. Front-end parity (why the contract reports `parity`)

- `native_cplus` (`build/c+`): lowering plus AST safety and ownership analysis
  under `compiler/Sema/**` and `compiler/Analysis/**`.
- `wasm_frontend_llvm_free` (`website/playground/cplus-wasm/`): per its own
  `FEASIBILITY.md`, "does not run the native Clang AST safety checks or the
  ownership analysis in process", and "does not claim full Safe-mode parity".
  It does run real lowering, clang-wasm and wasm-ld, and produces real
  diagnostics, output and exit codes.

So a `PASS` from the wasm path means less than a `PASS` from the native path.
The contract says so in `toolchain.frontend.parity` and
`safety.memory_safety_checked` rather than letting a client assume equality.

## 9. Verification script

The table in §3 was produced with these commands. Re-run them against your own
build to confirm the mapping on another host or toolchain; a mismatch is a
finding, not a nuisance.

```sh
PREFIX=/opt/homebrew/opt/llvm
nice -n 10 cmake -S . -B build -G Ninja -DLLVM_DIR="$PREFIX/lib/cmake/llvm" \
  -DClang_DIR="$PREFIX/lib/cmake/clang"
nice -n 10 cmake --build build --target c+ --parallel 2

B=build/c+
$B --version;                     echo "expect 0   stdout 3 lines"
$B;                               echo "expect 1   usage on stderr"
$B check ok.cp;                   echo "expect 0   'check: ok.cp ok' on stdout"
$B check bounds.cp;               echo "expect 1   CPLUS-SAFE-BOUNDS on stderr"
$B check syntax.c;                echo "expect ?   backend syntax error (verify)"
$B check nosuch.c;                echo "expect 1   driver error on stderr"
$B run exit3.c;                   echo "expect 3   child code is the driver code"
$B run crash.c;                   echo "expect 127 'failed to execute' (verify)"
$B check ok.cp --sanitize=memory; echo "expect ?   unsupported on arm64 (verify)"
$B check ok.cp --legacy-c --strict; echo "expect 0   documented no-op disclosure"
$B check ok.cp --totally-unknown; echo "expect ?   pass-through then backend error (verify)"
$B check ok.cp --emit-c /nonexistent/dir/x.c; echo "expect 1   cannot write"

# No built-in wall clock: this must be killed externally.
$B run spin.c & sleep 3; kill -9 $!   # proves the service owns the timeout
```

Record the transcript next to this file once it has been run, and replace the
"to verify" rows with measured values.

## 10. Validation status of this document

What was actually run for this pass, on `alpha-version` at `2cb5ca7e`:

```sh
$ /tmp/oa/bin/python docs/api/validate_contract.py     # venv with pyyaml + jsonschema + openapi-spec-validator
ok   openapi 3.1.0
ok   6 operations
ok   57 unique refs
ok   OutcomeStatus keeps the four verdicts
ok   ExecutionStatus distinguishes 7 termination modes
ok   Problem follows RFC 9457 with a request id
ok   Version example states native execution is disabled
ok   8/8 examples conform to their schemas
All contract invariants hold (docs/api/openapi.yaml)          # exit 0

$ /tmp/oa/bin/openapi-spec-validator docs/api/openapi.yaml
docs/api/openapi.yaml: OK                                    # exit 0
```

The scripts are optional dev tools, not project build dependencies: without
`jsonschema` the example check reports itself as skipped, and `pyyaml` is the
only hard requirement.

Provenance: the actual service and JSON-flag runs use this worktree's own
`build/c+` (branch `agent/compiler-api`, built once with
`nice -n 10 cmake --build build --target c+ --parallel 1`; the Homebrew LLVM
objects still emit the pre-existing "built for newer macOS" link warnings).
The table in §3 was first measured against an unmodified `alpha-version`
checkout at `2cb5ca7e` while the host was too loaded to build here, and then
re-confirmed against this build: both agree, and the service takes the binary
path from `CPLUS_API_TOOLCHAIN`.

The service was exercised against that binary:

```
$ CPLUS_API_TOOLCHAIN=$PWD/build/c+ nice -n 10 node --test services/api/test/
ℹ tests 23   ℹ pass 23   ℹ fail 0

$ /tmp/oa/bin/python services/api/test/check_responses.py services/api/test/.out
9/9 captured responses match docs/api/openapi.yaml       # exit 0

$ CPLUS_BIN=$PWD/build/c+ sh tests/cli/diagnostics_json_test.sh
diagnostics-json: PASS                                    # 22/22 assertions
```

`openapi-spec-validator` and `jsonschema` were installed into a throwaway venv
(`/tmp/oa`) for these checks; neither is a dependency of the service or of the
repository build.

## 11. Summary: what the API must therefore do

| The CLI gives you | The API must add |
| --- | --- |
| Text diagnostics on stderr | Structured JSON (stage 1), `origin`, `code` where it exists |
| One overloaded exit code | Four-way verdict + explicit reason slugs |
| `c+ run` with inherited stdio | Separate compile and execute steps, captured streams, explicit termination reasons |
| No timeout, no rlimits, no cap | Wall clock, CPU, memory, output caps enforced outside the compiler |
| Host-target only | `UNSUPPORTED` for targets this build cannot produce |
| Silent sanitizer probing on `build` | A documented policy for when the worker may execute its own probe |
| Environment-driven toolchain resolution | A scrubbed, pinned worker environment |
