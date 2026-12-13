-- ck/fallout2/rendering.lua
local ffi = require("ffi")

local rendering = {
  refresh = ffi.C.rendering_refresh,
  clear   = ffi.C.rendering_clear
}

return rendering
