# C+ for VS Code

Syntax highlighting (`source.cplus`) and bracket/comment editing rules for the C+ programming language, backed by TextMate (`cplus.tmLanguage.json`).

Works in VS Code, Cursor, Windsurf, and VSCodium.

## Features

- TextMate syntax highlighting for `.cp` and `.hp` files: C17 and C+ keywords (`resource`, `class`, `owned`, `managed`, `defer`, `self`, `nullptr`, `template`, `typename`, …), primitive types, `cplus_*` allocation and ownership builtins, control keywords, function names, type names, and operators from `CPlusLexer`'s punctuator table.
- Literals the lexer knows: `"..."` and `'...'` with C escapes and the `u8`/`u`/`U`/`L` prefixes, decimal/hex/binary/floating-point numbers with `_` separators and suffixes. The lexer has no raw-string or format-string literal form, so none is highlighted.
- `//` (including `///`) and `/* */` comments, plus ISO C preprocessor directives and `#include` header names.
- Auto-closing brackets and quotes, `//` and `/* */` comment toggling, and brace indentation rules.
- No language server yet: the extension doesn't start one, so it shows no errors, hover text or definitions.

## Install

Both ways start in the root folder of a checkout of this repository.

### Package and install a `.vsix`

```sh
cd editors/textmate
bunx @vscode/vsce package --no-dependencies
code --install-extension cplus-0.1.0.vsix
```

Substitute `npx` for `bunx` if you don't have Bun. The extension has no
dependencies. Without the flag, `vsce` looks for them with npm and fails if you
don't have it.

Substitute `cursor`, `windsurf`, or `codium` for `code` as needed.

### Local symlink (development)

Start VS Code first. It only notices a new link in this folder while it's
running.

```sh
ln -s "$(pwd)/editors/textmate" ~/.vscode/extensions/cplus
```

Reload the editor window after creating the symlink.

### Using the grammar elsewhere (Shiki, etc.)

`cplus.tmLanguage.json` is a standalone TextMate grammar with scope
`source.cplus` and can be loaded directly into Shiki or any compatible
highlighter. For Sublime Text (which reads XML plist `.tmLanguage` files instead
of JSON), see [`editors/sublime/`](../sublime/README.md).

## Keeping the grammar in sync

`cplus.tmLanguage.json` must list every C+ keyword from
`compiler/LangFeatures.h` and `compiler/Sema/CPlusLexer.{h,cpp}`, and every
operator from `CPlusLexer.cpp`'s `kPunctuators` table. Check it from the
repository root with:

```sh
python3 editors/check_grammar.py
```

## License

MIT — see [LICENSE](./LICENSE).
