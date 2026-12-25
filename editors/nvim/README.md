# C+ for Neovim

Filetype detection (`.cp`, `.hp`), comment settings, indentation and
Tree-sitter queries for C+.

**There is no C+ language server yet.** No `cplus-lsp` binary or LSP module
exists in this repository, so this plugin provides syntax highlighting, folds
and indentation only; diagnostics, hover and go-to-definition are unavailable
until one is written.

## 1. Filetype detection and indentation

### With `lazy.nvim` (local checkout)

```lua
{
  dir = "/path/to/c-plus/editors/nvim",
  name = "cplus.nvim",
}
```

### Manual installation

```sh
mkdir -p ~/.config/nvim
cd editors/nvim && cp -r ftdetect ftplugin indent lua queries ~/.config/nvim/
```

Opening a `.cp` or `.hp` file sets `filetype=cplus`, four-space indentation,
`gc` comment toggling with `//` and `/* */` block comments, and bracket-based
indentation that does not need the parser.

## 2. Tree-sitter: highlighting and folds

The queries live in `queries/cplus/`. `highlights.scm` is a byte-identical
copy of `editors/tree-sitter/queries/highlights.scm`; `folds.scm` exists only
for Neovim (see the query-sync rule in [`../README.md`](../README.md)).

The generated parser uses Tree-sitter ABI 15, so Neovim 0.11+ is required to
load it.

### Register the parser with `nvim-treesitter`

Generate the parser in a local checkout first (`editors/tree-sitter/`):

```sh
cd editors/tree-sitter
npx tree-sitter-cli generate
```

`nvim-treesitter` (`main` branch, Neovim 0.12+):

```lua
vim.api.nvim_create_autocmd("User", {
  pattern = "TSUpdate",
  callback = function()
    require("nvim-treesitter.parsers").cplus = {
      install_info = { url = "/path/to/c-plus/editors/tree-sitter" },
    }
  end,
})
```

`nvim-treesitter` (`master` branch, Neovim 0.11):

```lua
local parser_config = require("nvim-treesitter.parsers").get_parser_configs()
parser_config.cplus = {
  install_info = {
    url = "/path/to/c-plus/editors/tree-sitter",
    files = { "src/parser.c", "src/scanner.c" },
    generate_requires_npm = false,
    requires_generate_from_grammar = false,
  },
  filetype = "cplus",
}
```

Then run `:TSInstall cplus`.

### Turn on highlighting and folds

Neovim does not start Tree-sitter automatically. In `init.lua`:

```lua
vim.api.nvim_create_autocmd("FileType", {
  pattern = "cplus",
  callback = function()
    vim.treesitter.start()
    vim.wo[0][0].foldmethod = "expr"
    vim.wo[0][0].foldexpr = "v:lua.vim.treesitter.foldexpr()"
    vim.wo[0][0].foldlevel = 99
  end,
})
```

## 3. Language server

C+ has no language server at this time. If a language server is added later,
attach it through `vim.lsp.config("cplus", ...)` and `vim.lsp.enable("cplus")`
with the same `cp`/`hp` filetypes; nothing is required today.
