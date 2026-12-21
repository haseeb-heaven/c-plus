/*
 * Real C+ browser compiler.
 *
 * Pipeline:
 *   1. C+ lowering frontend (WebAssembly, LLVM-free passes from compiler/).
 *   2. Clang wasm (browsercc) compiles the lowered C to a wasm object.
 *   3. wasm-ld links that object with the C+ runtime and wasi-libc.
 *   4. browser_wasi_shim executes the linked .wasm and captures stdout/stderr.
 *
 * No output is predefined; every run compiles and executes the editor source.
 */
import createFrontend from './cplus-frontend.js';
import { Clang, LLD, setUpSysroot } from './vendor/browsercc/index.js';
import { CC1_ARGS, LINK_ARGS } from './compiler-flags.js';
import { formatDiagnostics, lowerSource } from './cplus-lowering.js';
import { runWasm } from './run-wasm.js';

const assetBase = new URL('.', import.meta.url);
async function readAsset(name) {
  const url = new URL(name, assetBase);
  if (url.protocol === 'file:') {
    const { readFile } = await import('node:fs/promises');
    return new Uint8Array(await readFile(url));
  }
  const response = await fetch(url);
  if (!response.ok) {
    throw new Error('Could not load ' + name + ' (' + response.status + ')');
  }
  return new Uint8Array(await response.arrayBuffer());
}

let frontendPromise = null;

function getFrontend() {
  if (!frontendPromise) {
    frontendPromise = createFrontend();
  }
  return frontendPromise;
}

let assetsPromise = null;

function getAssets() {
  if (!assetsPromise) {
    assetsPromise = Promise.all([
      readAsset('sysroot.tar'),
      readAsset('cplus-runtime.wasmobj'),
      readAsset('mman-shim.wasmobj')
    ]).then(function (values) {
      return { sysroot: values[0], runtimeObj: values[1], shimObj: values[2] };
    });
  }
  return assetsPromise;
}

export async function createCPlusCompiler() {
  const frontend = await getFrontend();
  const assets = await getAssets();

  async function run(source) {
    const text = String(source === undefined || source === null ? '' : source);
    const lowered = lowerSource(frontend, text);
    if (!lowered.ok) {
      return {
        success: false,
        exitCode: 1,
        stdout: '',
        stderr: formatDiagnostics(lowered.diagnostics)
      };
    }

    let compileErr = '';
    try {
      const clang = await Clang({
        thisProgram: 'clang',
        printErr: function (data) { compileErr += data + '\n'; }
      });
      setUpSysroot(clang, assets.sysroot, lowered.extraFiles);
      clang.FS.writeFile('main.c', lowered.lowered);
      const compileCode = clang.callMain(CC1_ARGS.slice());
      if (compileCode !== 0) {
        return {
          success: false,
          exitCode: compileCode || 1,
          stdout: '',
          stderr: compileErr || 'C compilation failed.\n'
        };
      }
      const obj = clang.FS.readFile('/tmp/cplus-main.o', { encoding: 'binary' });

      let linkErr = '';
      const lld = await LLD({
        thisProgram: 'wasm-ld',
        printErr: function (data) { linkErr += data + '\n'; }
      });
      setUpSysroot(lld, assets.sysroot, lowered.extraFiles);
      lld.FS.writeFile('/tmp/cplus-main.o', obj);
      lld.FS.writeFile('/tmp/cplus-runtime.wasmobj', assets.runtimeObj);
      lld.FS.writeFile('/tmp/cplus-mman.o', assets.shimObj);
      const linkCode = lld.callMain(LINK_ARGS.slice());
      if (linkCode !== 0) {
        return {
          success: false,
          exitCode: linkCode || 1,
          stdout: '',
          stderr: (compileErr + linkErr) || 'WASM link failed.\n'
        };
      }
      const wasm = lld.FS.readFile('/tmp/cplus-main.wasm', { encoding: 'binary' });
      const executed = await runWasm(wasm);
      return {
        success: executed.exitCode === 0,
        exitCode: executed.exitCode,
        stdout: executed.stdout,
        stderr: compileErr + executed.stderr
      };
    } catch (error) {
      return {
        success: false,
        exitCode: 1,
        stdout: '',
        stderr: (compileErr ? compileErr + '\n' : '') + (error && error.message ? error.message : String(error))
      };
    }
  }

  return { run: run, compileAndRun: run };
}

export default createCPlusCompiler;

if (typeof window !== 'undefined') {
  window.createCPlusCompiler = createCPlusCompiler;
}
