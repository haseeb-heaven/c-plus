import { WASI, File, OpenFile, ConsoleStdout } from './vendor/wasi/index.js';

/**
 * Execute one linked program under the WASI shim.
 *
 * `options.maxOutputBytes` caps stdout and stderr together: past the budget the
 * capture stops, so a runaway `printf` cannot grow the caller's memory without
 * bound. The shim runs the program synchronously, so the program is not
 * signalled when it happens; the truncation is reported instead of claimed as a
 * kill. `options.args` become the program's argv.
 */
export async function runWasm(bytes, stdinText, options) {
  const opts = options || {};
  const maxOutputBytes = typeof opts.maxOutputBytes === 'number' ? opts.maxOutputBytes : Infinity;
  const stdinBytes = new TextEncoder().encode(String(stdinText || ''));
  const outDecoder = new TextDecoder();
  const errDecoder = new TextDecoder();
  let stdout = '';
  let stderr = '';
  let capturedBytes = 0;
  let stdoutTruncated = false;
  let stderrTruncated = false;
  let outputExceeded = false;

  function sink(decoder, append, markTruncated) {
    return new ConsoleStdout(function (data) {
      const room = maxOutputBytes - capturedBytes;
      if (room <= 0) {
        markTruncated();
        outputExceeded = true;
        return;
      }
      const take = Math.min(data.length, room);
      append(decoder.decode(data.subarray(0, take), { stream: true }));
      capturedBytes += take;
      if (take < data.length) {
        markTruncated();
        outputExceeded = true;
      }
    });
  }

  const stdoutFd = sink(outDecoder, function (text) { stdout += text; }, function () { stdoutTruncated = true; });
  const stderrFd = sink(errDecoder, function (text) { stderr += text; }, function () { stderrTruncated = true; });
  const wasi = new WASI(
    (opts.args || []).map(String),
    ['CPLUS_FORCE_NO_THREAD_BACKEND=1'],
    [new OpenFile(new File(stdinBytes)), stdoutFd, stderrFd],
    { debug: false }
  );
  let exitCode = 0;
  try {
    const module = await WebAssembly.compile(bytes);
    const instance = await WebAssembly.instantiate(module, {
      wasi_snapshot_preview1: wasi.wasiImport
    });
    exitCode = wasi.start(instance);
  } catch (error) {
    stderr += (stderr ? '\n' : '') + '[wasm] ' + (error && error.message ? error.message : String(error));
    exitCode = 1;
  }
  stdout += outDecoder.decode();
  stderr += errDecoder.decode();
  return {
    exitCode: exitCode,
    stdout: stdout,
    stderr: stderr,
    stdoutTruncated: stdoutTruncated,
    stderrTruncated: stderrTruncated,
    outputExceeded: outputExceeded
  };
}
