# C+ WASM compiler drop-in folder

The playground currently runs in **preview mode** because no C+ WebAssembly compiler build exists yet. The UI, editor, examples, and adapter are ready for it.

See [`FEASIBILITY.md`](FEASIBILITY.md) for the Phase 1 dependency report, actual Emscripten build attempt, and concrete link blocker.

## Files to add

Put the compiler build in this folder. The expected entry file is:

```
website/playground/cplus-wasm/compiler.js
```

You can also add a `.wasm` binary and any helper files in the same folder.

## Required entry API

`compiler.js` must define a global factory:

```js
window.createCPlusCompiler = function () {
  return {
    // Return a Promise or a plain result object.
    run: async function (source) {
      // source: string — full C+ editor content
      return {
        success: true,
        exitCode: 0,
        stdout: "Hello from C+\n",
        stderr: ""
      };
    }
  };
};
```

Allowed result shapes:

- `{ success: boolean, exitCode: number, stdout: string, stderr: string }`
- A plain string, treated as `stdout` with exit code `0`.
- `compileAndRun(source)` can be used instead of `run(source)`.

The adapter `website/playground/compiler-adapter.js` already handles Promises, string output, and `stdout`/`output` and `stderr`/`error` aliases.

## Enable real runs

After adding the files, edit `website/playground/wasm-config.js`:

```js
window.CPLUS_WASM_CONFIG = {
  enabled: true,
  entry: "./cplus-wasm/compiler.js"
};
```

The preview banner hides automatically, and the Run button calls the real compiler.

## Notes

- The site has no backend. The WASM build must compile and run C+ fully in the browser.
- Keep the WASM compiler files out of the repository until a verified build exists, or add them under this folder with their own license notice.
- Test locally with `python3 -m http.server 8000 --directory website` and open `http://localhost:8000/playground/`.
