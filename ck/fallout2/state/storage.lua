local ck     = require('ck')
local ffi    = require('ffi')
local utils  = require('ck.system.utils')
local buffer = require('string.buffer')
local sqlite = require('ck.system.ffi.sqlite')

local storage = {}
local log = ck.log.new('state/sqlite.lua')

local SCHEMA_SQL = [[
  CREATE TABLE IF NOT EXISTS mod_state (
    scope  TEXT NOT NULL,
    mod_id TEXT NOT NULL,
    data   BLOB NOT NULL,
    PRIMARY KEY (scope, mod_id)
  );
]]

function storage.inspect(path, filter_scope, filter_mod)
  local db = sqlite.open(path, true)
  if not db then return end

  local stmt = ffi.C.vendor_sqlite_prepare(db.raw, 'SELECT scope, mod_id, data FROM mod_state;')
  if stmt ~= nil then
    while ffi.C.vendor_sqlite_step(stmt) == sqlite.ROW do
      local scope_ptr = ffi.C.vendor_sqlite_column_text(stmt, 0)
      local mod_ptr   = ffi.C.vendor_sqlite_column_text(stmt, 1)

      if scope_ptr ~= nil and mod_ptr ~= nil then
        local scope  = ffi.string(scope_ptr)
        local mod_id = ffi.string(mod_ptr)

        if (not filter_scope or scope == filter_scope) and (not filter_mod or mod_id == filter_mod) then
          log.info:rule(scope .. ' | ' .. mod_id)
          utils.print_table(db:decode_blob(stmt, 2), log)
        end
      end
    end
    ffi.C.vendor_sqlite_finalize(stmt)
  end

  db:close()
end

function storage.load(path, base_template)
  local db = sqlite.open(path, true)
  if not db then
    return nil
  end

  local loaded = base_template and utils.deep_copy(base_template) or { maps = {} }

  local stmt = ffi.C.vendor_sqlite_prepare(db.raw, 'SELECT scope, mod_id, data FROM mod_state;')
  if stmt ~= nil then
    while ffi.C.vendor_sqlite_step(stmt) == sqlite.ROW do
      local scope_ptr = ffi.C.vendor_sqlite_column_text(stmt, 0)
      local mod_ptr   = ffi.C.vendor_sqlite_column_text(stmt, 1)

      if scope_ptr ~= nil and mod_ptr ~= nil then
        local scope  = ffi.string(scope_ptr)
        local mod_id = ffi.string(mod_ptr)
        local data   = db:decode_blob(stmt, 2)

        if data ~= nil then
          local map_id_str = scope:match('^map:(%d+)$')
          if map_id_str then
            local map_id = tonumber(map_id_str)
            loaded.maps[map_id] = loaded.maps[map_id] or {}
            loaded.maps[map_id][mod_id] = data
          elseif scope == 'core' then
            loaded[mod_id] = data
          end
        end
      end
    end
    ffi.C.vendor_sqlite_finalize(stmt)
  end

  db:close()
  return loaded
end

function storage.save(path, snapshot)
  local db = sqlite.open(path, false)
  if not db then return false end

  db:transaction(function()
    db:exec(SCHEMA_SQL)
    db:exec('DELETE FROM mod_state;')

    local stmt = ffi.C.vendor_sqlite_prepare(
      db.raw,
      'INSERT INTO mod_state (scope, mod_id, data) VALUES (?, ?, ?);'
    )
    if stmt == nil then return end

    local function put(scope, mod_id, data)
      if data == nil or type(data) ~= 'table' then return end

      local encoded = buffer.encode(data)

      ffi.C.vendor_sqlite_bind_text(stmt, 1, scope)
      ffi.C.vendor_sqlite_bind_text(stmt, 2, mod_id)
      ffi.C.vendor_sqlite_bind_blob(stmt, 3, encoded, #encoded)
      ffi.C.vendor_sqlite_step(stmt)
      ffi.C.vendor_sqlite_reset(stmt)
    end

    put('core', 'global', snapshot.global)
    put('core', 'player', snapshot.player)
    put('core', 'proto_list', snapshot.proto_list)

    if snapshot.maps then
      for map_id, mods_table in pairs(snapshot.maps) do
        local scope = 'map:' .. tostring(map_id)

        for mod_id, mod_data in pairs(mods_table) do
          put(scope, mod_id, mod_data)
        end
      end
    end

    ffi.C.vendor_sqlite_finalize(stmt)
  end)

  db:close()

  return true
end

return storage
