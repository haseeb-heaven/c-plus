# C+ for Zed

Zed extension for C+ (`.cp` and `.hp` files): Tree-sitter syntax highlighting,
bracket matching, auto-closing pairs, comment toggling, indentation and the
file outline. The query files in `languages/cplus/` are byte-identical copies
of `editors/tree-sitter/queries/` (see the query-sync rule in
[`../README.md`](../README.md)).

There is no C+ language server yet, so this extension provides syntax and
language configuration only — no diagnostics, hover, or go-to-definition.

## Install as a dev extension

The parser is generated locally with `npx tree-sitter-cli generate`; the
generated `src/parser.c` and `src/grammar.json` are gitignored in
`editors/tree-sitter/`. To test in Zed:

1. Build a scratch git repository containing the grammar and generated
   parser:

   ```sh
   cd editors/tree-sitter
   npx tree-sitter-cli generate
   mkdir -p /tmp/tree-sitter-cplus/src
   cp grammar.js package.json tree-sitter.json /tmp/tree-sitter-cplus/
   cp -R src/ /tmp/tree-sitter-cplus/src/
   cd /tmp/tree-sitter-cplus
   git init && git add . && git commit -m "C+ grammar"
   git rev-parse HEAD
   ```

2. Point `[grammars.cplus]` in `editors/zed/extension.toml` at that local
   repository (`repository = "file:///tmp/tree-sitter-cplus"`) and set `rev`
   to the commit SHA printed above.

3. In Zed, open the extensions view and run **zed: install dev extension**,
   then choose the `editors/zed/` directory of this checkout.

4. Open a `.cp` or `.hp` file. Syntax highlighting, brackets and the outline
   should be active immediately.

The published `[grammars.cplus]` entry points at the future
`haseeb-heaven/tree-sitter-cplus` mirror, which will hold the generated
parser at its repository root. Until that mirror is created, use the local
flow above.
