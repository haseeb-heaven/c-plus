# C+ website and playground

Static website and browser playground for the C+ (C Plus) language.

- Canonical site name: <https://c-plus-lang.vercel.app/>
- GitHub repo: <https://github.com/haseeb-heaven/c-plus>
- License: MIT
- Site stack: plain HTML, CSS, and JavaScript. No build step.
- Playground editor: CodeMirror 5.65.16, vendored locally under `playground/vendor/codemirror/` (MIT).
- Compiler status: preview mode. The UI shell is ready; the C+ WebAssembly compiler is not bundled yet.

## File tree

```
website/
├── .nojekyll
├── README.md
├── index.html                      # Landing page
├── vercel.json                     # Vercel headers and clean URLs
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
```

## Run locally

From the repository root:

```sh
python3 -m http.server 8000 --directory website
```

Open:

- <http://localhost:8000/> — landing page
- <http://localhost:8000/docs/> — docs
- <http://localhost:8000/playground/> — playground

All links are relative, so the site works at a domain root (`c-plus-lang.vercel.app`) and under a GitHub Pages project subpath such as `https://<user>.github.io/<repo>/playground/`.

## Playground behavior

- Preloaded examples: Hello World (C+ stdlib), Checked access contract, RAII `drop()`, Zero-heap containers.
- Shortcuts: `Ctrl+Enter`, `Cmd+Enter`, or `F9` runs the code.
- Preview mode: Run shows a clear placeholder message. The source is **not** compiled or executed.
- When a WASM compiler is added and enabled, the preview banner hides and Run calls the real compiler.

## Integrate the real C+ WASM compiler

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

Project page URL (for the current repo name): `https://haseeb-heaven.github.io/c-plus/`.
If the repo is renamed or moved to an organization, the same workflow and relative links work at the new subpath, for example `https://<org>.github.io/<repo>/playground/`.

## Deploy to Vercel (c-plus-lang.vercel.app)

The site is prepared for Vercel project name `c-plus-lang`, which gives the default URL `https://c-plus-lang.vercel.app/`.

The Vercel CLI is installed but the current token is not valid. Log in first:

```sh
vercel login
```

Then, from the repository root:

```sh
cd website
vercel link --project c-plus-lang --yes
vercel --prod
```

Vercel serves `index.html`, `docs/index.html`, and `playground/index.html` at `/`, `/docs`, and `/playground` (with trailing-slash support). `vercel.json` adds clean URLs and basic security headers.
