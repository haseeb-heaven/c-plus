# Editor support for C+

Syntax grammars, queries and editor extensions for C+ (`.cp` sources and
`.hp` headers). Keywords and tokens come from
[`compiler/LangFeatures.h`](../compiler/LangFeatures.h) and
[`compiler/Sema/CPlusLexer.cpp`](../compiler/Sema/CPlusLexer.cpp).

| Editor | What you get | How to set it up |
| --- | --- | --- |
| VS Code, Cursor, Windsurf, VSCodium | Highlighting, auto-closing brackets and quotes, toggling `//` and `/* */` comments, brace indentation | [Package the extension and install it](textmate/README.md#install) |
| Sublime Text | Highlighting | [Copy one file](sublime/README.md#install) |
| Any TextMate-compatible highlighter (TextMate, Shiki) | Highlighting from the standalone `source.cplus` grammar | Load [`textmate/cplus.tmLanguage.json`](textmate/cplus.tmLanguage.json) directly |
| Zed | Highlighting, auto-closing brackets, toggling comments, indentation, outline | Install [`zed/`](zed/README.md) as a dev extension |
| Neovim | Filetype detection, highlighting, folds, indentation, comment settings | [Install the plugin and the parser](nvim/README.md) |
| Tree-sitter | Grammar, highlighting, brackets, indentation, outline queries | Work in `editors/tree-sitter/` |

There is no language server for C+ yet. No editor integration starts one, so
editors show syntax highlighting and editing rules only: no errors while you
type, hover text, completion, go to definition or LSP outline. Compiler
diagnostics come from `c+` itself.

The rest of this page is for working on the grammars.

## Layout

| Path | Purpose |
| --- | --- |
| `editors/tree-sitter/` | Authoring grammar (`grammar.js`), a small hand-written external scanner (`src/scanner.c`) that disambiguates template `<` and `region` headers, and queries (`queries/*.scm`). Generated parser artifacts (`src/parser.c`, `src/grammar.json`, `src/node-types.json`, `src/tree_sitter/`) are gitignored. |
| `editors/textmate/` | TextMate grammar (`source.cplus` in `cplus.tmLanguage.json`), `language-configuration.json`, VS Code extension manifest (`package.json`), `README.md`, and `LICENSE`. |
| `editors/sublime/` | Sublime Text XML plist grammar (`cplus.tmLanguage`, generated from `editors/textmate/cplus.tmLanguage.json` with `fileTypes: ["cp", "hp"]`) and `README.md`. |
| `editors/check_grammar.py` | Drift check: validates every JSON file and the plist, asserts the plist matches the TextMate JSON, and asserts the grammar covers every keyword and punctuator the compiler sources define. |
| `editors/zed/` | Zed extension (`extension.toml`) and language configuration (`languages/cplus/`). The `*.scm` query files are plain byte-identical copies of `editors/tree-sitter/queries/`. |
| `editors/nvim/` | Neovim filetype detection (`ftdetect/cplus.lua`), settings (`ftplugin/cplus.lua`), indentation (`indent/cplus.lua`, `lua/cplus/indent.lua`), queries (`queries/cplus/`), and setup instructions (`README.md`). |

## Source of truth

For the TextMate grammar, `editors/textmate/cplus.tmLanguage.json` is the
single authoring copy. The keyword spellings come from
`compiler/LangFeatures.h` and `compiler/Sema/CPlusLexer.{h,cpp}`, and the
contextual keywords (`defer`, `template`, `typename`, `auto`, `this`) come
from the language spec in `docs/spec/cplus-0.3-spec.md`. The operator rule
mirrors the `kPunctuators` table in `compiler/Sema/CPlusLexer.cpp`.

`CPlusLexer` has no raw-string (`r"..."`) or format-string literal form; it
lexes `"..."`, `'...'` and the `u8`, `u`, `U`, `L` encoding prefixes (plus
escapes and an escaped-newline splice), so the grammar highlights exactly
those.

## Checking and regenerating

After editing the TextMate grammar, regenerate the Sublime plist and run the
drift check:

```sh
python3 editors/check_grammar.py --write-sublime
python3 editors/check_grammar.py
```

The check runs as the `editors_grammar` CTest case (it needs only Python 3,
not a built compiler):

```sh
ctest --test-dir build -R editors_grammar --output-on-failure
```

It fails if the grammar is missing a keyword from `compiler/LangFeatures.h` or
`compiler/Sema/CPlusLexer.{h,cpp}`, a spec contextual keyword, or a punctuator
from `CPlusLexer.cpp`'s `kPunctuators` table, or if the Sublime plist has
drifted from the TextMate JSON.

## TextMate / VS Code

`editors/textmate/` is a standalone VS Code extension providing `source.cplus`
highlighting (`cplus.tmLanguage.json`) and bracket/comment rules
(`language-configuration.json`). It also works in Cursor, Windsurf, VSCodium,
and any TextMate-compatible highlighter (such as Shiki).

See [editors/textmate/README.md](./textmate/README.md) for how to package it as
a `.vsix` or link it.

## Sublime Text

`editors/sublime/cplus.tmLanguage` is a legacy `.tmLanguage` XML plist derived
from `editors/textmate/cplus.tmLanguage.json` with `fileTypes: ["cp", "hp"]`
(checked for drift by `editors/check_grammar.py`). See
[editors/sublime/README.md](./sublime/README.md) for installation and
regeneration steps.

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

## Zed

`editors/zed/extension.toml` provides syntax highlighting, brackets,
indentation and the outline; see [editors/zed/README.md](./zed/README.md) for
the dev-extension installation flow (the grammar mirror repository does not
exist yet, so the README describes pointing at a local scratch repository).

## Neovim

See [editors/nvim/README.md](./nvim/README.md) for filetype detection,
indentation, queries and `nvim-treesitter` registration. There is no C+
language server to configure.
