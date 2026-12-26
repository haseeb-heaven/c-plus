# Adversarial suite for the hosted C+ API

Black-box adversarial tests for the hosted compiler API
(`https://cplus-api.vercel.app`). They drive the public HTTP surface only: they
record status, latency, response-schema validity, and a verdict for every probe,
emit a machine-readable JSON report, and write a regression fixture for every
failed probe.

Nothing in this suite modifies production code.

## Two targets, strictly split

| Target | Base URL | What runs |
| --- | --- | --- |
| `--target production` | `https://cplus-api.vercel.app` | Non-destructive contract, parser, schema, filename and size-limit checks only. No resource attacks, no concurrency bursts, no rate-limit or quota exhaustion. Admitted `POST`s are capped by `--max-quota-posts` (default 12, hard cap 20); `GET`s are unlimited. |
| `--target local` | ephemeral `127.0.0.1` server | The same `api/_lib/handler.js` Vercel runs, behind a local `node:http` server (`node website/tests/api-serverless.test.mjs` uses the same pattern). Runs the full P0/P1/P2 suite including WASI timeout, memory, filesystem/network isolation, malformed WASM artifacts, concurrency, rate-limit and daily-quota enforcement. |

**Never run the local-only probes against production.** They are marked
`targets: ["local"]` and are skipped under `--target production`; the runner
also refuses to send an admitted POST beyond the production budget. The
production profile currently sends at most 8 admitted POSTs per run.

Staging tightens the compile/run budgets (`8000 ms` / `4000 ms`) so a runaway
program is stopped quickly on a shared laptop. The real deployment budgets
(`20000 ms` / `25000 ms`) are what the production checks exercise.

## Usage

```sh
# Local staging: full suite, resource attacks included (recommended)
node tests/adversarial/api/run.mjs --target local

# Production: polite, non-destructive checks only
node tests/adversarial/api/run.mjs --target production --max-quota-posts 12

# One or more categories
node tests/adversarial/api/run.mjs --target local --category wasi-timeout,filesystem-isolation

# List probes
node tests/adversarial/api/run.mjs --list

# Replay every recorded regression fixture against local staging
node --test tests/adversarial/api/regressions.test.mjs
```

Exit codes: `0` all probes passed, `1` at least one finding, `2` runner error.

## Categories

| Priority | Category | Target | What it checks |
| --- | --- | --- | --- |
| P0 | `contract` | both | Landing page, `/api/version` limits, `/api/health` assets, known-good check/compile/run, failed compile is never executed. |
| P0 | `request-parser` | both | Truncated/empty/trailing/NUL/invalid-UTF-8/BOM JSON, non-object JSON, deep nesting, wrong/missing content type, wrong methods, preflight, unknown paths, invalid `X-Request-Id`, encoded traversal. |
| P0 | `schema-validation` | mostly local | Missing/wrong-type `source`, `content`, `stdin`, `args`, `options`; compiler-flag rejection; prototype-pollution keys; boundary argv. |
| P0 | `filename-traversal` | both (one) | `../`, absolute paths, backslashes, encoded slashes, NUL, unicode, extension rules and the 64-character name boundary. |
| P0 | `source-size` | both (rejections) | Just under / at / over the 1 MiB source cap, 1.25 MiB body cap (at and +1 byte), 64 KiB stdin cap, multi-byte UTF-8 accounting. |
| P0 | `compiler-crash` | local | Deep nesting, huge identifiers, unterminated literals/comments, NUL/control characters, missing includes, macro bomb, 1 MiB source — every one must produce a compile verdict, never a 5xx. |
| P1 | `wasm-malformed-artifact` | local | Wrong magic/version, truncated/empty/tampered modules, trailing junk; tampered/truncated/empty `cplus-frontend` wasm, corrupted runtime object and sysroot in an isolated temp bundle copy via a child process. |
| P1 | `wasi-timeout` | local | Infinite loop returns `TIMEOUT` at the run budget, output flood returns `RESOURCE_EXCEEDED` at 64 KiB, infinite recursion stays bounded, health recovers afterwards. |
| P1 | `memory-exhaustion` | local | A 256 MiB allocation and a 4 GiB allocation request inside WASI are contained; the server stays healthy. |
| P1 | `filesystem-isolation` | local | `/etc/passwd`, `/proc/self/environ`, `opendir("/")`, and a write to a host `/tmp` path never reach the host filesystem. |
| P1 | `network-isolation` | local | A `connect()` to a local TCP listener never reaches the listener. |
| P2 | `concurrency` | local | Four concurrent checks and two concurrent runs; both concurrent runs must compile and exit 0. |
| P2 | `rate-limit` | local | With `CPLUS_API_RATE_LIMIT_REQUESTS=3`: 3 admitted, 4th `429 rate-limited` with `Retry-After`, other IP unaffected, window resets. |
| P2 | `quota` | local | With `CPLUS_API_DAILY_QUOTA=2`: 2 admitted, 3rd `429 quota-exceeded` with a reset time, other IP unaffected. |
| P2 | `response-consistency` | local + one live GET | Same request twice yields the same response shape and deterministic fields; compile artifacts have the same SHA-256. |
| P0-P1 | `artifacts` | local | Default compile returns metadata without `inline_base64` and issues a caller-bound retrieval id; opt-in returns valid wasm bytes byte-identical to retrieval; another caller, an unknown id and a malformed id are all 404 `artifact-not-found`; an over-limit inline module reports the reason and omits bytes without truncation; TTL expiry returns 404. |

## Reports

Default output directory: `tests/adversarial/reports/`.

- `report-<target>-<timestamp>.json` — one file per run
- `latest-<target>.json` — most recent run for that target
- `latest.json` — most recent run overall

The report shape is described in [`REPORT_SCHEMA.json`](REPORT_SCHEMA.json).
Counts are broken down by verdict, category and priority; every probe entry
carries the exact request summary, status, latency, schema validity, verdict and
a sample of the response; `findings` lists everything that did not pass with a
severity.

## Regression fixtures

Every failed probe writes `tests/adversarial/api/regressions/<probe-id>.json`
containing the exact request (large bodies are stored as a reproducible recipe),
the violated assertion and the observed response. `regressions.test.mjs` replays
all fixtures against local staging (never production), so a fixed defect turns
the failing test green. Do not delete a fixture when a defect is fixed; it is the
regression test.

## Findings discovered by this suite

See the completion report and the fixtures present under `regressions/`.
Known real defects (test code only, API not patched):

1. **Filename length cap is 67, not 64** — `source.filename` is validated with
   `^[A-Za-z0-9._-]{1,64}\.cp$`, so the 64-character stem plus `.cp` is accepted
   as a 67-character filename (`filename-67-char-total`).
2. **`options: null` is silently accepted** as if omitted — `body.options ?? {}`
   coalesces `null` to `{}` instead of rejecting a non-object
   (`schema-options-null`).
3. **`Content-Type: application/jsonx` is accepted** because the check is a
   prefix match (`startsWith("application/json")`) instead of an exact media
   type (`parser-content-type-prefix-confusion`).
4. **Concurrent `/api/run` requests collide in the warm worker** — two
   simultaneous runs share one `Sandbox` that rejects the second with
   `compile.status: "FAIL"` / `The compiler is already running a program`
   instead of queueing or returning a busy problem. The second request's
   compile verdict is a false assertion about the submitted program
   (`concurrency-2-tiny-runs`). The same busy rejection was observed once on
   production during a sequential `/api/run` probe, i.e. when another
   invocation shared the warm instance.
5. **A deeply nested source crashes the lowering frontend and poisons the warm
   worker** — 2,000 nested blocks trap the frontend wasm (`memory access out of
   bounds`), the handler reports it as a plain `compile.status: "FAIL"` with no
   diagnostics, and every later request on the same warm instance fails with
   the same error until the worker is recycled (`compiler-deep-blocks`,
   `compiler-worker-recovers-after-deep-blocks`).
6. **Compile-budget exhaustion drops `timing.total_ms`** — when the compile
   budget expires, `compileOnly` returns a `timedOut` outcome without
   `elapsedMs`, so the 200 response has `timing: {}` instead of the documented
   `timing.total_ms` (`compile-budget-exhausted-response-shape`).

### Production-only observations (Vercel platform, 2026-12-24)

These were seen during an exploratory production probe run and are not in the
default production profile (they cannot all be asserted against the local
handler):

- A 50,000-deep nested JSON array returned `500 FUNCTION_INVOCATION_FAILED`
  from Vercel; the local handler returns `422` for the same body.
- Malformed JSON bodies are rejected by Vercel's body parser with a `400` whose
  body and content-type are empty, instead of the handler's
  `urn:cplus:problem:invalid-json` JSON problem.
- Unknown paths are answered by Vercel with its plain-text `404 NOT_FOUND`
  page, not the handler's JSON 404 problem.
- One sequential `/api/run` returned `compile.status: "FAIL"` with backend log
  `The compiler is already running a program` (same defect as #4).

## Machine safety

- Bounded probes only: no fork bombs, no repeated allocations, no unbounded
  loops. Each request has an explicit HTTP timeout and each run uses the staged
  4 s budget.
- Run one target at a time; the machine is Haseeb's laptop (8 GiB RAM).
- `protocol production` performs no attack traffic and respects the per-IP
  quota budget.
