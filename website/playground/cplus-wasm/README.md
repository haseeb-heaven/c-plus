# C+ WASM compiler bundle

The playground uses a real C+ pipeline in the browser. There is no backend and no placeholder output.

Pipeline:

1. The C+ lowering frontend (`cplus-frontend.js`, `cplus-frontend.wasm`) lowers C+ source to lowered C, following C+ syntax, stdlib `.hp` includes, non-null checks, static bounds checks, RAII drops, and exception frames.
2. Clang wasm (`vendor/browsercc/clang.js`, `clang.wasm`) compiles the lowered C to a WebAssembly object.
3. wasm-ld (`vendor/browsercc/lld.js`, `lld.wasm`) links that object with `cplus-runtime.wasmobj`, `mman-shim.wasmobj`, `libsetjmp`, libc, and math.
4. `@bjorn3/browser_wasi_shim` runs the linked `.wasm`, captures stdout/stderr, and returns the program exit code.

The browser runtime is single-threaded (`CPLUS_FORCE_NO_THREAD_BACKEND=1`) and uses a small mmap shim because the WASI sysroot does not provide usable mmap. setjmp/longjmp needs `-mllvm -wasm-enable-sjlj` and `libsetjmp`; those are linked for exception frames.

The entry API is an ES module:

```js
import createCPlusCompiler from "./compiler.js";
const compiler = await createCPlusCompiler();
const result = await compiler.run(source);
```

`compiler.run(source)` returns `{ success, exitCode, stdout, stderr }`. Diagnostics, program stdout, program stderr, and the program exit code are all real.

## Files

- `compiler.js` — adapter for the browser pipeline.
- `compiler-flags.js` — fixed Clang `cc1` and wasm-ld link arguments.
- `cplus-lowering.js` — C+ lowering and diagnostic formatting.
- `run-wasm.js` — WASI execution and stdout/stderr capture.
- `cplus-frontend.js`, `cplus-frontend.wasm` — C+ lowering frontend.
- `cplus-sdk.js` — embedded SDK/runtime/ctl/std headers.
- `sysroot.tar` — trimmed wasm32-wasi sysroot used by Clang/LLD.
- `cplus-runtime.wasmobj`, `mman-shim.wasmobj` — runtime and mmap shim objects.
- `vendor/browsercc/` — Clang/LLD JavaScript and wasm.
- `vendor/wasi/` — browser WASI shim.
- `src/` — sources for the frontend wrapper and mmap shim.

Third-party licenses are kept in `vendor/browsercc/LICENSE*` and `vendor/wasi/LICENSE*`.

## Tests

Run the browser pipeline tests from the repository root:

```sh
node website/tests/compiler-wasm.test.mjs
```

They cover all playground examples, lowering diagnostics, Clang syntax diagnostics, program exit codes, and repeated runs on the same compiler instance.

Use a modern browser for the playground. Node.js 22 or newer is required for the WebAssembly exception handling used by `setjmp`/`longjmp`.
