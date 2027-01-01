-- mods/arroyo_expanded/init.lua
local ffi = require('ffi')
local ck = require('ck')

local utils = require('ck.system.utils')

local events      = require('ck.system.events')
local monitor     = require('ck.fallout2.monitor')
local map         = require('ck.fallout2.map')
local dialogs     = require('ck.fallout2.dialogs')
local critters    = require('ck.fallout2.objects.critters')
local player      = require('ck.fallout2.player')
local behaviors   = require('ck.fallout2.objects.critters.behaviors')
local items       = require('ck.fallout2.objects.items')
local quests      = require('ck.fallout2.quests')
local skills      = require('ck.fallout2.objects.critters.skills')
local knowledge   = require('ck.fallout2.knowledge')
local proto       = require("ck.fallout2.proto")
local assets      = require("ck.fallout2.assets")
local sfx         = require('ck.fallout2.sound_sfx')
local objects     = require('ck.fallout2.objects')
local timers      = require('ck.fallout2.timers')

local PID_RADSCORPION_TAIL = 92
local inv_fid    = assets.resolve("skilldex/scorpg.frm", 7)
local ground_fid = assets.resolve("scorpg_ground.frm", 0)

local flare_test = items.register_prototype(79, "flare", {
  name = "flare-flare",
  description = "test flare",
  price = 500
})
if (flare_test) then
  flare_test:on('use', function()
    log.info("hello world [from flare_test PID: %s]", flare_test.pid)
  end)
end

proto.rename("arroyo_expanded:golden_scorpion_tail", "golden_scorpion_tail")
local golden_tail = items.register_prototype(PID_RADSCORPION_TAIL, "golden_scorpion_tail", {
  name        = "Золотой хвост скорпиона",
  description = "Мутировавший хвост редкого золотого радскорпиона. Выглядит очень дорого.",
  price  = 600,
  weight = 3,

  inv_fid    = inv_fid,
  ground_fid = ground_fid,

  allowed_procs = { 'look_at', 'use' }
})

log.info("golden_tail PID: %s", tostring(golden_tail.pid))

golden_tail:on('use', function()
  log.info("hello world [from golden scorpion tail PID: %s]", golden_tail.pid)
end)
-- TODO: inventory.lua
:on('look_at', function(item_wrapped)
  sfx.play("geiger")
  local item = item_wrapped.raw

  local owner = item.owner
  if owner == nil then
    log.info("Tail is lying on the ground (tile: %d)", item.tile)
    return
  end

  local inv = owner.data.inventory
  local target_pid = item.pid
  local total_qty = 0

  for i = 0, inv.length - 1 do
    local slot = inv.items[i]
    if slot.item ~= nil and slot.item.pid == target_pid then
      total_qty = total_qty + slot.quantity
    end
  end

  log.info("Owner (PID %d) has %d of item PID %d (inventory slots: %d)",
    owner.pid, total_qty, target_pid, inv.length)
end)
:on('description', function(item)
  log.print("hey")
end)

events.on('onGameLoaded', function()
  log.info(player.stats.strength)
  log.info(player.stats.intelligence)
  log.info(player.gender)
  log.info(player.level)

  -- player.stats.intelligence = 10
  player.skills.small_guns = 0

  log.info('small_guns: %s', tostring(player.skills.small_guns))
  log.info('bonus_hth_damage (before): %s', tostring(player.perks.bonus_hth_damage))
  player.perks.bonus_hth_damage:add_rank()
  log.info('bonus_hth_damage (after): %s', tostring(player.perks.bonus_hth_damage))

  log.info('small_guns base: %s', tostring(player.skills.small_guns_base))
  log.info('small_guns total: %s', tostring(player.skills.small_guns))

  player.skills.small_guns = player.skills.small_guns_base + 35
  log.info('small_guns total (after): %s', tostring(player.skills.small_guns))
end)

events.on('onModReload', function()
  log.warning('reloaded!')
end)

events.on('skill_used', function(skill, success_count, skill_bonus)
  local skill_name = skills.ID_MAP[skill] or "unknown_skill"

  log.info('skill: %s (ID: %d)', skill_name, skill)
  log.info('success: %d', success_count)
  log.info('bonus: %d', skill_bonus)
end)

local KN_SCORPION_HARVEST = knowledge.register({
  id       = 1,
  name     = "Scorpion Harvesting",
  art      = "skilldex/scorpperk.frm",
  max_rank = 3,
  next_level = function(rank)
    return rank * 25
  end,
  ranks = {
    [1] = { desc = "You can cut off Radscorpion tails, but your cuts are messy and dangerous. Tails are heavy." },
    [2] = { desc = "Your cuts are clean. Tails now weigh 2 lbs instead of 7, and merchants value them more." },
    [3] = { desc = "Master Harvester. You extract pure venom glands alongside the tail, perfect for antidote crafting." }
  }
})

events.on('critter_killed', function(victim, killer)
  log.info("victim pid: " .. tostring(victim.pid))
  log.info("killer pid: " .. tostring(killer.pid))

  -- log.info("victim name: " .. victim:get_name())
  -- log.info("killer name: " .. killer:get_name())

  -- log.info("mod_id: " .. victim:get_mod_id())

  victim:give_item(golden_tail.pid, 1)
  victim:give_item(flare_test.pid, 1)
end)

events.on('map_enter', function(map_id)
  -- items.add(player.ptr(), flare_test.pid, 5)
  -- player.add_experience(155000)
  monitor.print("Map id: " .. tostring(map_id))
  monitor.print("Entered map!")

  if map_id ~= 4 then return end

  local gate_obj = map.find_at_tile(15663):first_by_pid(33554519)
  local gate = gate_obj:bind()
  gate:on_skill(ck.common.skills.repair, function(self, user)
    self:open({ force = true })
    user:give_xp(50, "за починку калитки")
    return true
  end)
  :on_skill('lockpick', function(self, user)
    self:float_message("Замок намертво заклинило — нужно чинить.", 1)
    return true
  end)
  :on_item(golden_tail.pid, function(self, user, used_item)
    self:float_message(string.format("%s приложил золотой хвост к калитке!", user:get_name()), 1)
    self:open({ force = true })
    return true
  end)

  local test_timer = timers.register(
    "test_timer", timers.timer_types.periodic, 50,
    function() monitor.print("__callback map_id: " .. tostring(map_id)) end,
    { "map_enter", "time_advance" }
  )

  timers.add_callback(test_timer, function() monitor.print("__callback2 map_id: " .. tostring(map_id)) end)

  knowledge.grant(KN_SCORPION_HARVEST)

  -- Alice --
  local alice_prototype = critters.register_prototype(16777255, "alice", {
    name = "Alice", description = "Geek-looking stranger", ai_packet = 'Merc Captain',
    stats = { strength = 8, endurance = 8, agility = 8, perception = 7, luck = 5, hp = 75, max_hp = 90 },
    skills = { small_guns = 200 },
    allowed_procs = { 'talk', 'push' }
  })
  :on('push', function(alice_instance)
    alice_instance:float_message('denied', 1)
    return true
  end)

  -- 16777351, 16777391, 16777349, 16777347, 16777345, 16777343, 16777341
  local alice = critters.register("alice_arroyo", { pid = alice_prototype.pid, tile = 19908, script_index = 8, team = 0 })
  log.error("alice.id at register: %d", alice.id)
  alice:set_stats({ strength = 28, endurance = 18, agility = 8, perception = 7, luck = 25, hp = 375, max_hp = 390 })
  alice:use_lua_script() -- removes script_index, assigns lua SID
  --
  -- alice:enable_proc('push')
  -- alice:enable_proc('talk')

  local alice_dialog = require('.dialogs').alice_nodes
  dialogs.register(alice.id, alice_dialog)

  if (alice:has_inventory()) then
    log.info("Alice inventory is managed through state")
  else
    log.info("Adding new items to Alice's inventory")

    alice:give_item(items.PID_KNIFE, 1)
    alice:give_item(items.PID_STIMPAK, 5)

    alice:give_item(405, 1)
    alice:give_item(34, 10)
    alice:give_item(379, 1)

    alice:equip_item(379)
    alice:equip_item(405)
  end

  alice:on('map_update', function(self) self:float_message('Здарова', 2) end)
  alice:set_behavior(behaviors.patrol, { 16912, 17724, 18706, 20924, 21516 }, 5)
  --

  alice:animate()
    :walk_to(20913)
    :run_to(21116)
    :play(16)
  :submit()

  log.info("Alice endurance: %d", alice.stats.endurance)
  log.info("Alice proto endurance: %d", alice.proto.stats.endurance)
  log.info("Alice hp: %d", alice:hp())
  log.info("Alice max hp: %d", alice:max_hp())
  log.info("Alice crit_chance: %d", alice.stats.critical_chance)
  log.info("Alice small_weapons: %d", alice.skills.small_guns)
  --! Alice --

  local villager1 = critters.create({ pid = 16777219, tile = 21119, team = 0, script_index = 8 })
  local villager2 = critters.create({ pid = 16777220, tile = 21716, team = 0, script_index = 8 })
  local villager3 = critters.create({ pid = 16777220, tile = 21717, team = 0 })

  log.info("villager1 gender: %d", villager1:gender())
  log.info("villager2 gender: %d", villager2:gender())

  -- villager1:on('talk', function(self) self:float_message('Че хочешь?', 1) end)
  villager1:set_behavior(behaviors.wander, 3)
  villager3:on('talk', function(self) self:float_message('Здарова, заебал', 4) end)
    :set_behavior(behaviors.wander, 12)
  villager3:enable_proc('talk')

  local game_time = require('ck.fallout2.game_time')
  -- critters.respawns.register("radscorpions", game_time.in_ticks.hours(1))
  --
  radscorpion1 = critters.create({ pid = 16777221, tile = 27916,  team = 2 })
  radscorpion2 = critters.create({ pid = 16777221, tile = 28513,  team = 2 })

  villager1:set_hp(1)
  --

  local female_trapper_prototype = critters.register_prototype(16777391, "female_trapper",
    { name = "Female Trapper", description = "F", ai_packet = 'Merc Captain' }
  )
  female_trapper_prototype
    :set_stats({ strength = 10, agility = 9, luck = 8})
    :set_skills({ unarmed = 100, small_guns = 85 })

  local trapper1 = critters.create("ftrapper1", { pid = female_trapper_prototype.pid, tile = 20909, script_index = 8, team = 0 })
  -- trapper1:add_damage_flag(ck.common.damage_flag_names.crip_leg_left)
  trapper1:animate():run_to(23914):submit()

  log.info("trapper1 unarmed: %d", trapper1.skills.unarmed)
  log.info("trapper1 pid: %d", trapper1.pid)

  alice:on('dialog_finished', function(self)
    log.debug("Dialogue finished with NPC ID: %d", self.id)

    if quests.get("erlang_refactoring") == quests.status.NOT_STARTED then
      quests.set("erlang_refactoring", quests.status.ACTIVE)

      log.info("Accepted quest!")
    end
  end)
end)
