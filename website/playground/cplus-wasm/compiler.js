/*
 * Real C+ browser compiler.
 *
 * Pipeline (see pipeline.js, which runs inside the sandbox worker):
 *   1. C+ lowering frontend (WebAssembly, LLVM-free passes from compiler/).
 *   2. Clang wasm (browsercc) compiles the lowered C to a wasm object.
 *   3. wasm-ld links that object with the C+ runtime and wasi-libc.
 *   4. browser_wasi_shim executes the linked .wasm and captures stdout/stderr.
 *
 * No output is predefined; every run compiles and executes the editor source.
 *
 * Compilation and execution happen in a worker (sandbox.js), so the page stays
 * responsive and a program that never yields can be stopped: the compile and
 * execution watchdogs terminate the worker at their limit, and cancel() stops a
 * run on demand. Results carry `stage`, `error`, `cancelled` and `timedOut` next
 * to `stdout`/`stderr`/`exitCode`; `success` is only true for a clean exit.
 */
import { Sandbox, DEFAULT_LIMITS } from './sandbox.js';

export async function createCPlusCompiler(options) {
  const opts = options || {};
  const sandbox = new Sandbox({ limits: opts.limits });

  function run(source, runOptions) {
    const settings = runOptions || {};
    return sandbox.run({
      source: source,
      args: settings.args,
      action: settings.action,
      stdin: settings.stdin,
      filename: settings.filename,
      programArgs: settings.programArgs,
      maxOutputBytes: settings.maxOutputBytes,
      strict: settings.strict
    });
  }

  return {
    run: run,
    compileAndRun: run,
    cancel: function () { return sandbox.cancel(); },
    isolation: function () { return sandbox.mode; },
    dispose: function () { sandbox.dispose(); },
    limits: Object.assign({}, DEFAULT_LIMITS, opts.limits || {})
  };
}

export default createCPlusCompiler;

if (typeof window !== 'undefined') {
  window.createCPlusCompiler = createCPlusCompiler;
}
