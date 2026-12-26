-- Brace/bracket-based indentation for C+ without requiring the Tree-sitter parser.
local M = {}

local function opens_block(line)
  return line:match("{%s*$") or line:match("%(%s*$") or line:match("%[%s*$")
end

local function starts_with_close(line)
  return line:match("^%s*[})%]]")
end

function M.get(lnum)
  local prev = vim.fn.prevnonblank(lnum - 1)
  if prev <= 0 then
    return 0
  end

  local shiftwidth = vim.bo.shiftwidth
  if shiftwidth <= 0 then
    shiftwidth = 4
  end

  local indent = vim.fn.indent(prev)
  local prev_line = vim.fn.getline(prev)
  if opens_block(prev_line) then
    indent = indent + shiftwidth
  end

  local cur_line = vim.fn.getline(lnum)
  if starts_with_close(cur_line) then
    indent = indent - shiftwidth
  end

  if indent < 0 then
    indent = 0
  end
  return indent
end

return M
