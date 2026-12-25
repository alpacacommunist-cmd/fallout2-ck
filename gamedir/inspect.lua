#!/usr/bin/env luajit
local buffer = require('string.buffer')

local json_mode = false
local pos_args = {}
for i = 1, #arg do
  if arg[i] == '--json' then
    json_mode = true
  else
    table.insert(pos_args, arg[i])
  end
end

local slot_arg  = pos_args[1]
local scope_flt = pos_args[2]
local mod_flt   = pos_args[3]

if not slot_arg then
  print('Usage: luajit tools/inspect_db.lua <slot_num_or_path> [scope] [mod_id] [--json]')
  os.exit(1)
end

local db_path = slot_arg
if slot_arg:match('^%d+$') then
  db_path = string.format('data/SAVEGAME/SLOT%02d/ck_state.db', tonumber(slot_arg))
end

local f = io.open(db_path, 'rb')
if not f then
  io.stderr:write('Error: file not found -> ' .. db_path .. '\n')
  os.exit(1)
end
f:close()

local function sql_escape(s)
  return s:gsub("'", "''")
end

local where = {}
if scope_flt then table.insert(where, string.format("scope = '%s'", sql_escape(scope_flt))) end
if mod_flt   then table.insert(where, string.format("mod_id = '%s'", sql_escape(mod_flt))) end

local sql = 'SELECT scope, mod_id, length(data), hex(data) FROM mod_state'
if #where > 0 then
  sql = sql .. ' WHERE ' .. table.concat(where, ' AND ')
end
sql = sql .. ' ORDER BY scope, mod_id;'

local cmd = string.format('sqlite3 -separator "|" "%s" "%s"', db_path, sql)
local pipe = io.popen(cmd, 'r')
if not pipe then
  io.stderr:write('Error: failed to run sqlite3 CLI\n')
  os.exit(1)
end

local function hex_to_bin(hex)
  return (hex:gsub('..', function(cc)
    return string.char(tonumber(cc, 16))
  end))
end

local function json_escape(s)
  return s:gsub('[\\"\b\f\n\r\t]', {
    ['\\'] = '\\\\', ['"'] = '\\"', ['\b'] = '\\b',
    ['\f'] = '\\f',  ['\n'] = '\\n', ['\r'] = '\\r', ['\t'] = '\\t'
  })
end

local function is_array(t)
  local count = 0
  for k in pairs(t) do
    if type(k) ~= 'number' or k < 1 or math.floor(k) ~= k then return false end
    count = count + 1
  end
  return count > 0 and count == #t
end

local function to_json(val, indent)
  indent = indent or ''
  local t = type(val)
  if val == nil then return 'null' end
  if t == 'boolean' or t == 'number' then return tostring(val) end
  if t == 'string' then return '"' .. json_escape(val) .. '"' end
  if t ~= 'table' then return '"' .. json_escape(tostring(val)) .. '"' end

  if next(val) == nil then return '{}' end

  local next_indent = indent .. '  '
  if is_array(val) then
    local items = {}
    for i = 1, #val do
      table.insert(items, next_indent .. to_json(val[i], next_indent))
    end
    return '[\n' .. table.concat(items, ',\n') .. '\n' .. indent .. ']'
  end

  local keys = {}
  for k in pairs(val) do table.insert(keys, k) end
  table.sort(keys, function(a, b) return tostring(a) < tostring(b) end)

  local items = {}
  for _, k in ipairs(keys) do
    local entry = string.format('%s"%s": %s', next_indent, json_escape(tostring(k)), to_json(val[k], next_indent))
    table.insert(items, entry)
  end
  return '{\n' .. table.concat(items, ',\n') .. '\n' .. indent .. '}'
end

local function print_tree(val, indent)
  indent = indent or ''
  if type(val) ~= 'table' then
    print(indent .. tostring(val))
    return
  end

  local keys = {}
  for k in pairs(val) do table.insert(keys, k) end
  table.sort(keys, function(a, b)
    if type(a) == type(b) then return a < b end
    return tostring(a) < tostring(b)
  end)

  for _, k in ipairs(keys) do
    local v = val[k]
    local key_label = type(k) == 'number' and ('[' .. k .. ']') or tostring(k)
    if type(v) == 'table' then
      if next(v) == nil then
        print(indent .. key_label .. ': {}')
      else
        print(indent .. key_label .. ':')
        print_tree(v, indent .. '  ')
      end
    else
      print(indent .. key_label .. ': ' .. tostring(v))
    end
  end
end

local json_root = {}
local count = 0

for line in pipe:lines() do
  local scope, mod_id, size, hex_data = line:match('^([^|]+)|([^|]+)|(%d+)|(.*)$')
  if scope and hex_data then
    count = count + 1
    local ok, decoded = pcall(buffer.decode, hex_to_bin(hex_data))
    if json_mode then
      json_root[scope] = json_root[scope] or {}
      json_root[scope][mod_id] = ok and decoded or { _error = tostring(decoded) }
    else
      print(string.format('\n=== [%s] %s (%s bytes) ===', scope, mod_id, size))
      if ok then
        print_tree(decoded, '  ')
      else
        print('  <decode error: ' .. tostring(decoded) .. '>')
      end
    end
  end
end
pipe:close()

if json_mode then
  print(to_json(json_root))
elseif count == 0 then
  print('No matching records found in ' .. db_path)
end
