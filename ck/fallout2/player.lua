local ck = require('ck')
local ffi = require('ffi')
local monitor = require('ck.fallout2.monitor')

local stats  = require("ck.fallout2.objects.critters.stats")
local skills = require('ck.fallout2.objects.critters.skills')
local perks  = require('ck.fallout2.objects.critters.perks')

-- stats
local stats_proxy  = stats.create_proxy(ffi.C.player_stat, ffi.C.player_set_base_stat)
local pc_stats_proxy = stats.create_pc_proxy(ffi.C.player_pc_stat)
-- skills
local skills_proxy = skills.create_proxy(
    ffi.C.player_skill,           -- read_total
    ffi.C.player_set_skill,       -- write_total
    ffi.C.player_get_skill_base   -- read_base
)
-- perks
local perks_proxy  = perks.create_proxy(ffi.C.player_perk, ffi.C.player_perk_add_rank)

local player = {
  id = nil,
  stats   = stats_proxy,
  stat    = ffi.C.player_stat,
  pc_stat = ffi.C.player_pc_stat,

  skills    = skills_proxy,
  skill     = ffi.C.player_skill,

  perks = perks_proxy,
  perk  = ffi.C.player_perk
}

setmetatable(player, {
  __index = function(_, key)
    if key == "gender" then
      return player.stat(stats.MAP.gender) == 0 and "male" or "female"
    elseif key == "level" then
      return pc_stats_proxy.level
    elseif key == "hp" then
      return stats_proxy.hp
    elseif key == "max_hp" then
      return stats_proxy.max_hp
    end
    return nil
  end
})

--- Adds experience points to the player and prints a formatted message to the monitor.
---@param xp number
---@param reason_or_opts? string|{ reason?: string, silent?: boolean }
function player.add_experience(xp, reason_or_opts)
  if type(xp) ~= "number" or xp <= 0 then return end

  local reason = nil
  local silent = false

  if type(reason_or_opts) == "string" then
    reason = reason_or_opts
  elseif type(reason_or_opts) == "table" then
    reason = reason_or_opts.reason
    silent = reason_or_opts.silent == true
  end

  if not silent then
    local base_label = ck.translations.misc.experience_received

    local message
    if reason and reason ~= "" then
      message = string.format("%s (%s): %d", base_label, reason, xp)
    else
      message = string.format("%s: %d", base_label, xp)
    end

    monitor.print(message)
  end

  return ffi.C.player_give_experience(xp)
end

function player.pid()
  return ffi.C.player_get_pid()
end

function player.ptr()
  return ffi.C.player_get_ptr()
end

function player.add_skill(skill, value)
  if not skills.ID_MAP[skill] then return end
  ffi.C.player_add_skill(skill, value)
end

function player.set_skill(skill, value)
  if not skills.MAP[skill] then return end
  ffi.C.player_set_skill(skills.MAP[skill], value)
end

function player.set_base_stat(stat, value)
  if not stats.MAP[stat] then return end
  ffi.C.player_set_base_stat(stats.MAP[stat], value)
end

function player.add_perk_rank(perk)
  if not perks.MAP[perk] then return end
  ffi.C.player_perk_add_rank(perks.MAP[perk])
end

return player
