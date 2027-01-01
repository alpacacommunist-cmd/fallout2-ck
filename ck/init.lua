local ffi = require('ffi')
local bit = require('bit')

--
-- GOTO sections: COMMON, REGISTRIES, PUBLIC
--
--
local ck = {
  -- quick ref data table
  active_mods = {},
  -- flat list of loaded mods
  active_mods_list = {},
  -- mods sorted by type
  active_mods_by_type = {},
  -- lua preload key for mod libs
  libs_preload_key = 'ck.libs.',
  -- list of loaded lib mods
  loaded_libs = {},

  -- default language (is set to language from fallout2.cfg on init)
  language = 'english',
  log = require('ck.system.log'),

  mods = {},
  common = {}
}

local log = ck.log.new('ck/init.lua')

-- #region COMMON {{{
local common = ck.common

function common.unpack_flags(raw, flag_map)
  local res = { raw = raw }

  for name, mask in pairs(flag_map) do
    if mask == 0 then
      res[name] = (raw == 0)
    else
      res[name] = (bit.band(raw, mask) == mask)
    end
  end

  return res
end

function common.readonly_table(t)
  return setmetatable({}, {
    __index = t,
    __newindex = function(_, k, v)
      error(string.format("Attempt to modify read-only constant '%s'", tostring(k)), 2)
    end,
    __metatable = false,
  })
end

common.rotation_names = {
  [-1] = "invalid",
  [0]  = "ne",
  [1]  = "e",
  [2]  = "se",
  [3]  = "sw",
  [4]  = "w",
  [5]  = "nw",
}

common.rotations = {
  invalid = -1,
  ne = 0,
  e = 1,
  se = 2,
  sw = 3,
  w = 4,
  nw = 5,
  count = 6,
  first = 0,
  last= 5
}

function common.rotation_is_valid(rotation)
  return type(rotation) == "number" and rotation >= common.rotation_names.first and rotation < common.rotation_names.count
end

-- damage flags
common.damage_flag_names = {
  none            = 0x00,
  knocked_out     = 0x01,
  knocked_down    = 0x02,
  crip_leg_left   = 0x04,
  crip_leg_right  = 0x08,
  crip_arm_left   = 0x10,
  crip_arm_right  = 0x20,
  blind           = 0x40,
  dead            = 0x80,
  hit             = 0x100,
  critical        = 0x200,
  on_fire         = 0x400,
  bypass          = 0x800,
  explode         = 0x1000,
  destroy         = 0x2000,
  drop            = 0x4000,
  lose_turn       = 0x8000,
  hit_self        = 0x10000,
  lose_ammo       = 0x20000,
  dud             = 0x40000,
  hurt_self       = 0x80000,
  random_hit      = 0x100000,
  crip_random     = 0x200000,
  backwash        = 0x400000,
  perform_reverse = 0x800000,
  knockout_woken  = 0x40000000,

  crip_leg_any    = 0x0C, -- crip_leg_left | crip_leg_right
  crip_arm_any    = 0x30, -- crip_arm_left | crip_arm_right
  crip            = 0x7C  -- crip_leg_any | crip_arm_any | blind
}

common.damage_flags = {}
for name, flag in pairs(common.damage_flag_names) do
  common.damage_flags[flag] = name
end

-- combat states
common.combat_state_names = {
  out_combat     = 0x00,
  in_combat      = 0x01,
  player_turn    = 0x02,
  exit_requested = 0x08,
}

common.combat_states = {}
for name, flag in pairs(common.combat_state_names) do
  common.combat_states[flag] = name
end

-- object_type id -> name table
common.object_type_names = {
  [0] = 'item',
  [1] = 'critter',
  [2] = 'scenery',
  [3] = 'wall',
  [4] = 'tile',
  [5] = 'misc',
  [6] = 'interface',
  [7] = 'inventory',
  [8] = 'head',
  [9] = 'background'
}

-- object_type name -> id table
common.object_types = {}
for id, name in pairs(common.object_type_names) do
  common.object_types[name] = id
end

function common.object_type_by_pid(pid)
  return ffi.C.ck_ids_object_type_by_pid(pid)
end

function common.object_type_string(object_type)
  return common.object_types_names[object_type] or "unknown"
end

function common.object_type_string_by_pid(pid)
  local type_id = ffi.C.ck_ids_object_type_by_pid(pid)

  return common.object_type_names[type_id] or "unknown"
end

-- script_procs id -> name table
common.script_proc_names = {
  [0] = "no_proc",
  [1] = "start",
  [2] = "spatial",
  [3] = "description",
  [4] = "pickup",
  [5] = "drop",
  [6] = "use",
  [7] = "use_obj_on",
  [8] = "use_skill_on",
  [9] = "use_ad_on", [10] = "use_disad_on", -- ?
  [11] = "talk",
  [12] = "critter",
  [13] = "combat",
  [14] = "damage",
  [15] = "map_enter",
  [16] = "map_exit",
  [17] = "create",
  [18] = "destroy",
  [19] = "barter_init",
  [20] = "barter",
  [21] = "look_at",
  [22] = "timed",
  [23] = "map_update",
  [24] = "push",
  [25] = "is_dropping",
  [26] = "combat_is_starting",
  [27] = "combat_is_over",
}

-- script_procs name -> id table
common.script_procs = {}
for id, name in pairs(common.script_proc_names) do
  common.script_procs[name] = id
end

-- checks whether int/string id is valid (returns int value)
common.script_proc_id_normalized = function(proc_id)
  if type(proc_id) == "number" then
    if (ck.common.script_proc_names[proc_id] ~= nil) then
      return proc_id
    end
  end

  if (type(proc_id) == "string") then
    local proc = ck.common.script_procs[proc_id]
    if proc then return proc end
  end

  return nil
end

-- skills
-- name -> id
common.skill_names = {}
-- id -> name
common.skills = {}

local callback = ffi.cast("void (*)(const char*, int)", function(lua_name_ptr, value)
  if (lua_name_ptr == nil) then return end
  local name = ffi.string(lua_name_ptr)

  common.skills[name] = value
  common.skill_names[value] = name
end)

function ck._init_skills_metadata()
  ffi.C.ck_get_skills_metadata(callback)
  callback:free()
end

-- null object
local null_object
local null_object_mt = {
  __index = function(self, key)
    if key == "id" or key == "pid" then
      return nil
    end

    return null_object
  end,

  __call = function(tbl, ...)
    return null_object
  end,

  __newindex = function(tbl, key, value)
  end,

  __tostring = function(self)
    return "[Null Object: object creation failed]"
  end
}

null_object = setmetatable({}, null_object_mt)
function common.null_object()
  return null_object
end

function common.in_combat()
  return ffi.C.game_in_combat()
end

function common.combat_state()
  return common.unpack_flags(ffi.C.game_combat_state(), common.combat_state_names)
end
-- endregion }}}

-- region MODS {{{
local mods = ck.mods

mods._previous_context = nil
mods._current_context = nil

-- current_mod_id (nullptr or string)
-- is set in mods.cc
function mods.current()
  return mods._current_context
end

function mods.set_context(mod_id)
  mods._previous_context = mods._current_context
  mods._current_context = mod_id

  ffi.C.system_set_mod_context(mod_id)
end

function mods.set_previous_context()
  mods.set_context(mods._previous_mod_context)
end

-- sets mod context and executes callbacks
function mods.exec_with_context(mod_id, callbacks)
  -- save previous context
  mods.set_context(mod_id)

  if callbacks == nil then
    callbacks = {}
  elseif type(callbacks) == "function" then
    callbacks = { callbacks }
  end

  local all_success = true

  for _, callback in ipairs(callbacks) do
    local success, result = xpcall(callback, debug.traceback)

    if not success then
      log.error("Error in mod [%s]!\nError: %s", mod_id, result)
      all_success = false
      break
    end
  end

  mods.set_previous_context()

  return all_success
end

-- mods.game_time_extender.init -> ../mods/game_time_extender/init.lua
function mods.key_to_path(key)
  return "../" .. key:gsub("%.", "/") .. ".lua"
end

function mods.directory(mod_id)
  return string.format("../mods/%s/", mod_id)
end

function mods.preload_key(mod_id)
  return ck.libs_preload_key .. mod_id
end
-- #endregion }}}

-- #region REGISTRIES {{{
ck.registries = {
  --🎮📦
  -- Common
  default_mod_type = "gameplay",
  mod_types = { "gameplay", "library" },
  mod_load_sequence_by_type = { "library", "gameplay" },

  -- global tables (no mod namespace)
  -- flat list { pid -> proto } (all mods)
  prototypes_by_pid = {},
  -- flat list { id -> object } (all mods)
  bound_objects_by_id = {},

  -- state.lua
  -- state.db.maps[map_id][mod_id] structure (keys flat list)
  state_mod_namespace_keys = { "objects", "timers" },
  -- quick ref table
  state_mod_namespace_keys_lookup = {},

  -- ck/system/events.lua 📞
  events = {},

  -- ck/fallout2/assets.lua 🌲
  assets = {},

  -- ck/fallout2/objects/init.lua
  objects = {},

  bound_objects = {},

  -- ck/fallout2/dialogs.lua 💬
  dialogs = {},

  -- ck/fallout2/proto/init.lua 🧬
  prototypes = {},
  prototype_tags = {},
  prototype_migrations = {},

  -- ck/fallout2/timers.lua ⏱️
  timers = {},
  timer_categories = { live = {}, evented = {} },

  -- ck/fallout2/critters.lua 🦂
  critter_spawn_counters = {},
  critter_active_tags = {},
  critter_respawns = {}
}

-- populate quick ref (lookup) tables
for _, key in ipairs(ck.registries.state_mod_namespace_keys) do
  ck.registries.state_mod_namespace_keys_lookup[key] = true
end

function ck.registries.init_mod(mod_id)
  -- 📞
  ck.registries.events[mod_id] = {}
  -- 🌲
  ck.registries.assets[mod_id] = {}
  ck.registries.objects[mod_id] = {}
  ck.registries.bound_objects[mod_id] = {}
  -- ck/fallout2/dialogs.lua 💬
  ck.registries.dialogs[mod_id] = {}
  -- ck/fallout2/proto/init.lua 🧬
  ck.registries.prototypes[mod_id] = { items = {}, critters = {} }
  ck.registries.prototype_tags[mod_id] = { items = {}, critters = {} }
  ck.registries.prototype_migrations[mod_id] = {}
  -- ck/fallout2/timers.lua ⏱️
  ck.registries.timers[mod_id]  = {}
  ck.registries.timer_categories.live[mod_id] = {}
  ck.registries.timer_categories.evented[mod_id] = {}
  -- ck/fallout2/critters.lua 🦂
  ck.registries.critter_spawn_counters[mod_id] = 0
  ck.registries.critter_respawns[mod_id] = {}
  ck.registries.critter_active_tags[mod_id] = {}
end

function ck.registries.clear_mod(mod_id)
  -- 📞
  ck.registries.events[mod_id] = nil
  -- 🌲
  ck.registries.assets[mod_id] = nil
  ck.registries.objects[mod_id] = nil
  ck.registries.bound_objects[mod_id] = nil
  -- 💬
  ck.registries.dialogs[mod_id] = nil
  -- 🧬
  ck.registries.prototypes[mod_id] = nil
  ck.registries.prototype_tags[mod_id] = nil
  ck.registries.prototype_migrations[mod_id] = nil
  -- ⏱️
  ck.registries.timers[mod_id]  = nil
  ck.registries.timer_categories.live[mod_id] = nil
  ck.registries.timer_categories.evented[mod_id] = nil
  -- 🦂
  ck.registries.critter_spawn_counters[mod_id] = nil
  ck.registries.critter_respawns[mod_id] = nil
  ck.registries.critter_active_tags[mod_id] = nil
end

function ck.registries.reset_map_context()
  for _, mod_id in ipairs(ck.active_mods_list) do
    ck.registries.objects[mod_id] = {}
    ck.registries.bound_objects[mod_id] = {}
    -- 💬
    ck.registries.dialogs[mod_id] = {}
    -- ⏱️
    ck.registries.timers[mod_id] = {}
    ck.registries.timer_categories.live[mod_id] = {}
    ck.registries.timer_categories.evented[mod_id] = {}
    -- 🧬
    ck.registries.prototypes[mod_id].critters = {}
    ck.registries.prototype_tags[mod_id].critters = {}
    -- 🦂
    ck.registries.critter_spawn_counters[mod_id] = 0
    ck.registries.critter_respawns[mod_id] = {}
    ck.registries.critter_active_tags[mod_id] = {}
  end
end
-- #endregion }}}

-- #region PUBLIC {{{
-- Mod gets this when requiring('ck')
ck.public = {
  language = ck.language,
  common = ck.common.readonly_table(ck.common)
}
-- #endregion }}}

return ck
