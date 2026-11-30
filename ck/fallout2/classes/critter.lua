local ffi   = require('ffi')
local ck    = require('ck')
local utils = require('ck.system.utils')
-- TODO: move to animations.lua
local bit = require('bit')

local ANIMATION_REQUEST = {
  NONE          = 0x00,
  UNRESERVED    = 0x01,
  RESERVED      = 0x02,
  NO_STAND      = 0x04,
  PING          = 0x100,
  INSIGNIFICANT = 0x200,
}

local log   = ck.log.new('classes/critter.lua')

local dialogs   = require('ck.fallout2.dialogs')
local monitor   = require('ck.fallout2.monitor')
local behaviors = require('ck.fallout2.objects.critters.behaviors')
local stats     = require('ck.fallout2.objects.critters.stats')
local skills    = require('ck.fallout2.objects.critters.skills')

local Object = require("ck.fallout2.classes.object")

local Critter = {}
Critter.__index = Critter

setmetatable(Critter, { __index = Object })

function Critter.wrap(fallout_Object)
  local self = Object.wrap(fallout_Object)
  setmetatable(self, Critter)

  self.stats = stats.create_proxy(function(stat_id)
    local base  = ffi.C.ck_critter_get_base_stat(self.raw, stat_id)
    local bonus = ffi.C.ck_critter_get_bonus_stat(self.raw, stat_id)
    return base + bonus
  end)

  self.skills = skills.create_proxy(function(skill_id)
    return ffi.C.ck_critter_get_skill(self.raw, skill_id)
  end)

  return self
end

function Critter.new(fallout_Object, config)
  local self = Object.new(fallout_Object)
  setmetatable(self, Critter)

  self.in_combat       = false
  self.active_behavior = nil

  -- behaviors
  self._next_behavior_tick = 0
  self._behavior_interval  = 20

  -- stats/skills (critterGetStat, critterGetSkill proxies)
  self.stats = stats.create_proxy(function(stat_id)
    local base  = ffi.C.ck_critter_get_base_stat(self.raw, stat_id)
    local bonus = ffi.C.ck_critter_get_bonus_stat(self.raw, stat_id)

    return base + bonus
  end)

  self.skills = skills.create_proxy(function(skill_id)
    return ffi.C.ck_critter_get_skill(self.raw, skill_id)
  end)

  return self
end

-- TODO: supposed to set bonus stats
function Critter:set_stats(stats_table)
  if stats_table == nil or utils.table_is_empty(stats_table) then return nil end

  stats.assign(self.raw, stats_table)
end

function Critter:set_skills(skills_table)
  if skills == nil or utils.table_is_empty(skills_table) then return nil end

  for skill_id, skill_value in pairs(skills_table) do
    ffi.C.ck_critter_set_skill(self.raw, skills.MAP[skill_id], skill_value)
  end
end

function Critter:gender() return ffi.C.ck_critter_get_gender(self.raw) end
function Critter:hp()     return ffi.C.ck_critter_get_hp(self.raw) end
function Critter:max_hp() return ffi.C.ck_critter_get_max_hp(self.raw) end
function Critter:set_hp(hp) return ffi.C.ck_critter_set_current_hp(self.raw, hp) end

function Critter:set_behavior(behavior_fn, ...)
  if type(behavior_fn) ~= "function" then
    log.error("is not a function: " .. tostring(behavior_fn))
  else
    -- disable default fallout2-ce map update procs
    -- and switch to lua map updates (doesn't require SID, dispatched directly)
    if not self:has_lua_script_index() then
      log.warning("disabling engine MAP_UPDATE for critter: %s (%d) (switching to lua map_update)", self.tag, self.id)
      ffi.C.ck_script_disable_map_updates_for_object(self.raw)
    end

    self:clear_animations()
    self.active_behavior = behavior_fn(...)
  end

  return self
end

function Critter:is_busy()
  return ffi.C.ck_critter_is_busy(self.raw)
end

function Critter:clear_animations()
  ffi.C.ck_critter_anim_clear(self.raw)
  return self
end

function Critter:take_out_weapon()
  ffi.C.ck_anim_begin(self.raw, 0)
  ffi.C.ck_take_out_weapon(self.raw)
  ffi.C.ck_anim_end()
end

-- TODO: move to animations.lua
function Critter:animate(request_options)
  local steps = {}
  local critter = self
  local default_opts = self.active_behavior and ANIMATION_REQUEST.INSIGNIFICANT or ANIMATION_REQUEST.NONE
  local opts = request_options or 0

  local builder = {}

  function builder:insignificant()
    opts = bit.bor(opts, ANIMATION_REQUEST.INSIGNIFICANT)
    return self
  end

  function builder:no_stand()
    opts = bit.bor(opts, ANIMATION_REQUEST.NO_STAND)
    return self
  end

  function builder:reserved()
    opts = bit.bor(opts, ANIMATION_REQUEST.RESERVED)
    return self
  end

  -- delay: nil / -1 = wait prev step, 0 = parallel, >0 = delay (ticks)
  function builder:walk_to(target_tile, elevation, delay)
    table.insert(steps, {
      type = "walk",
      tile = target_tile,
      elev = elevation or critter.elevation or 0,
      delay = delay or -1
    })
    return self
  end

  function builder:run_to(target_tile, elevation, delay)
    table.insert(steps, {
      type = "run",
      tile = target_tile,
      elev = elevation or critter.elevation or 0,
      delay = delay or -1
    })
    return self
  end

  function builder:face_to(target_tile)
    table.insert(steps, {
      type = "face",
      tile = target_tile
    })
    return self
  end

  function builder:play(anim_id, delay)
    table.insert(steps, { type = "anim", id = anim_id, delay = delay or -1 })
    return self
  end

  function builder:submit()
    if #steps == 0 then return true end
    if ffi.C.ck_anim_begin(critter.raw, opts) ~= 0 then return false end

    for _, step in ipairs(steps) do
      local rc = -1
      if step.type == "walk" then
        rc = ffi.C.ck_critter_anim_move_to(critter.raw, step.tile, step.elev, step.delay)
      elseif step.type == "run" then
        rc = ffi.C.ck_critter_anim_run_to(critter.raw, step.tile, step.elev, step.delay)
      elseif step.type == "face" then
        rc = ffi.C.ck_critter_anim_face_to(critter.raw, step.tile)
      elseif step.type == "anim" then
        rc = ffi.C.ck_critter_anim_play(critter.raw, step.id, step.delay)
      end

      if rc ~= 0 then return false end
    end

    return ffi.C.ck_anim_end() == 0
  end

  return builder
end

Critter.class_default_handlers = {
  combat = function(self, fixed_param)
    log.info(string.format("combat npc: %d, fixed_param: %d", self.id, fixed_param))

    return false
  end,

  talk = function(self, fixed_param)
    if not dialogs.is_registered(self.id) then return end

    -- block
    dialogs.start(self.id)
    -- release

    self:clear_animations()
    function mod_dialog_callback()
      self:emit('dialog_finished')
    end

    ck.common.exec_with_mod_context(self.mod_id, mod_dialog_callback)

    return true
  end,

  push = function(self, fixed_param)
    return false
  end
}

-- allows both number/string
function Critter:enable_proc(proc_id)
  -- resolve proc
  local proc = ck.common.script_proc_id_normalized(proc_id)

  if (not proc) then
    log.warning("unknown proc_id: %s", tostring(proc_id))
    return false
  end

  log.info("enabling proc: " .. tostring(proc_id) .. " for critter: " .. self.tag)
  ffi.C.ck_script_enable_proc_for_object(self.raw, proc)

  return self
end

-- function Critter:_handle_proc(proc_id, fixed_param)
--   local event_name = ck.common.script_proc_names[proc_id]
--   if not event_name then return false end
--
--   -- check if proc is handled in Object
--   local result = Object._handle_proc(self, proc_id, fixed_param)
--   if result ~= nil then return result end
--
--   -- defaults
--   local default_handler = proc_handlers[event_name]
--   if default_handler then
--     local result = default_handler(self, fixed_param)
--     if result ~= nil then return result end
--   end
--
--   return nil
-- end

function Critter:_handle_map_update(current_ticks)
  if ffi.C.ck_in_combat() then return end

  -- 1: handle object's on:('map_update')
  if self.handlers['map_update'] then self.handlers['map_update'](self) end

  -- 2: if called but busy - return
  if self:is_busy() then return end

  -- 4: exec behavior!
  if self.active_behavior and current_ticks >= self._next_behavior_tick then
    self._next_behavior_tick = current_ticks + self._behavior_interval

    self.active_behavior(self, current_ticks)
  end
end

return Critter

