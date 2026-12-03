local ck = require('ck')
local log = ck.log.new('system/utils.lua')

local utils = {}

function utils.print_table(t, context_log, indent)
  indent = indent or 0
  log    = context_log or log

  for k, v in pairs(t) do
    local formatting = string.rep("  ", indent) .. k .. ": "
    if type(v) == "table" then
      log.debug(formatting)
      utils.print_table(v, log, indent + 1)
    else
      log.debug(formatting .. tostring(v))
    end
  end
end

function utils.compile_chunk(content, name, chunk_env)
  local chunk, error = load(content, "@" .. name, "t", chunk_env)

  if not chunk then
    return nil, debug.traceback(string.format("Syntax error compiling '%s':\n%s", name, error), 2)
  end

  return chunk
end

function utils.safe_exec(callback, name)
  -- setfenv(chunk, env)

  local success, result = xpcall(callback, debug.traceback)
  if not success then
    return false, string.format("Runtime error executing '%s':\n%s", name, result)
  end

  return true, result
end

function utils.shallow_copy(orig)
  if type(orig) ~= 'table' then return orig end

  local copy = {}
  for k, v in pairs(orig) do
    copy[k] = v
  end
  return copy
end

function utils.deep_copy(orig)
  local orig_type = type(orig)
  local copy

  if orig_type == 'table' then
    copy = {}
    for orig_key, orig_value in next, orig, nil do
      copy[utils.deep_copy(orig_key)] = utils.deep_copy(orig_value)
    end
    setmetatable(copy, utils.deep_copy(getmetatable(orig)))
  else
    copy = orig
  end

  return copy
end

function utils.make_readonly(orig_table, log_context)
  if type(orig_table) ~= "table" then return orig_table end

  local proxy = {}
  local mt = {
    __index = function(_, key)
      local value = orig_table[key]
      if type(value) == "table" then
        return utils.make_readonly(value, log_context)
      end
      return value
    end,

    __newindex = function(_, key, value)
      local msg = string.format(
        "[%s] ERROR: Attempt to modify ReadOnly state field '%s' = '%s'!",
        tostring(log_context), tostring(key), tostring(value)
      )

      error(msg .. "\n" .. debug.traceback())
    end,

    __metatable = "Access Denied"
  }

  setmetatable(proxy, mt)
  return proxy
end

function utils.readonly_table(t)
  return setmetatable({}, {
    __index = t,
    __newindex = function(_, k, v)
      error(string.format("Attempt to modify read-only constant '%s'", tostring(k)), 2)
    end,
    __metatable = false,
  })
end

---checks if val is nil, empty or only consists of spaces
---@param val any
---@return boolean
function utils.is_blank(val)
  if val == nil then
    return true
  end

  local str = tostring(val)

  return str:match("^%s*$") ~= nil
end

local function format_val(v)
  if v == nil then return "nil" end
  if type(v) == "string" then return string.format("'%s'", v) end
  if type(v) == "table" then return "{...}" end
  if type(v) == "cdata" then return tostring(v) end
  return tostring(v)
end

---Logs context and args
---@param prefix string function_name
function utils.dump_args(prefix, ...)
  local n = select("#", ...)
  local args = {...}
  local formatted = {}

  for i = 1, n do
    table.insert(formatted, string.format("arg[%d]: %s", i, format_val(args[i])))
  end

  log.debug:minimal("[%s] Called with -> %s", prefix, table.concat(formatted, ", "))
end

function utils.trace(name, func)
  return function(...)
    utils.dump_args(name, ...)
    return func(...)
  end
end

function utils.table_remove_by_value(list, value)
  if not list then return false end

  for index = #list, 1, -1 do
    if list[index] == value then
      table.remove(list, index)
      return true
    end
  end

  return false
end

function utils.table_is_empty(table)
  return next(table) == nil
end

function utils.read_file(path, context_log)
  local file = io.open(path, "r")
  local log = context_log or log

  if not file then
    log.error("Cannot open mod file: " .. path)
    return false
  end

  local content = file:read("*a")
  file:close()

  return content
end

return utils
