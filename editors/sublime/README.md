# C+ for Sublime Text

Syntax highlighting (`source.cplus`) for `.cp` and `.hp` files in Sublime Text
(and TextMate), generated from
[`editors/textmate/cplus.tmLanguage.json`](../textmate/cplus.tmLanguage.json)
as a legacy `.tmLanguage` XML plist with `fileTypes: ["cp", "hp"]`.

There is no language server yet; this directory provides syntax highlighting
only.

## Install

Copy or symlink `cplus.tmLanguage` into your Sublime Text `Packages/User/` folder:

- **macOS:** `~/Library/Application Support/Sublime Text/Packages/User/`
- **Linux:** `~/.config/sublime-text/Packages/User/`
- **Windows:** `%APPDATA%\Sublime Text\Packages\User\`

For example, from the repository root on macOS:

```sh
mkdir -p "$HOME/Library/Application Support/Sublime Text/Packages/User"
ln -sf "$(pwd)/editors/sublime/cplus.tmLanguage" \
  "$HOME/Library/Application Support/Sublime Text/Packages/User/C+.tmLanguage"
```

Open any `.cp` or `.hp` file and Sublime Text selects **C+** automatically.

## Regenerating

`editors/textmate/cplus.tmLanguage.json` is the single authoring copy. Whenever
you edit it, regenerate `editors/sublime/cplus.tmLanguage` (dropping `$schema`
and inserting `fileTypes: ["cp", "hp"]` after `scopeName`) and verify:

```sh
python3 editors/check_grammar.py --write-sublime
python3 editors/check_grammar.py
plutil -lint editors/sublime/cplus.tmLanguage   # macOS
```
