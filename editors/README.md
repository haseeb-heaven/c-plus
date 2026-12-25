# Editor support for C+

Syntax grammars and an editor extension for C+ (`.cp` sources and `.hp` headers).

| Editor | What you get | How to set it up |
| --- | --- | --- |
| VS Code, Cursor, Windsurf, VSCodium | Highlighting, auto-closing brackets and quotes, toggling `//` and `/* */` comments, brace indentation | [Package the extension and install it](textmate/README.md#install) |
| Sublime Text | Highlighting | [Copy one file](sublime/README.md#install) |
| Any TextMate-compatible highlighter (TextMate, Shiki) | Highlighting from the standalone `source.cplus` grammar | Load [`textmate/cplus.tmLanguage.json`](textmate/cplus.tmLanguage.json) directly |

There is no language server for C+ yet. No editor integration starts one, so
editors show syntax highlighting and editing rules only: no errors while you
type, hover text, completion, go to definition or outline. Compiler diagnostics
come from `c+` itself.

The rest of this page is for working on the grammars.

## Layout

| Path | Purpose |
| --- | --- |
| `editors/textmate/` | TextMate grammar (`source.cplus` in `cplus.tmLanguage.json`), `language-configuration.json`, VS Code extension manifest (`package.json`), `README.md`, and `LICENSE`. |
| `editors/sublime/` | Sublime Text XML plist grammar (`cplus.tmLanguage`, generated from `editors/textmate/cplus.tmLanguage.json` with `fileTypes: ["cp", "hp"]`) and `README.md`. |
| `editors/check_grammar.py` | Drift check: validates every JSON file and the plist, asserts the plist matches the TextMate JSON, and asserts the grammar covers every keyword and punctuator the compiler sources define. |

## Source of truth

`editors/textmate/cplus.tmLanguage.json` is the single authoring copy. The
keyword spellings come from `compiler/LangFeatures.h` and
`compiler/Sema/CPlusLexer.{h,cpp}`, and the contextual keywords (`defer`,
`template`, `typename`, `auto`, `this`) from the language spec in
`docs/spec/cplus-0.3-spec.md`. The operator rule mirrors the `kPunctuators`
table in `compiler/Sema/CPlusLexer.cpp`.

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
