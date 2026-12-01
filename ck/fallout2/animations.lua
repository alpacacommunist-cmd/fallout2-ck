local ck = require('ck')
local ffi = require('ffi')
local bit = require('bit')

local animations = {}

animations.animation_request = {
  NONE          = 0x00,
  UNRESERVED    = 0x01,
  RESERVED      = 0x02,
  NO_STAND      = 0x04,
  PING          = 0x100,
  INSIGNIFICANT = 0x200,
}

function animations.animate(request_options, object)
  local steps = {}
  local critter = object
  local default_opts = critter.active_behavior and animations.animation_request.INSIGNIFICANT or animations.animation_request.NONE
  local opts = request_options or 0

  local builder = {}

  function builder:insignificant()
    opts = bit.bor(opts, animation_request.INSIGNIFICANT)
    return self
  end

  function builder:no_stand()
    opts = bit.bor(opts, animation_request.NO_STAND)
    return self
  end

  function builder:reserved()
    opts = bit.bor(opts, animation_request.RESERVED)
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

function animations.clear(object)
  return ffi.C.ck_critter_anim_clear(object)
end

function animations.is_busy(object)
  return ffi.C.ck_critter_is_busy(object)
end

return animations
