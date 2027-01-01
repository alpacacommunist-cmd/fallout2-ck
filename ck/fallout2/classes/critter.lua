local ffi = require('ffi')
local ck = require('ck')
local utils = require('ck.system.utils')
local bit = require('bit')

local log = ck.log.new('classes/critter.lua')

local dialogs = require('ck.fallout2.dialogs')
local behaviors = require('ck.fallout2.objects.critters.behaviors')
local stats = require('ck.fallout2.objects.critters.stats')
local skills = require('ck.fallout2.objects.critters.skills')
local animations = require('ck.fallout2.animations')
local player = require('ck.fallout2.player')

local Object = require("ck.fallout2.classes.object")

local Critter = {}
Critter.__index = Critter

setmetatable(Critter, { __index = Object })

-- Upgrades a base Object wrapper into a Critter instance and attaches stat/skill proxies
function Critter._promote(object)
  setmetatable(object, Critter)

  object.stats = stats.create_proxy(function(stat_id)
    -- return ffi.C.ck_critter_get_stat(object.raw, stat_id)
    local base  = ffi.C.ck_critter_get_base_stat(object.raw, stat_id)
    local bonus = ffi.C.ck_critter_get_bonus_stat(object.raw, stat_id)
    return base + bonus
  end)

  object.skills = skills.create_proxy(function(skill_id)
    return ffi.C.ck_critter_get_skill(object.raw, skill_id)
  end)

  return object
end

function Critter.wrap(fallout_Object)
  local base = Object._wrap_base(fallout_Object)
  if not base then return nil end

  return Critter._promote(base)
end

function Critter.new(fallout_Object, config)
  -- Object.new delegates to Object.wrap, which automatically promotes this instance to Critter
  local self = Object.new(fallout_Object)

  self.in_combat       = false
  self.active_behavior = nil

  -- AI behavior scheduling state
  self._next_behavior_tick = 0
  self._behavior_interval  = 20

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

function Critter:get_team()
  return self.raw.data.critter.combat.team
end

function Critter:set_team(team_id)
  self.raw.data.critter.combat.team = team_id
  return self
end

function Critter:ai_packet()
  return self.raw.data.critter.combat.aiPacket
end

function Critter:set_ai_packet(packet_id)
  self.raw.data.critter.combat.aiPacket = packet_id
  return self
end

function Critter:ap()
  return self.raw.data.critter.combat.ap
end

function Critter:set_ap(ap)
  self.raw.data.critter.combat.ap = math.max(0, ap)
  return self
end

function Critter:get_last_attacker()
  local attacker_ptr = self.raw.data.critter.combat.whoHitMe
  if attacker_ptr == nil then return nil end

  return Critter.wrap(attacker_ptr)
end

function Critter:is_knocked_out()
  return bit.band(self.raw.data.critter.combat.results, 0x01) ~= 0
end

function Critter:damage_flags()
  return tonumber(self.raw.data.critter.combat.results)
end

function Critter:set_damage_flags(flags)
  self.raw.data.critter.combat.results = flags
  return self
end

function Critter:has_damage_flag(flag)
  return bit.band(self:get_damage_flags(), flag) ~= 0
end

function Critter:add_damage_flag(flag)
  self.raw.data.critter.combat.results = bit.bor(self:damage_flags(), flag)
  return self
end

function Critter:is_crippled()
  return self:has_damage_flag(ck.common.damage_flag_names.crip)
end

function Critter:injuries()
  local _injuries = bit.bor(
    ck.common.damage_flag_names.crip,
    ck.common.damage_flag_names.knocked_out,
    ck.common.damage_flag_names.knocked_down
  )

  local flags = bit.band(self:damage_flags(), _injuries)
  return flags ~= 0 and flags or nil
end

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
  return animations.is_busy(self)
end

function Critter:clear_animations()
  animations.clear(self)
  return self
end

function Critter:take_out_weapon()
  ffi.C.ck_take_out_weapon(self.raw)
  return self
end

function Critter:animate(request_options)
  return animations.animate(request_options, self)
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

    ck.mods.exec_with_context(self.mod_id, mod_dialog_callback)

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

  log.info("enabling proc: " .. tostring(proc_id) .. " for critter: " .. self.id)
  ffi.C.ck_script_enable_proc_for_object(self.raw, proc)

  return self
end

function Critter:disable_proc(proc_id)
  -- resolve proc
  local proc = ck.common.script_proc_id_normalized(proc_id)

  if (not proc) then
    log.warning("unknown proc_id: %s", tostring(proc_id))
    return false
  end

  log.info("disabling proc: " .. tostring(proc_id) .. " for critter: " .. self.id)
  ffi.C.ck_script_disable_proc_for_object(self.raw, proc)

  return self
end

function Critter:_handle_map_update(current_ticks)
  if ck.common.in_combat() then return end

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

local HAND_LEFT  = 0
local HAND_RIGHT = 1

-- Equips an item from inventory (accepts numeric PID, wrapped Object, or raw cdata pointer).
-- For armor, `hand` is ignored by the engine and the armor slot is used automatically.
-- For weapons/items, `hand` defaults to right hand ('right' or 1; pass 'left' or 0 for left hand).
function Critter:equip_item(item_ref, hand)
  local raw_item = nil

  if type(item_ref) == "number" then
    local found = self:find_item(item_ref)
    raw_item = found or nil
  elseif type(item_ref) == "table" and item_ref then
    raw_item = item_ref
  elseif type(item_ref) == "cdata" then
    raw_item = item_ref
  end

  if raw_item == nil then
    log.warning("Critter:equip_item failed: item not found (%s)", tostring(item_ref))
    return false
  end

  local hand_id = (hand == "left" or hand == HAND_LEFT) and HAND_LEFT or HAND_RIGHT

  return ffi.C.ck_inventory_equip(self.raw, raw_item, hand_id)
end

-- Player
function Critter:is_player()
  return player.pid() == self.raw.pid
end

function Critter:give_xp(xp, reason_or_opts)
  if self:is_player() then
    return player.add_experience(xp, reason_or_opts)
  end
end

-- Register Critter promoter with base Object factory
Object.register_type('critter', Critter._promote)

return Critter

