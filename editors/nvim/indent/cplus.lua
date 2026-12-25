if vim.b.did_indent then return end
vim.b.did_indent = 1

vim.bo.indentexpr = "v:lua.require'cplus.indent'.get(v:lnum)"
vim.bo.indentkeys = "0{,0},0),0],!^F,o,O,0=if ,0=else ,0=case ,0=default:"
vim.b.undo_indent = "setlocal indentexpr< indentkeys<"
