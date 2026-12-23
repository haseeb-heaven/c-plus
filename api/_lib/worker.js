import { parentPort } from "node:worker_threads";
import { createCPlusCompiler } from "../../website/playground/cplus-wasm/compiler.js";
import { runWasm } from "../../website/playground/cplus-wasm/run-wasm.js";

/**
 * One compile (and, for `run`, one execution) per message, in a worker thread
 * so the caller can terminate a program that never returns. The compiler is
 * cached per worker, so a warm instance reuses the loaded lowering frontend.
 */
let compilerPromise = null;

function compiler() {
  if (!compilerPromise) {
    compilerPromise = createCPlusCompiler().catch((error) => {
      compilerPromise = null;
      throw error;
    });
  }
  return compilerPromise;
}

async function compile(payload) {
  const result = await (await compiler()).run(payload.source, {
    action: "compile",
    filename: payload.filename,
  });
  const wasm = result.wasm
    ? result.wasm.buffer.slice(result.wasm.byteOffset, result.wasm.byteOffset + result.wasm.byteLength)
    : null;
  return {
    compile: { success: result.success, exitCode: result.exitCode, stdout: result.stdout, stderr: result.stderr },
    wasm,
  };
}

parentPort.on("message", async (payload) => {
  try {
    const { compile: verdict, wasm } = await compile(payload);
    if (payload.action === "run" && verdict.success && wasm) {
      const executed = await runWasm(new Uint8Array(wasm), payload.stdin, {
        args: payload.args,
        maxOutputBytes: payload.maxOutputBytes,
      });
      parentPort.postMessage({ id: payload.id, compile: verdict, execution: executed });
      return;
    }
    parentPort.postMessage({ id: payload.id, compile: verdict, execution: null, wasm }, wasm ? [wasm] : []);
  } catch (error) {
    parentPort.postMessage({ id: payload.id, error: String(error && error.message ? error.message : error) });
  }
});
