-- ck/fallout2/rendering.lua
local ffi = require('ffi')

local rendering = {
  refresh = ffi.C.system_rendering_refresh,
  clear   = ffi.C.system_rendering_clear
}

return rendering
