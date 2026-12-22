/*
 * C+ playground compiler adapter.
 *
 * Real mode: set CPLUS_WASM_CONFIG.enabled = true in wasm-config.js. The
 * adapter loads the ES module at CPLUS_WASM_CONFIG.entry and calls its
 * exported createCPlusCompiler() factory. That module must return:
 *
 *   {
 *     run(source) { ... }            // or compileAndRun(source)
 *   }
 *
 * run()/compileAndRun() may return a Promise or a plain value:
 *   { success: true, exitCode: 0, stdout: "...", stderr: "" }
 * or a plain string (treated as stdout with exit code 0).
 *
 * Preview mode (enabled = false, or the compiler fails to load) returns a
 * clear placeholder result. The editor content is not compiled or executed.
 */
(function (global) {
  'use strict';

  var config = global.CPLUS_WASM_CONFIG || {};
  var compilerPromise = null;

  function loadScript(src) {
    return new Promise(function (resolve, reject) {
      var script = document.createElement('script');
      script.src = src;
      script.async = true;
      script.onload = resolve;
      script.onerror = function () {
        reject(new Error('Could not load ' + src));
      };
      document.head.appendChild(script);
    });
  }

  function resolveEntry(src) {
    if (typeof document !== 'undefined' && document.baseURI && typeof URL === 'function') {
      try {
        return new URL(src, document.baseURI).href;
      } catch (error) {
        return src;
      }
    }
    return src;
  }

  function loadCompilerFactory(src) {
    var entry = resolveEntry(src);
    var importPromise;
    try {
      importPromise = import(entry);
    } catch (error) {
      importPromise = Promise.reject(error);
    }

    return importPromise.then(function (module) {
      var factory = module && typeof module.createCPlusCompiler === 'function'
        ? module.createCPlusCompiler
        : global.createCPlusCompiler;
      if (typeof factory !== 'function') {
        throw new Error('cplus-wasm compiler module must export createCPlusCompiler()');
      }
      return factory;
    }).catch(function (importError) {
      // Test shells without dynamic import and older environments: try a classic script.
      return loadScript(src).then(function () {
        if (typeof global.createCPlusCompiler !== 'function') {
          throw new Error('cplus-wasm compiler script must define createCPlusCompiler()');
        }
        return global.createCPlusCompiler;
      }).catch(function () {
        throw importError;
      });
    });
  }

  function normalizeResult(result) {
    if (typeof result === 'string') {
      return { preview: false, success: true, exitCode: 0, stdout: result, stderr: '' };
    }

    result = result || {};
    var stdout = result.stdout !== undefined ? result.stdout : (result.output !== undefined ? result.output : '');
    var stderr = result.stderr !== undefined ? result.stderr : (result.error !== undefined ? result.error : '');
    var exitCode = typeof result.exitCode === 'number'
      ? result.exitCode
      : (result.success === false ? 1 : 0);
    var success = result.success !== undefined ? Boolean(result.success) : exitCode === 0;

    return {
      preview: false,
      success: success,
      exitCode: exitCode,
      stdout: String(stdout),
      stderr: String(stderr)
    };
  }

  function previewResult(source) {
    var lineCount = String(source).split(/\r?\n/).length;
    return {
      preview: true,
      success: false,
      exitCode: null,
      stdout: '',
      stderr: [
        '[preview] The C+ WebAssembly compiler is not bundled in this build.',
        '[preview] Your source was NOT compiled or executed (' + lineCount + ' lines in the editor).',
        '[preview] To enable real runs, add the WASM build under /playground/cplus-wasm/',
        '[preview] and set CPLUS_WASM_CONFIG.enabled = true. See website/README.md.'
      ].join('\n')
    };
  }

  function getCompiler() {
    if (!config.enabled) {
      return Promise.resolve({ mode: 'preview' });
    }

    if (!compilerPromise) {
      compilerPromise = loadCompilerFactory(config.entry || './cplus-wasm/compiler.js').then(function (factory) {
        return Promise.resolve(factory()).then(function (compiler) {
          if (!compiler || (typeof compiler.run !== 'function' && typeof compiler.compileAndRun !== 'function')) {
            throw new Error('createCPlusCompiler() must return an object with run() or compileAndRun()');
          }
          return { mode: 'wasm', compiler: compiler };
        });
      }).catch(function (error) {
        return { mode: 'preview', reason: error && error.message ? error.message : String(error) };
      });
    }

    return compilerPromise;
  }

  function run(source, options) {
    return getCompiler().then(function (loaded) {
      if (loaded.mode === 'preview') {
        return previewResult(source);
      }

      var compiler = loaded.compiler;
      var opts = options || {};
      var pending = typeof compiler.run === 'function'
        ? compiler.run(source, opts)
        : compiler.compileAndRun(source, opts);

      return Promise.resolve(pending).then(normalizeResult);
    });
  }

  function getMode() {
    return getCompiler().then(function (loaded) {
      return loaded.mode;
    });
  }

  global.CPlusCompiler = {
    run: run,
    getMode: getMode
  };
})(window);
