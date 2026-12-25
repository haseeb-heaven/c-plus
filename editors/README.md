# Editor support for C+

Syntax grammars, queries and editor extensions for C+ (`.cp` and `.hp` files).
C+ is a C dialect; keywords and tokens come from
[`compiler/Sema/CPlusLexer.cpp`](../compiler/Sema/CPlusLexer.cpp) and
[`compiler/LangFeatures.h`](../compiler/LangFeatures.h).

| Editor | What you get | How to set it up |
| --- | --- | --- |
| Zed | Highlighting, auto-closing brackets, toggling comments, indentation, outline | Install [`editors/zed/`](zed/README.md) as a dev extension |
| Neovim | Filetype detection, highlighting, folds, indentation, comment settings | [Install the plugin and the parser](nvim/README.md) |
| Tree-sitter | Grammar, highlighting, brackets, indentation, outline queries | `editors/tree-sitter/` |

**There is no C+ language server.** Neither the Zed extension nor the Neovim
plugin provides diagnostics, hover, or go-to-definition.

## Layout

| Path | Purpose |
| --- | --- |
| `editors/tree-sitter/` | Authoring grammar (`grammar.js`), a small hand-written external scanner (`src/scanner.c`) that disambiguates template `<` and `region` headers, and queries (`queries/*.scm`). Generated parser artifacts (`src/parser.c`, `src/grammar.json`, `src/node-types.json`, `src/tree_sitter/`) are gitignored. |
| `editors/zed/` | Zed extension (`extension.toml`) and language configuration (`languages/cplus/`). The `*.scm` query files are plain byte-identical copies of `editors/tree-sitter/queries/`. |
| `editors/nvim/` | Neovim filetype detection (`ftdetect/cplus.lua`), settings (`ftplugin/cplus.lua`), indentation (`indent/cplus.lua`, `lua/cplus/indent.lua`), queries (`queries/cplus/`), and setup instructions (`README.md`). |

## Tree-sitter

Generate and test the parser from `editors/tree-sitter/`:

```sh
cd editors/tree-sitter
npx tree-sitter-cli generate
npx tree-sitter-cli test
npx tree-sitter-cli parse -q '../../examples/**/*.cp' '../../examples/**/*.hp'
```

### Query sync rule

`editors/tree-sitter/queries/*.scm` is the single authoring copy. Whenever a
query changes there, copy it verbatim into the other editors and verify zero
diff:

```sh
cp editors/tree-sitter/queries/highlights.scm editors/zed/languages/cplus/highlights.scm
cp editors/tree-sitter/queries/brackets.scm   editors/zed/languages/cplus/brackets.scm
cp editors/tree-sitter/queries/indents.scm    editors/zed/languages/cplus/indents.scm
cp editors/tree-sitter/queries/outline.scm    editors/zed/languages/cplus/outline.scm
cp editors/tree-sitter/queries/highlights.scm editors/nvim/queries/cplus/highlights.scm

diff -ru editors/tree-sitter/queries/ editors/zed/languages/cplus/ --exclude=config.toml
diff editors/tree-sitter/queries/highlights.scm editors/nvim/queries/cplus/highlights.scm
```

`folds.scm` exists only under `editors/nvim/queries/cplus/`: Neovim uses it
for folds, while Zed takes folds and indentation from `indents.scm` and the
language configuration.

### Known deviations

- The grammar is adapted from [tree-sitter-c](https://github.com/tree-sitter/tree-sitter-c)
  (MIT) and extended with the C+ surface syntax: classes, `resource` structs,
  templates, `owned`/`managed`, `defer`, `try`/`catch`/`throw`, range-for,
  `if` initializers, `@` annotations and `region` blocks.
- `src/scanner.c` peeks past `<` so a template argument list gets its own
  external token only when the contents look like template arguments; plain
  comparisons (`a < b`) stay binary expressions. It also recognizes `region`
  block headers while leaving `region` usable as an identifier.
- C+ keywords are contextual in the lexer; classes, templates and declarations
  are parsed structurally, while other keywords (`self`, `this`, builtins such
  as `cplus_new`) are highlighted through identifier queries.
- Three files in `tests/` still produce parse errors: two intentionally
  malformed fuzz-corpus inputs (`unterminated-*`) and one large generated
  harness (`tests/fuzz10k/json_log/compiled_probe.cp`).
