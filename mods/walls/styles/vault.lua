-- lib/wall_utils/styles/vault.lua
local base = {
  corners = {
    top    = 50331667, -- vcn4000
    bottom = 50331668, -- vcn6000
    left   = 50331669, -- vcn3000
    right  = 50331671, -- vcn2000
  },
  doors = {
    ne = { 50331690, 50331691 }, -- vd1000, vd1001
    nw = { 50331696, 50331697 }, -- vd2000, vd2001
  },
  windows = {
    ne = 50331703, -- vaw1005
    nw = 50331703,
  }
}

local function substyle(tiles, patterns)
  return {
    tiles    = tiles,
    corners  = base.corners,
    patterns = patterns or {
      solid_4 = "WWWW",
      door_3  = "WDW",
      win_3   = "WOW",
    }
  }
end

return {
  -- flat/plain (va5000 + va5001)
  plain = substyle({
    W = { ne = 50331649, nw = { 50331650, 50331651 } },
    D = { ne = base.doors.ne, nw = base.doors.nw },
    O = { ne = base.windows.ne, nw = base.windows.nw },
  }),

  -- crossed/ribbed (va2000 + va2001)
  ribbed = substyle({
    W = { ne = 50331652, nw = { 50331652, 50331653 } },
    D = { ne = base.doors.ne, nw = base.doors.nw },
    O = { ne = base.windows.ne, nw = base.windows.nw },
  }),

  mixed = substyle({
    W = { ne = 50331649, nw = { 50331650, 50331651 } }, -- plain
    R = { ne = 50331652, nw = { 50331652, 50331653 } }, -- ribbed
    D = { ne = base.doors.ne, nw = base.doors.nw },
  }, {
    alternating = "WRWR",
    framed_door = "RDR",
  })
}
