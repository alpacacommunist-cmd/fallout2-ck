-- mods/temple_of_trials/init.lua
local events    = require('ck.system.events')
local map       = require('ck.fallout2.map')
local assets    = require('ck.fallout2.assets')
local critters  = require('ck.fallout2.objects.critters')
local state     = require('ck.fallout2.state')
local behaviors = require('ck.fallout2.objects.critters.behaviors')
local locations = require('ck.fallout2.locations')
local player    = require('ck.fallout2.player')
local stats     = require('ck.fallout2.objects.critters.stats')
local items     = require('ck.fallout2.objects.items')

local outskirts = require('.outskirts')
local utils     = require('ck.system.utils')
local walls = require('ck.libs.walls')
--

map.register_borders(126, {left = 95, right = 113, top = 82, bottom = 110})
-- map.register_borders(72, {left = 85, right = 101, top = 112, bottom = 120})

events.on('onModReload', function()
  map.rendering_refresh()
end)

events.on('onGameLoaded', function()
  log.info(player.stats.strength)
  log.info(player.stats.intelligence)
  log.info(player.gender)
  log.info(player.level)

  log.info('small_guns: ' .. tostring(player.skills.small_guns))

  -- player.set_base_stat('perception', 8)
  -- player.set_base_stat('strength', 8)
  -- player.set_base_stat('endurance', 7)
end)

events.on('map_enter', function(map_id)
  if map_id ~= 4 then return end

  local ralph_prototype = critters.register_prototype(16777217, "ralph", {
    name = 'Ralph', description = 'Ralph The Wanderer', stats = { max_hp = 10, hp = 1 }
  })

  local ralph = critters.register('ralph_arroyo', { pid = ralph_prototype.pid, tile = 19905 })

  -- ralph:set_behavior(behaviors.wander, 3)
end)

events.on('map_enter', function(map_id)
  if map_id ~= 72 then return end

  local ralph_prototype = critters.register_prototype(16777217, "ralph", {
    name = 'Ralph', description = 'Ralph The Wanderer', stats = { max_hp = 10, hp = 1 }
  })

  local ralph = critters.register('ralph_arroyo', { pid = ralph_prototype.pid, tile = 25103 })

  if (ralph) then
    -- ralph:set_behavior(behaviors.wander, 3)
    ralph:give_item(items.PID_KNIFE, 1)
    ralph:give_item(items.PID_STIMPAK, 5)
  end

  local villager1 = critters.create("vill1", { pid = 16777219, tile = 25900, team = 0, script_index = 8 })

  if (map.elevation() == 1) then
    map.tools.objects.brush(19907, 2, 0.3, {33555377, 33555378, 33555379})
  end
end)

events.on('map_enter', function(map_id)
  if map_id ~= 126 then return end

  -- local db = require('ck.fallout2.db')
  --
  -- local proto = db.get_by_pid(16777221)
  -- if proto then
  --   log.info("proto name" .. proto.name)
  --   log.info("proto filename" .. proto.filename)
  --   log.info("description: " .. proto.description)
  --   log.info("SID: " .. proto.sid)
  -- end

  -- map.exit_grid.destroy_in_rect(21514, 22727, 24113, 24323);
  --
  -- map.exit_grid.spawn_in_line(22533, 24734, {
  --   map = 4, tile = 11683, elevation = 0, rotation = 1, style = 4
  -- },3 )

  -- local found_objects = map.find_at_tile(21101)
  -- local found_objects = map.find_by_pid(16777219)
  -- local klint_obj = found_objects[1]

  local klint_obj = map.find_at_tile(21101):first_by_pid(16777219)

  log.warning(klint_obj.pid)
  log.warning(klint_obj:is_critter())

  local klint = klint_obj:bind()
  log.info("name: %s", klint:get_name())
  log.info("strength: %d", klint.stats.strength)

  klint:enable_proc('push')

  klint:on('talk', function(self)
    self:float_message(string.format('Lua intercepted my script, Chosen One. My ID is: %d', self.id), 1)
    return true
  end)
  klint:on('push', function(self)
    self:float_message('denied', 1)
    return true
  end)
  klint:on('critter', function(self)
    return true
  end)

  -- klint:disable_proc('push')
  -- klint:restore()

  local asset = assets.resolve('scenery/tree10')

  map.batch.scenery(outskirts.mountain_scenery)
  map.batch.floor.tiles(outskirts.mountain_tiles)

  map.batch.clear(outskirts.remove_blockers)
  map.batch.blockers(outskirts.create_blockers)

  map.tools.render.floor.brush(19472, 2, 0.3, {"tiles/grass01", "tiles/grass02"},
    { type = "tile" })
  map.tools.objects.floor.brush(19472, 2, 0.3, {33555377, 33555378, 33555379})

  map.tools.render.floor.mask(17516, {
    "M MMM  MM  M",
    "  MM   MMM  ",
    "   mm  mm   ",
    "GGG      GG "
  }, {
    M = { assets = {"scenery/tree10"}, block = false },
    m = { assets = {"scenery/tree11"}, block = false },
    G = { assets = {"tiles/GRASS01"}, type = "tile" }
  })

  -- map.render.roof.tile(0x040005E5, 19487, 1)

  -- map.batch.roof.tiles(outskirts.church_roofs)
  -- map.batch.roof.tiles(outskirts.warehouse_roofs)

  -- walls
  utils.print_table(walls.vault, log)
  map.objects.floor.create(walls.vault.plain.tiles.W.ne, 21670)
  map.objects.floor.create(walls.vault.plain.tiles.W.ne, 21671)
  -- map.objects.floor.create(50331653, 21671)
  -- map.objects.floor.create(50331649, 21672)
  -- map.objects.floor.create(50331651, 21673)
  -- map.objects.floor.create(50331667, 21674)
  -- map.objects.floor.create(50331649, 21672)
  -- map.objects.floor.create(50331651, 21671)
  -- map.objects.floor.create(50331650, 21672)
  -- map.objects.floor.create(50331651, 21673)
  -- map.objects.floor.create(50331649, 21674)
  -- map.objects.floor.create(50331651, 21675)
  -- map.objects.floor.create(50331652, 21676)
  -- map.objects.floor.create(50331653, 21677)


  -- map.objects.floor.create(50331700, 21672)
  -- map.objects.floor.create(50331701, 21673)
  --
  -- map.objects.floor.create(33555377, 19094)
end)
