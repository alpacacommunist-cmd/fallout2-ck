-- ck/fallout2/state.lua
local ck    = require('ck')
local ffi   = require('ffi')
local utils = require('ck.system.utils')

local buffer = require('string.buffer')
local sqlite = require('ck.system.ffi.sqlite')

local state = {}
local log   = ck.log.new('state/init.lua')

local db_init_state = {
  ["global"] = {},
  ["player"] = { knowledge = {} },
  ["proto_list"] = {},

  ["maps"] = {}
}

state.db = utils.deep_copy(db_init_state)


local SCHEMA_SQL = [[
  CREATE TABLE IF NOT EXISTS mod_state (
    scope  TEXT NOT NULL,
    mod_id TEXT NOT NULL,
    data   BLOB NOT NULL,
    PRIMARY KEY (scope, mod_id)
  );
]]

function state.inspect_db(path, filter_scope, filter_mod)
  local db = sqlite.open(path, true)
  if not db then return end

  local stmt = ffi.C.vendor_sqlite_prepare(db.raw, 'SELECT scope, mod_id, data FROM mod_state;')
  while ffi.C.vendor_sqlite_step(stmt) == sqlite.ROW do
    local scope = ffi.string(ffi.C.vendor_sqlite_column_text(stmt, 0))
    local mod_id = ffi.string(ffi.C.vendor_sqlite_column_text(stmt, 1))

    if (not filter_scope or scope == filter_scope) and (not filter_mod or mod_id == filter_mod) then
      log.info:rule(scope .. ' | ' .. mod_id)
      utils.print_table(db:decode_blob(stmt, 2), log)
    end
  end

  ffi.C.vendor_sqlite_finalize(stmt)

  db:close()
end

function state.load_file(path)
  local db = sqlite.open(path, true) -- readonly = true

  if not db then
    state.sync_load(nil)
    return true
  end

  local loaded = utils.deep_copy(db_init_state)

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
  state.sync_load(loaded)

  state.inspect_db(path)

  return true
end

function state.save_file(path)
  local snapshot = state.sync_save()

  local db = sqlite.open(path, false)
  if not db then return end

  db:transaction(function()
    db:exec(SCHEMA_SQL)
    db:exec('DELETE FROM mod_state;')

    local stmt = ffi.C.vendor_sqlite_prepare(
      db.raw,
      'INSERT INTO mod_state (scope, mod_id, data) VALUES (?, ?, ?);'
    )
    if stmt == nil then return end

    local function put(scope, mod_id, data)
      if data == nil or type(data) ~= "table" then return end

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





-- ensures mod's state table structure is present
function state.ensure_mod_map_namespace(mod_id)
  if ck.map_id == -1 then return nil end
  state.db.maps[ck.map_id] = state.db.maps[ck.map_id] or {}

  local current_map_db = state.db.maps[ck.map_id]
  current_map_db[mod_id] = current_map_db[mod_id] or {}

  for _, key in ipairs(ck.registries.state_mod_namespace_keys) do
    current_map_db[mod_id][key] = current_map_db[mod_id][key] or {}
  end

  return state.db.maps[ck.map_id][mod_id]
end

function state.sync_load(loaded_db)
  state.db = loaded_db or {}

  state.db.global = state.db.global or utils.deep_copy(db_init_state.global)
  state.db.player = state.db.player or utils.deep_copy(db_init_state.player)
  state.db.proto_list = state.db.proto_list or utils.deep_copy(db_init_state.proto_list)
  state.db.maps = state.db.maps or utils.deep_copy(db_init_state.maps)
end

function state.sync_save()
  if ck.map_id == -1 then return state.db end

  -- print current mods header
  log.info:rule("mods list:")
  for _, mod_id in ipairs(ck.active_mods_list) do
    log.info:list(mod_id)
  end
  -- utils.print_table(ck.active_mods_list, log.info)

  -- current_map db
  local current_map = state.db.maps[ck.map_id]

  -- check active mods
  for _, mod_id in ipairs(ck.active_mods_list) do
    -- make sure mod structure is present
    local mod_namespace_db = state.ensure_mod_map_namespace(mod_id)

    -- check if any data for mod_namespace_db is present
    local mod_namespace_is_empty = true

    for _, key in ipairs(ck.registries.state_mod_namespace_keys) do
      local mod_entities = ck.registries[key][mod_id]

      if (next(mod_entities) == nil) then
        mod_namespace_db[key] = nil
      else
        mod_namespace_is_empty = false
      end
    end

    if (mod_namespace_is_empty) then
      log.debug("Mod [%s] has nothing to save on a map", mod_id, key)
      state.db.maps[ck.map_id][mod_id] = nil

      goto continue
    end

    -- timers
    -- `maps.id.mod_id.timers` e.g. maps.4.arroyo_expanded.timers
    -- clear state.db table and re-populate with relevant data
    mod_namespace_db.timers = {}
    for tag, timer in pairs(ck.registries.timers[mod_id]) do
      mod_namespace_db.timers[tag] = { created_at = timer.created_at, timer_type = timer.timer_type }
    end

    -- objects
    -- `maps.id.mod_id.objects` e.g. maps.4.arroyo_expanded.objects
    for _, object in pairs(ck.registries.objects[mod_id]) do
      local object_state = mod_namespace_db.objects[object.tag]
      if not object_state then
        mod_namespace_db.objects[object.tag] = {}

        object_state = mod_namespace_db.objects[object.tag]
      end

      if object.tile then object_state.tile = object:tile() end
      if object.hp then object_state.hp = object:hp() end
      if object.rotation then object_state.rotation = object:rotation() end
      if object.injuries then object_state.injuries = object:injuries() end

      object_state.id = object.id
      object_state.inventory = object:inventory_table()
    end

    ::continue::
  end

  -- clear out random encounter maps (unless it's current map)
  for map_id, _ in pairs(state.db.maps) do
    if map_id == ck.map_id then goto continue end

    if not ffi.C.ck_config_is_map_savable(map_id) then
      log.debug("GC: Removing 'saved=no' map[%d]", map_id)
      state.db.maps[map_id] = nil
    end

    ::continue::
  end

  log.info:rule('state.db table:')
  utils.print_table(state.db, log)

  return state.db
end

-- Backend calls this to receive registered prototypes
-- (items only)
function state.send_proto_list(out_address_ptr, out_size_ptr)
  local mod_table = state.db.proto_list

  local total_count = 0
  for mod_id, protos in pairs(mod_table) do
    total_count = total_count + #protos
  end

  if total_count == 0 then
    ffi.cast("int*", out_size_ptr)[0] = 0
    ffi.cast("void**", out_address_ptr)[0] = nil

    return
  end

  local protos_array = ffi.new("ItemProtoLuaView[?]", total_count)

  local current_index = 0
  for mod_id, protos in pairs(mod_table) do
    local mod_migrations = ck.registries.prototype_migrations[mod_id]

    for index = 1, #protos do
      local item = protos[index] -- state (lua)
      local proto = protos_array[current_index] -- in-mem array for c++

      proto.pid = item.id
      proto.mod_id = mod_id

      -- tag migrations
      local current_tag = item.tag
      if mod_migrations[current_tag] then
        log.info("[%s] Migrating tag in save: %s -> %s", mod_id, current_tag, mod_migrations[current_tag])
        current_tag = mod_migrations[current_tag]
      end
      proto.lua_tag = current_tag

      current_index = current_index + 1
    end
  end

  ffi.cast("int*", out_size_ptr)[0] = total_count
  ffi.cast("const ItemProtoLuaView**", out_address_ptr)[0] = protos_array

  return protos_array
end

-- Backend calls this to push registered prototypes
-- (items only)
function state.receive_proto_list(data_address, size)
  local protos = ffi.cast("ItemProtoLuaView*", data_address)

  state.db.proto_list = {}

  for index = 0, size - 1 do
    local proto = protos[index]

    local pid = proto.pid
    local lua_tag = ffi.string(proto.lua_tag)

    local mod_id = ffi.string(proto.mod_id)
    if not state.db.proto_list[mod_id] then
      state.db.proto_list[mod_id] = {}
    end

    table.insert(state.db.proto_list[mod_id], { id = pid, tag = lua_tag })

    log.debug("Index: %d, PID: %d, Tag: %s", index, pid, lua_tag)
  end
end

function state.get_stored_object_data(mod_id, map_id, tag)
  if not (state.db.maps[map_id] and state.db.maps[map_id][mod_id]) then
    return nil
  end

  return state.db.maps[map_id][mod_id]["objects"][tag]
end

function state.get_state_data(mod_id, map_id, tag)
  log.debug("mod_id: %s, map_id: %d, tag: %s", mod_id, map_id, tag)
  data = state.get_stored_object_data(mod_id, map_id, tag)

  if data then return data else return {} end
end

return state
