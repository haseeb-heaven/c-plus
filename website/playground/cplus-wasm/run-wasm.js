import { WASI, File, OpenFile, ConsoleStdout } from './vendor/wasi/index.js';
import { GUEST_MEMORY_BYTES } from './compiler-flags.js';

/**
 * Execute one linked program under the WASI shim.
 *
 * `options.maxOutputBytes` caps stdout and stderr together: past the budget the
 * capture stops, so a runaway `printf` cannot grow the caller's memory without
 * bound. The shim runs the program synchronously, so the program is not
 * signalled when it happens; the truncation is reported instead of claimed as a
 * kill. `options.args` become the program's argv.
 *
 * `options.maxMemoryBytes` is the cap the module was linked with. The engine
 * enforces the module's own memory maximum on `memory.grow`, so the guest cannot
 * pass it; this function observes the ceiling being reached and reports it as
 * `memoryExceeded`, since a guest that outgrows its budget exits normally after
 * a failed allocation rather than trapping.
 */
export async function runWasm(bytes, stdinText, options) {
  const opts = options || {};
  const maxOutputBytes = typeof opts.maxOutputBytes === 'number' ? opts.maxOutputBytes : Infinity;
  const maxMemoryBytes =
    typeof opts.maxMemoryBytes === 'number' && opts.maxMemoryBytes > 0 ? opts.maxMemoryBytes : GUEST_MEMORY_BYTES;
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
  let memory = null;
  let memoryExceeded = false;
  try {
    const module = await WebAssembly.compile(bytes);
    const instance = await WebAssembly.instantiate(module, {
      wasi_snapshot_preview1: wasi.wasiImport
    });
    memory = instance.exports.memory || null;
    exitCode = wasi.start(instance);
  } catch (error) {
    const message = error && error.message ? error.message : String(error);
    stderr += (stderr ? '\n' : '') + '[wasm] ' + message;
    if (/memory (?:exhausted|limit)|cannot enlarge memory|maximum memory/i.test(message)) memoryExceeded = true;
    exitCode = 1;
  }
  stdout += outDecoder.decode();
  stderr += errDecoder.decode();
  const guestMemoryBytes = memory ? memory.buffer.byteLength : 0;
  if (memory && guestMemoryBytes >= maxMemoryBytes) memoryExceeded = true;
  if (memoryExceeded) {
    stderr += (stderr && !stderr.endsWith('\n') ? '\n' : '') +
      '[wasm] guest memory limit reached (' + maxMemoryBytes + ' bytes)\n';
  }
  return {
    exitCode: exitCode,
    stdout: stdout,
    stderr: stderr,
    stdoutTruncated: stdoutTruncated,
    stderrTruncated: stderrTruncated,
    outputExceeded: outputExceeded,
    memoryExceeded: memoryExceeded,
    guestMemoryBytes: guestMemoryBytes
  };
}
