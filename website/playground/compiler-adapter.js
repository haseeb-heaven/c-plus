/*
 * C+ playground compiler adapter.
 *
 * Preview mode (default): no WASM compiler is bundled, so run() returns a
 * clear placeholder result. The editor content is not compiled or executed.
 *
 * Real mode: set CPLUS_WASM_CONFIG.enabled = true in wasm-config.js and place
 * the WASM build at CPLUS_WASM_CONFIG.entry. That script must define:
 *
 *   window.createCPlusCompiler = function () {
 *     return {
 *       run(source) { ... }            // or compileAndRun(source)
 *     };
 *   };
 *
 * run()/compileAndRun() may return a Promise or a plain value:
 *   { success: true, exitCode: 0, stdout: "...", stderr: "" }
 * or a plain string (treated as stdout with exit code 0).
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
      compilerPromise = loadScript(config.entry || './cplus-wasm/compiler.js').then(function () {
        if (typeof global.createCPlusCompiler !== 'function') {
          throw new Error('cplus-wasm compiler script must define createCPlusCompiler()');
        }

        return Promise.resolve(global.createCPlusCompiler()).then(function (compiler) {
          if (!compiler || (typeof compiler.run !== 'function' && typeof compiler.compileAndRun !== 'function')) {
            throw new Error('createCPlusCompiler() must return an object with run() or compileAndRun()');
          }
          return { mode: 'wasm', compiler: compiler };
        });
      }).catch(function (error) {
        return { mode: 'preview', reason: error.message };
      });
    }

    return compilerPromise;
  }

  function run(source) {
    return getCompiler().then(function (loaded) {
      if (loaded.mode === 'preview') {
        return previewResult(source);
      }

      var compiler = loaded.compiler;
      var pending = typeof compiler.run === 'function'
        ? compiler.run(source)
        : compiler.compileAndRun(source);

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
