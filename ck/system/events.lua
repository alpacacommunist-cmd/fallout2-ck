-- ck/fallout2/events.lua
local ck  = require('ck')
local ffi = require('ffi')
local utils = require('ck.system.utils')

-- local vzone = require("jit.v")
-- vzone.start("jit_profile.log")

local proto = require('ck.fallout2.proto')
local state = require('ck.fallout2.state')
local timers = require('ck.fallout2.timers')
local rendering  = require('ck.fallout2.rendering')
local Object = require('ck.fallout2.classes.object')

local log = ck.log.new('events.lua')

local events = {}

events.last_map_update_ticks = 0
events.map_update_interval_ticks = 10

-- Safe exec for mod callbacks (with traceback)
local function safe_exec(callback, mod_id, event_name, index, ...)
  local ok, err = xpcall(callback, debug.traceback, ...)
  if not ok then
    log.error("Runtime error in mod '%s' on event '%s' (#%d):\n%s", mod_id, event_name, index, err)
  end
end

-- Executes mod callbacks. Mod might use multiple callbacks for single event
local function exec_mod_callbacks(mod_id, event_name, callbacks, ...)
  if not callbacks or #callbacks == 0 then return end

  for index = 1, #callbacks do
    safe_exec(callbacks[index], mod_id, event_name, index, ...)
  end
end

events.handlers = {
  map_enter = function(mod_id, event_name, callbacks, map_id)
    ck.map_id = map_id
    events.last_map_update_ticks = 0

    events.before_map_enter(mod_id, ck.map_id)
    exec_mod_callbacks(mod_id, event_name, callbacks, map_id)
    events.after_map_enter(mod_id, ck.map_id)
  end,

  time_advance = function(mod_id, event_name, callbacks, ...)
    exec_mod_callbacks(mod_id, event_name, callbacks, ...)
    events.after_time_advance(mod_id)
  end
}

function events.emit_for_mod(mod_id, event_name, ...)
  local callbacks = events.registry[mod_id][event_name]
  if not callbacks or utils.table_is_empty(callbacks) then return end

  -- check if event has custom logic defined in `events.handlers`
  local events_handler = events.handlers[event_name]

  -- set mod context
  ck.mods.set_context(mod_id)
  log.info:rule("Executing %s: %s", mod_id, event_name)

  -- exec events
  if events_handler then
    events_handler(mod_id, event_name, callbacks, ...)
  else
    exec_mod_callbacks(mod_id, event_name, callbacks, ...)
  end

  -- reset mod context
  ck.mods.set_previous_context()
end

-- global game events
-- e.g critter_killed, object_destroyed, skill_used etc
function events.critter_killed(victim_cdata, killer_cdata)
  local victim_object = victim_cdata and Object.wrap(victim_cdata)
  local killer_object = killer_cdata and Object.wrap(killer_cdata)

  for mod_name, mod_events in pairs(events.registry) do
    local callbacks = mod_events.critter_killed
    if not callbacks then goto continue end

    for index = 1, #callbacks do
      log.debug("global event 'critter_killed' for mod: %s", mod_name)

      local callback = callbacks[index]
      callback(victim_object, killer_object)
    end

    ::continue::
  end
end

local function resolve_object(cdata_obj)
  if cdata_obj == nil then return nil end

  local raw = ffi.cast("struct fallout_Object*", cdata_obj)
  local id = raw.id

  for _, mod_objects in pairs(ck.registries.objects) do
    if mod_objects[id] then return mod_objects[id] end
  end
  for _, mod_bound in pairs(ck.registries.bound_objects) do
    if mod_bound[id] then return mod_bound[id] end
  end

  return Object.wrap(raw)
end

-- Unpacks event-specific context fields from `fallout_Script` into clean arguments
-- before invoking user callbacks (so callbacks never hold onto transient Script pointers).
local proc_context_unpackers = {
  use_skill_on = function(script)
    return resolve_object(script.source), script.actionBeingUsed
  end,
  use_obj_on = function(script)
    return resolve_object(script.source), resolve_object(script.target)
  end,
  damage = function(script)
    return resolve_object(script.source), script.howMuch
  end,
  spatial = function(script)
    return resolve_object(script.source), script.sp.built_tile, script.sp.radius
  end,
}

-- Main entry point for engine script procedures (`scriptExecProc`).
-- Resolves the owning object (from mod registries or via lightweight FFI wrap),
-- unpacks proc-specific context from `cdata_script`, and dispatches through the object's handler chain.
function events.on_proc(cdata_script, proc_id, mod_id)
  if cdata_script == nil then return false end

  local script = ffi.cast("struct fallout_Script*", cdata_script)
  if script.owner == nil then return false end

  local event_name = ck.common.script_proc_names[proc_id]
  if not event_name then return false end

  -- Fast path if mod_id is known from registry, otherwise full resolve
  local target
  if mod_id then
    local id = script.owner.id

    target = ck.registries.objects[mod_id][id] or ck.registries.bound_objects[mod_id][id]
  end

  target = target or resolve_object(script.owner)
  if not target then return false end

  local unpacker = proc_context_unpackers[event_name]
  if unpacker then
    return target:_handle_event(event_name, unpacker(script)) or false
  end

  return target:_handle_event(event_name, script.fixedParam) or false
end

function events.clear_registries()
  -- Clears map context registries
  ck.registries.reset_map_context()
end

-- Runs every second (10 ticks)
-- interval is set in ck_dispatcher.cc
function events.on_map_update(ticks)
  local delta = ticks - events.last_map_update_ticks
  if (delta < events.map_update_interval_ticks) then
    return
  end

  events.last_map_update_ticks = ticks

  -- update live timers (timed events)
  for _, mod_id in ipairs (ck.active_mods_list) do
    local mod_event_timers = ck.registries.timer_categories.live[mod_id]
    timers.check_timers(mod_event_timers, timers.current_ticks(), mod_id)
  end

  -- handle map_update for lua objects
  for _, mod_id in ipairs(ck.active_mods_list) do
    for _, object in pairs(ck.registries.objects[mod_id]) do
      if not object._handle_map_update then
        goto continue
      end

      local success, err = pcall(object._handle_map_update, object, ticks)
      if not success then
        log.error("in 'map_update' for object " .. tostring(object.lua_id) .. ": " .. tostring(err))
      end

      ::continue::
    end
  end

  -- handle explicit subscriptions
  events.emit('map_update', ticks)
end

-- Updates state.db (inventory/hp/tile etc)
-- aka on_before_map_load. Called before map_enter
function events.map_exit()
  ck.map_enter_through_game_load = ffi.C.game_is_loading()

  if not ck.map_enter_through_game_load then
    state.sync_save()
  end

  ck.map_id = ffi.C.game_loading_map_id()

  events.clear_registries()
end

-- Runs before mod's map_enter callback
function events.before_map_enter(mod_id, map_id)
  state.ensure_mod_map_namespace(mod_id)

  ck.registries.bound_objects_by_id = {}
end

function events.after_map_enter(mod_id, map_id)
  -- map_enter timers are only executed on map transition
  if not ck.map_enter_through_game_load then
    local mod_event_timers = ck.registries.timer_categories.evented[mod_id]["map_enter"]
    timers.check_timers(mod_event_timers, timers.current_ticks(), mod_id)
  end
end

function events.after_time_advance(mod_id)
  local mod_event_timers = ck.registries.timer_categories.evented[mod_id]["time_advance"]
  timers.check_timers(mod_event_timers, timers.current_ticks(), mod_id)
end

function events.emit(event_name, ...)
  for mod_id, _ in pairs(events.registry) do
    events.emit_for_mod(mod_id, event_name, ...)
  end
end

----------
--- MOD SUBSCRIPTIONS
----------

-- available listeners
local available_listeners = {
  ['onGameStart'] = true,
  ['onEngineReady'] = true,
  ['onModReload'] = true,
  ['onDayPassed'] = true,
  ['onHourPassed'] = true,
  ['time_advance'] = true,
  ['onBeforeGameLoad'] = true,
  ['onGameLoaded'] = true,
  ['onDialogStart'] = true,
  ['skill_used'] = true,
  ['critter_killed'] = true,
  ['map_enter'] = true,
  ['map_update'] = true
}

-- callbacks table
-- { arroyo_expanded = { map_enter = { callback, callback .. }, time_advance = { callback } ... } }
events.registry = ck.registries.events

function events.register(mod_id, event_name, callback)
  if not available_listeners[event_name] then
    log.warn("[%s] Unknown event '%s'", mod_id, tostring(event_name))
    return false
  end

  events.registry[mod_id] = events.registry[mod_id] or {}
  events.registry[mod_id][event_name] = events.registry[mod_id][event_name] or {}

  table.insert(events.registry[mod_id][event_name], callback)
end

function events.on(event_name, callback)
  local mod_id = ck.mods.current()

  events.register(mod_id, event_name, callback)
end

return events
