import { WASI, File, OpenFile, ConsoleStdout } from './vendor/wasi/index.js';
export async function runWasm(bytes) {
  let stdout = '';
  let stderr = '';
  const outDecoder = new TextDecoder();
  const errDecoder = new TextDecoder();
  const stdoutFd = new ConsoleStdout(function (data) {
    stdout += outDecoder.decode(data, { stream: true });
  });
  const stderrFd = new ConsoleStdout(function (data) {
    stderr += errDecoder.decode(data, { stream: true });
  });
  const wasi = new WASI(
    [],
    ['CPLUS_FORCE_NO_THREAD_BACKEND=1'],
    [new OpenFile(new File(new Uint8Array())), stdoutFd, stderrFd]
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
  return { exitCode: exitCode, stdout: stdout, stderr: stderr };
}
