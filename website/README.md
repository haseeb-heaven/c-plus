# C+ website and playground

Static website and browser playground for the C+ (C Plus) language.

- Live site: <https://haseeb-heaven.github.io/c-plus/>
- GitHub repo: <https://github.com/haseeb-heaven/c-plus>
- License: MIT
- Site stack: plain HTML, CSS, and JavaScript. No build step.
- Playground editor: CodeMirror 5.65.16, vendored locally under `playground/vendor/codemirror/` (MIT).
- Theme: dark by default with a light/dark toggle, saved preference, scroll progress bar, and reveal animations.
- Compiler status: preview mode. The UI shell is ready; the C+ WebAssembly compiler is not bundled yet.

## File tree

```
website/
├── .nojekyll
├── README.md
├── index.html                      # Landing page
├── assets/
│   ├── favicon.svg
│   ├── logo.svg
│   ├── main.js                     # Mobile nav, reveal animation, copy buttons
│   └── styles.css                  # Shared dark theme
├── docs/
│   └── index.html                  # /docs page
└── playground/
    ├── index.html                  # /playground page
    ├── playground.css
    ├── playground.js               # Editor, examples, Run, terminal
    ├── examples.js                 # Preloaded C+ snippets
    ├── wasm-config.js              # Set enabled: true when WASM is added
    ├── compiler-adapter.js         # Preview stub + real WASM bridge
    ├── cplus-wasm/
    │   └── README.md               # Drop-in contract for the WASM compiler
    └── vendor/codemirror/          # CodeMirror 5.65.16 (MIT)
├── tests/
│   ├── playground.test.mjs         # Website, examples, adapter tests
│   └── compiler-examples.test.mjs  # Native compiler tests for playground examples
```

CI test: `.github/workflows/website-tests.yml`

## Run locally

From the repository root:

```sh
python3 -m http.server 8000 --directory website
```

Open:

- <http://localhost:8000/> — landing page
- <http://localhost:8000/docs/> — docs
- <http://localhost:8000/playground/> — playground

All links are relative, so the site works at a domain root and under the GitHub Pages project subpath `https://haseeb-heaven.github.io/c-plus/`.

## Playground behavior

- Preloaded examples: Hello World (C+ stdlib), Checked access contract, RAII `drop()`, Zero-heap containers.
- Shortcuts: `Ctrl+Enter`, `Cmd+Enter`, or `F9` runs the code.
- Preview mode: Run shows a clear placeholder message. The source is **not** compiled or executed.
- When a WASM compiler is added and enabled, the preview banner hides and Run calls the real compiler.

## Run website tests

From the repository root:

```sh
node website/tests/playground.test.mjs
node website/tests/compiler-examples.test.mjs
```

The playground tests check the static pages, preloaded examples, preview-mode placeholder, and the WASM adapter contract (`run`, `compileAndRun`, Promise and string results, and error results). The real C+ WASM compiler runtime test is skipped until `playground/cplus-wasm/compiler.js` exists.

The compiler example tests use the native compiler (`./build/c+` or `CPLUS_BIN`) to compile and run every preloaded playground example, check a standard C-compatible program, check RAII cleanup, compile-time bounds rejection, syntax/type errors, repeated runs, and exit codes. They skip cleanly when the native compiler is not built.

## Integrate the real C+ WASM compiler

WASM compiler status and build-blocker report: [`playground/cplus-wasm/FEASIBILITY.md`](playground/cplus-wasm/FEASIBILITY.md).

1. Build the C+ compiler to WebAssembly (for example with Emscripten).
2. Put the built files in `website/playground/cplus-wasm/`. The entry script must be:
   `website/playground/cplus-wasm/compiler.js`
3. `compiler.js` must define:

```js
window.createCPlusCompiler = function () {
  return {
    // async or sync; receives the full editor source as a string
    run: function (source) {
      return {
        success: true,
        exitCode: 0,
        stdout: "program stdout\n",
        stderr: ""
      };
    }
  };
};
```

`compileAndRun(source)` is also accepted. A plain string result is treated as `stdout` with exit code `0`.

4. Edit `website/playground/wasm-config.js`:

```js
window.CPLUS_WASM_CONFIG = {
  enabled: true,
  entry: "./cplus-wasm/compiler.js"
};
```

No other UI changes are needed. The adapter in `compiler-adapter.js` loads the entry script, waits for `createCPlusCompiler()`, and normalizes the result for the terminal pane.

## Deploy to GitHub Pages

The workflow is `.github/workflows/pages.yml`. It uploads the `website/` folder as a static Pages artifact.

One-time setup on GitHub:

1. Open repository **Settings → Pages**.
2. Set **Build and deployment → Source** to **GitHub Actions**.
3. Save.

Deploy from the repository root:

```sh
git add website .github/workflows/pages.yml
git commit -m "docs: add C+ website and playground"
git push origin website
```

The workflow runs on push to `website`, `alpha-version`, or `main` when `website/**` changes. You can also start it from **Actions → pages → Run workflow**.

Live URLs:

- Home: `https://haseeb-heaven.github.io/c-plus/`
- Docs: `https://haseeb-heaven.github.io/c-plus/docs/`
- Playground: `https://haseeb-heaven.github.io/c-plus/playground/`

If the repo is renamed or moved to an organization, the same workflow and relative links work at the new subpath, for example `https://<org>.github.io/<repo>/playground/`.
