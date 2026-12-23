# C+ compiler API in the browser (`window.CPlusCompiler`)

The published [playground](https://haseeb-heaven.github.io/c-plus/playground/)
compiles and runs C+ **inside the page**: the C+ lowering frontend, Clang,
`wasm-ld` and a WASI shim all ship as WebAssembly, so diagnostics, program
stdout, program stderr and the exit code come from a real compile with no server
round trip.

This is the compiler API that runs on the website. The object the page's own
**Run** button calls is exposed to any script on the same origin as
`window.CPlusCompiler`, so "compile and run C+ from the web" is a function call
here, not a `curl` against a host you have to run yourself.

- **What it is:**
  [`website/playground/compiler-adapter.js`](../website/playground/compiler-adapter.js)
  defines `window.CPlusCompiler` and dynamically imports the WebAssembly
  toolchain at
  [`website/playground/cplus-wasm/compiler.js`](../website/playground/cplus-wasm/compiler.js),
  calling its `createCPlusCompiler()` factory.
- **Contract of record:** the adapter source plus the suites that pin it
  ([`website/tests/playground.test.mjs`](../website/tests/playground.test.mjs),
  [`website/tests/compiler-wasm.test.mjs`](../website/tests/compiler-wasm.test.mjs)).
  There is no OpenAPI document for this surface — the JavaScript is the
  contract.
- **Not this:** the `/v1` HTTP service in [`API.md`](API.md) is a **self-hosted**
  server you start yourself from [`services/api/`](../services/api/README.md).
  There is no public `/v1` endpoint, hosted or otherwise.
- **Related:** [`WEBASSEMBLY.md`](WEBASSEMBLY.md) for the pipeline, which
  artefacts are rebuilt versus pinned, and the deployment; the pipeline decision
  is in
  [`FEASIBILITY.md`](../website/playground/cplus-wasm/FEASIBILITY.md).
- **Issues:** [#291](https://github.com/haseeb-heaven/c-plus/issues/291) (the
  online compiler API), [#290](https://github.com/haseeb-heaven/c-plus/issues/290)
  (a stale bundle silently lagging the compiler).

## 1. The surface

Two methods, both returning Promises. Nothing else is public.

| Method | Returns | What it does |
| --- | --- | --- |
| `CPlusCompiler.run(source, options)` | `Promise<Result>` | Compiles `source`; executes it unless `options.action` is `"compile"` |
| `CPlusCompiler.getMode()` | `Promise<"wasm" \| "preview">` | Resolves the toolchain state **once** and caches it |

`source` is a string of C+ source. `options` is optional and open — an
unrecognised field is ignored, unlike the closed request objects of the `/v1`
contract.

## 2. `run` options

| Option | Type | Default | What it does |
| --- | --- | --- | --- |
| `action` | `"run"`, `"compile"` | `"run"` | `"run"` links the module and executes it. `"compile"` stops after the link step and reports the size of the generated module instead of running it. Any other value is treated as `"run"` |
| `args` | string | `""` | Compiler arguments, as one whitespace-separated string (double or single quotes group an argument that contains spaces). Not program arguments — see §6 |
| `stdin` | string | `""` | Text piped to the program's standard input. Only read on a `"run"`; encoded as UTF-8 |

`args` is filtered against a small allowlist rather than passed through: `-O0`
`-O1` `-O2` `-O3` `-Os` `-Oz`, `-g`, `-D…`, `-I…`, `-Werror`, `-Wall`,
`-Wextra`, `-Wno-…`, `-f…` and `-std=…`. `-o` and a trailing `main.cp` are
swallowed because the pipeline names its own files. **Everything else is
ignored**, and the ignored tokens are listed back to you in `stderr` as
`[playground] Ignored unsupported compiler args: …` — so a flag that silently
did nothing is visible rather than assumed. `-D` reaches the C stage only and
never the C+ lowering stage; when you pass one, `stderr` says so.

```js
await CPlusCompiler.run(src, { args: '-O2 -Wall -DNDEBUG' });
```

## 3. The result object

Every call resolves to the same five fields. A failure is a result, not a
rejection.

| Field | Type | Meaning |
| --- | --- | --- |
| `preview` | boolean | `true` means **nothing was compiled or executed** and the other fields are a placeholder (§5). `false` means the values below came from a real compile |
| `success` | boolean | `true` when the requested action did what it was asked: `exitCode === 0` for a run, "the module linked" for a compile |
| `exitCode` | number \| `null` | The program's exit status on a run (`null` in preview mode); `0` for a successful compile. A crashing program still exits with a number — read `success` together with `stderr` |
| `stdout` | string | Captured standard output, byte for byte. On `action: "compile"` this holds the pipeline's own success line, including the module size |
| `stderr` | string | Diagnostics, compiler notes, ignored-argument warnings, and the program's own standard error, in that order |

Three small normalisations are worth knowing, because they make the object
uniform rather than because they change the semantics: a compiler entry that
returns a bare string is read as `stdout` with exit code `0`, the alternatives
`output`/`error` are accepted in place of `stdout`/`stderr`, and a missing
`success` is derived from the exit code.

## 4. Calling it

### 4.1 From the page console

Open the
[playground](https://haseeb-heaven.github.io/c-plus/playground/), open the
browser's developer tools, and use the console — the page has already loaded
both scripts, so `CPlusCompiler` is on the global:

```js
await CPlusCompiler.getMode();   // "wasm" on the published site

const result = await CPlusCompiler.run(String.raw`
#include <stdio.h>

int main(void) {
    int total = 0;
    for (int i = 1; i <= 10; i++) {
        total += i;
    }
    printf("sum=%d\n", total);
    return 0;
}
`, { action: 'run' });

result.preview;    // false — a real compile, not a placeholder
result.success;    // true
result.exitCode;   // 0
result.stdout;     // "sum=55\n"
result.stderr;     // ""
```

### 4.2 From a script on the same origin

Load the config first, then the adapter — the adapter reads
`window.CPLUS_WASM_CONFIG` when it is evaluated, so the order matters. The page
must sit under the playground directory (or you point `entry` at the bundle
explicitly), because the adapter resolves the bundle URL against
`document.baseURI`:

```html
<script src="/c-plus/playground/wasm-config.js"></script>
<script src="/c-plus/playground/compiler-adapter.js"></script>
<script>
  (async function () {
    const mode = await CPlusCompiler.getMode();
    if (mode === 'preview') {
      console.warn('The browser compiler is not bundled in this build.');
      return;
    }

    const result = await CPlusCompiler.run(
      '#include <stdio.h>\nint main(void) { printf("ok\\n"); return 0; }\n',
      { action: 'run', stdin: '' }
    );

    console.log('exit ' + result.exitCode);
    console.log(result.stdout);
    if (result.stderr) {
      console.error(result.stderr);
    }
  })();
</script>
```

Because the bundle is fetched as static files from the same origin, a script
cross-origin to the deployed site cannot drive it: there is no CORS-enabled
endpoint here, only the page's own globals.

### 4.3 Compile without running

`action: 'compile'` stops after Clang and `wasm-ld`, which is what the
playground's **Compile** menu item does. It is the cheapest way to answer "does
this build?" — nothing user-authored executes.

```js
const built = await CPlusCompiler.run(
  '#include <stdio.h>\nint main(void) { return 0; }\n',
  { action: 'compile', args: '-O2 -Wall' }
);

built.success;    // true
built.exitCode;   // 0
built.stdout;     // "[playground] Compilation succeeded. Generated WebAssembly module (NNN bytes).\n"
built.stderr;     // "" — or the compile stage's diagnostics
```

The module itself is not handed back: it lives in the compiler's in-page
filesystem, and the API reports its size rather than its bytes (§6).

A program that does not compile resolves the same way, with the verdict in the
fields rather than thrown:

```js
const bad = await CPlusCompiler.run('int main(void) { int x = ; return 0; }', { action: 'compile' });
bad.success;    // false
bad.exitCode;   // non-zero
bad.stderr;     // the located C+/Clang diagnostic
```

## 5. Telling a real compile from `preview`

`preview` mode exists so that a page whose WebAssembly bundle failed to load can
say so instead of pretending. It triggers when `CPLUS_WASM_CONFIG.enabled` is
not `true`, or when the bundle throws while loading. In that state nothing in
the editor is compiled or executed.

Two checks, and a caller should use both:

| Check | Values | Use it when |
| --- | --- | --- |
| `await CPlusCompiler.getMode()` | `"wasm"` — the bundle loaded and factory created; `"preview"` — it did not | You want to fail fast, once, before running anything |
| `result.preview` | `false` — real; `true` — placeholder | You are about to trust a specific result |

The preview result is deliberately not a pass: `success: false`,
`exitCode: null`, `stdout: ""`, and `stderr` carries four `[preview] …` lines
saying the source was **not** compiled or executed, how many lines it had, and
how to enable real runs.

```js
const mode = await CPlusCompiler.getMode();
const result = await CPlusCompiler.run(src);
if (mode === 'preview' || result.preview) {
  // Nothing was compiled. Do not report the program's behaviour.
}
```

The mode is resolved once and cached for the page's lifetime, so a failed load
stays `preview` until reload — retrying `getMode()` will not re-attempt the
import.

## 6. Limits, stated plainly

These are properties of running a compiler in a web page, not defects to work
around. [`WEBASSEMBLY.md` §5](WEBASSEMBLY.md#5-known-limits-of-the-browser-target)
carries the pipeline-level detail.

- **Main thread, so a runaway program blocks the tab.** There is no `Worker`,
  no `postMessage` and no background thread anywhere in `website/playground/`.
  Compilation and execution both occupy the page's main thread: there is no
  wall-clock timeout, no CPU cap, no memory cap and no fuel metering, and no way
  to cancel a run that has started. An infinite loop hangs the tab until it is
  closed. Treat this API as interactive, never as a job queue.
- **The compiler is a snapshot.** The browser frontend is built from
  `compiler/` at bundle time and runs the lowering passes only; the native AST
  safety checks and ownership analysis are not part of this path, so a browser
  `success` is not a native `c+` verdict. Warnings are errors here, matching Safe
  mode's default, and there is no switch for `--strict`, `--legacy-c`,
  sanitizers or a C+ optimisation level.
- **No filesystem and no network beyond what WASI provides.** The WASI shim is
  configured with three descriptors — buffered stdin, stdout, stderr — and no
  preopened directory and no sockets, so file and network calls fail inside the
  module rather than reaching the real disk or network. That holds because of how
  `run-wasm.js` sets up the shim, **not** because of an audited sandbox.
- **The code runs with the page's privileges.** What is contained is the
  submitted *program*, and only through the WASI imports it is given. The
  compiler itself parses untrusted source inside the page; a bug in the lowering
  frontend, in Clang, or in the shim is a bug in the tab's own context. Do not
  read this API as an isolation boundary, and do not load it into a page that
  holds credentials you would not hand to arbitrary C.
- **No threads, and the address space is wasm32's.** The runtime is forced
  single-threaded and the module fails when memory growth runs out; there is no
  4 GiB widening here.
- **The artefact is a WebAssembly module, not a native binary.** The link step
  produces `/tmp/cplus-main.wasm` in the in-page filesystem and the API reports
  its size. The bytes are not returned, so this surface cannot substitute for
  `/v1/compile` or `c+` when you actually want a file to keep.
- **`args` are compiler flags, not program arguments.** The program's argv is
  empty: the module is instantiated with no arguments. Only `stdin` reaches the
  program.
- **The first run downloads the toolchain.** Clang, `wasm-ld`, the sysroot and
  the frontend are static files fetched on demand — about 71 MB on a cold cache
  (see [`WEBASSEMBLY.md`](WEBASSEMBLY.md)) — so the first `run()` is slow in a
  way later ones are not.

## 7. Where these claims come from

Checked in the code for this page:

- The two-method surface, the `preview`/`wasm` mode values, the option names and
  the default action — `website/playground/compiler-adapter.js`,
  `website/playground/playground.js` (`runCode`, `init`).
- `args` being one string filtered against an allowlist, `stdin` being a string,
  and the `action: 'compile'` success text — `website/playground/cplus-wasm/compiler.js`.
- Three WASI descriptors and no preopens, hence no filesystem or network —
  `website/playground/cplus-wasm/run-wasm.js`.
- No `Worker`/`postMessage` anywhere in `website/playground/`, so main-thread
  execution — a repository-wide search over that directory.

Taken from the existing documentation rather than re-measured here: the ~71 MB
first load, the reduced analysis of the browser frontend, and the bundle's
snapshot relationship to `compiler/` — all from
[`WEBASSEMBLY.md`](WEBASSEMBLY.md), which records how each was established.
