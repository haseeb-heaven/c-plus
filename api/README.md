# C+ compiler API — hosted functions

The `/v1` service in [`services/api/`](../services/api/README.md) runs the native
`c+` toolchain and needs a machine to run it on. These functions answer the same
kind of request from a serverless deployment by running the WebAssembly compiler
the browser playground already uses: the C+ lowering frontend, Clang wasm and
wasm-ld, with the linked module executed under the WASI shim.

| Endpoint | Does | Executes submitted code |
| --- | --- | --- |
| `GET /api/version` | API version, engine, capabilities, limits, auth mode | no |
| `GET /api/health` | Every bundled asset the pipeline needs, plus the execution sandbox | no |
| `POST /api/check` | Compile verdict and diagnostics | no |
| `POST /api/compile` | Compile verdict plus the linked module (`wasm_module`) | no |
| `POST /api/run` | Compile verdict, then runs the module | **yes, in WASI** |

Statuses, diagnostics and problem types are the `/v1` contract's, imported from
the same modules (`services/api/src/*`) rather than restated, so a client that
understands one understands the other.

## What is different about this engine

- **No native safety analysis.** The lowering path runs the C+ checks that live
  in the frontend (static bounds, non-null, RAII, exception frames) but not the
  native AST ownership analysis, so every response reports
  `safety.memory_safety_checked: false`.
- **A real sandbox, unlike `/v1`.** A submitted program gets no host filesystem
  (the WASI filesystem is in-memory and nothing is preopened) and no sockets —
  the WASI build has no socket calls at all. `/v1` reports
  `filesystem: not_isolated, network: enabled` for the same program.
- **No compiler flags.** The lowering path takes fixed arguments, so
  `options.strict`, `options.opt`, `sanitizers`, `defines` and the rest are
  rejected with `422` and the field named, instead of being accepted and
  ignored.
- **`mode` is `safe` only.** `legacy_c` needs the native toolchain: use `/v1`.

## Limits

| Limit | Value |
| --- | --- |
| Source | 1 MiB |
| stdin | 64 KiB |
| argv | 16 entries, 128 characters each |
| Captured stdout + stderr | 64 KiB, then `RESOURCE_EXCEEDED` with truncation flags |
| Compile budget | 20 s |
| Run budget | 25 s, then `TIMEOUT` |

A program that never returns cannot be signalled once it is inside
`wasi.start`, so the pipeline runs in a worker thread the handler terminates
when the budget expires. Both budgets can be tightened (or raised further on a
plan that allows it) with `CPLUS_API_COMPILE_BUDGET_MS` and
`CPLUS_API_RUN_BUDGET_MS`.

These are not laptop numbers: on the deployed functions a trivial compile and
run takes 6-9 s and one that includes the whole managed-string header takes
15–18 s, against roughly 1 s for the same program locally, because Clang and LLD
are instantiated per request. The function limit is 60 s.

## Authentication

Set `CPLUS_API_KEYS` to a comma-separated list and every compile and run
requires `Authorization: Bearer <key>`. Without it `GET /api/version` reports
`auth: "none"` and the compiler is public.

**That is how the current deployment runs: anyone with the URL can compile and
execute.** There is no rate limiting, no quota and no per-caller accounting, so
the only backstops are the per-request budgets above and the platform's own
function limits, and a busy URL is a bill. Set `CPLUS_API_KEYS` and redeploy to
close it.

Expect 6–9 s for a trivial compile and run and 15–18 s once the managed-string
header is involved: Clang and LLD are instantiated per request, which is the
largest single cost on this surface.

## Run it locally

```sh
node --test website/tests/api-serverless.test.mjs   # the whole surface, real compiles
```

The tests start a plain `node:http` server around the same handler Vercel runs
(`api/_lib/handler.js`), so what they prove is what ships.

## Deploy

```sh
vercel deploy --prod
```

The functions read the WebAssembly bundle from `website/playground/cplus-wasm/`
at runtime, and those assets are not statically imported, so they are listed in
`vercel.json` under `functions.*.includeFiles`. Dropping that entry deploys
functions that fail on their first request with a missing asset.

Node 22 or newer is required: the pipeline uses WebAssembly exception handling
for `setjmp`/`longjmp`.
