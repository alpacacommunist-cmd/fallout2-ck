local ck     = require('ck')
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

-- Debug helper: decodes and pretty-prints stored BLOB entries for the given save slot,
-- optionally filtered by `scope` (e.g., `'map:4'`, `'core'`) and/or `mod_id`.
function storage.inspect(path, filter_scope, filter_mod)
  local db = sqlite.open(path, true)
  if not db then return end

  local query = db:select('scope', 'mod_id', 'data')
    :from('mod_state')
    :blob('data')
    :order_by('scope, mod_id')

  if filter_scope then query:where('scope', filter_scope) end
  if filter_mod   then query:where('mod_id', filter_mod) end

  for _, row in ipairs(query:all()) do
    log.info:rule(row.scope .. ' | ' .. row.mod_id)
    utils.print_table(row.data, log)
  end

  db:close()
end

-- SQLite persistence backend for mod runtime state (`ck_state.db` per save slot).
-- Stores each mod's map and core state as an isolated binary BLOB keyed by `(scope, mod_id)`,
-- avoiding rigid SQL schema migrations while keeping save slots self-contained.

-- Loads all saved `(scope, mod_id)` BLOBs into a fresh copy of `base_template`.
-- Returns `nil` when no sidecar DB exists yet (e.g., new game or vanilla save slot).
function storage.load(path, base_template)
  local db = sqlite.open(path, true)
  if not db then return nil end

  local loaded = base_template and utils.deep_copy(base_template) or { maps = {} }
  local rows = db:select('scope', 'mod_id', 'data'):from('mod_state'):blob('data'):all()

  for _, row in ipairs(rows) do
    if row.data ~= nil then
      local map_id_str = row.scope:match('^map:(%d+)$')

      if map_id_str then
        local map_id = tonumber(map_id_str)

        loaded.maps[map_id] = loaded.maps[map_id] or {}
        loaded.maps[map_id][row.mod_id] = row.data
      elseif row.scope == 'core' then
        loaded[row.mod_id] = row.data
      end
    end
  end

  db:close()

  return loaded
end

-- Atomically replaces the slot's `mod_state` table with the current in-memory state snapshot.
function storage.save(path, snapshot)
  local db = sqlite.open(path, false)
  if not db then return false end

  db:transaction(function()
    db:exec(SCHEMA_SQL)
    db:delete('mod_state'):run()

    db:insert('mod_state'):blob('data'):batch(function(put)
      local function save_entry(scope, mod_id, data)
        if type(data) == 'table' then
          put({ scope = scope, mod_id = mod_id, data = data })
        end
      end

      save_entry('core', 'global', snapshot.global)
      save_entry('core', 'player', snapshot.player)
      save_entry('core', 'proto_list', snapshot.proto_list)

      if snapshot.maps then
        for map_id, mods_table in pairs(snapshot.maps) do
          local scope = 'map:' .. tostring(map_id)
          for mod_id, mod_data in pairs(mods_table) do
            save_entry(scope, mod_id, mod_data)
          end
        end
      end
    end)
  end)

  db:close()

  return true
end

return storage
