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
import createFrontend from './cplus-frontend.js?v=20261223d';
import { Clang, LLD, setUpSysroot } from './vendor/browsercc/index.js';
import { CC1_ARGS, LINK_ARGS } from './compiler-flags.js';
import { formatDiagnostics, lowerSource } from './cplus-lowering.js';
import { runWasm } from './run-wasm.js';
import { SAFELIB_HEADERS } from './safelibs-headers.js';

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
      readAsset('mman-shim.wasmobj'),
      readAsset('safelibs-shim.wasmobj')
    ]).then(function (values) {
      return { sysroot: values[0], runtimeObj: values[1], shimObj: values[2], safelibsObj: values[3] };
    });
  }
  return assetsPromise;
}

export async function createCPlusCompiler() {
  const frontend = await getFrontend();
  const assets = await getAssets();

  function splitArgs(text) {
    const out = [];
    const re = /"([^"]*)"|'([^']*)'|[^\s]+/g;
    let m;
    while ((m = re.exec(String(text || ''))) !== null) {
      out.push(m[1] !== undefined ? m[1] : (m[2] !== undefined ? m[2] : m[0]));
    }
    return out;
  }

  function parseCompilerArgs(text) {
    const args = splitArgs(text);
    const extraCC1 = [];
    const extraDefines = [];
    const ignored = [];
    for (let i = 0; i < args.length; i++) {
      const arg = args[i];
      if (arg === '-O0' || arg === '-O1' || arg === '-O2' || arg === '-O3' || arg === '-Os' || arg === '-Oz') {
        extraCC1.push(arg);
      } else if (arg === '-g') {
        extraCC1.push('-g');
      } else if (arg.startsWith('-D')) {
        const def = arg.length > 2 ? arg : args[++i];
        if (def) {
          extraCC1.push('-D', def);
          extraDefines.push(def);
        }
      } else if (arg.startsWith('-I')) {
        const inc = arg.length > 2 ? arg.slice(2) : args[++i];
        if (inc) {
          extraCC1.push('-I', inc);
        }
      } else if (arg === '-Werror' || arg === '-Wall' || arg === '-Wextra' || arg.startsWith('-Wno-') || arg.startsWith('-f') || arg.startsWith('-std=')) {
        extraCC1.push(arg);
      } else if (arg === '-o' || arg === 'main.cp' || arg === './main.cp') {
        if (arg === '-o') i++;
      } else if (arg.length > 0) {
        ignored.push(arg);
      }
    }
    return { extraCC1: extraCC1, extraDefines: extraDefines, ignored: ignored };
  }

  function makeCC1Args(extraCC1) {
    const base = CC1_ARGS.slice();
    const out = [];
    let replacedO = false;
    for (let i = 0; i < base.length; i++) {
      const arg = base[i];
      if (/^-O/.test(arg) && extraCC1.some(function (x) { return /^-O/.test(x); })) {
        if (!replacedO) {
          extraCC1.forEach(function (x) { if (/^-O/.test(x)) out.push(x); });
          replacedO = true;
        }
        continue;
      }
      out.push(arg);
      if (arg === '-D' && i + 1 < base.length) {
        out.push(base[++i]);
      }
    }
    extraCC1.forEach(function (x) {
      if (/^-O/.test(x)) return;
      out.push(x);
    });
    return out;
  }

  async function run(source, options) {
    const text = String(source === undefined || source === null ? '' : source);
    const opts = options || {};
    const action = opts.action === 'compile' ? 'compile' : 'run';
    const parsedArgs = parseCompilerArgs(opts.args || '');
    const filename = typeof opts.filename === 'string' && opts.filename ? opts.filename : 'main.cp';

    const lowered = lowerSource(frontend, text, filename);
    if (!lowered.ok) {
      return {
        success: false,
        exitCode: 1,
        stdout: '',
        stderr: formatDiagnostics(lowered.diagnostics)
      };
    }

    let compileErr = '';
    if (parsedArgs.ignored.length) {
      compileErr += '[playground] Ignored unsupported compiler args: ' + parsedArgs.ignored.join(' ') + '\n';
    }
    if (parsedArgs.extraDefines.length) {
      compileErr += '[playground] Note: -D macros affect the C compile stage; they are not applied to the C+ lowering stage.\n';
    }
    try {
      const clang = await Clang({
        thisProgram: 'clang',
        printErr: function (data) { compileErr += data + '\n'; }
      });
      const extra = Object.assign({}, SAFELIB_HEADERS, lowered.extraFiles);
      setUpSysroot(clang, assets.sysroot, extra);
      const loweredC = lowered.lowered.includes('<stdbool.h>') ? lowered.lowered
        : '#include <stdbool.h>\n' + lowered.lowered;
      clang.FS.writeFile('main.c', loweredC);
      const compileCode = clang.callMain(makeCC1Args(parsedArgs.extraCC1));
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
      setUpSysroot(lld, assets.sysroot, extra);
      lld.FS.writeFile('/tmp/cplus-main.o', obj);
      lld.FS.writeFile('/tmp/cplus-runtime.wasmobj', assets.runtimeObj);
      lld.FS.writeFile('/tmp/cplus-mman.o', assets.shimObj);
      lld.FS.writeFile('/tmp/cplus-safelibs.o', assets.safelibsObj);
      const linkArgs = LINK_ARGS.slice();
      const outIdx = linkArgs.indexOf('-o');
      if (outIdx > 0) linkArgs.splice(outIdx, 0, '/tmp/cplus-safelibs.o');
      else linkArgs.push('/tmp/cplus-safelibs.o');
      const linkCode = lld.callMain(linkArgs);
      if (linkCode !== 0) {
        return {
          success: false,
          exitCode: linkCode || 1,
          stdout: '',
          stderr: (compileErr + linkErr) || 'WASM link failed.\n'
        };
      }
      const wasm = lld.FS.readFile('/tmp/cplus-main.wasm', { encoding: 'binary' });

      if (action === 'compile') {
        return {
          success: true,
          exitCode: 0,
          stdout: '[playground] Compilation succeeded. Generated WebAssembly module (' + wasm.length + ' bytes).\n',
          stderr: compileErr,
          wasm: wasm
        };
      }

      const executed = await runWasm(wasm, opts.stdin || '', {
        args: opts.programArgs || [],
        maxOutputBytes: opts.maxOutputBytes
      });
      return {
        success: executed.exitCode === 0,
        exitCode: executed.exitCode,
        stdout: executed.stdout,
        stderr: compileErr + executed.stderr,
        stdoutTruncated: executed.stdoutTruncated,
        stderrTruncated: executed.stderrTruncated,
        outputExceeded: executed.outputExceeded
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
