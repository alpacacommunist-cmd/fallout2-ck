local ffi = require('ffi')
local geometry = require('ck.fallout2.map.geometry')
local map = require('ck.fallout2.map')

local walls = {}

local AXIS = geometry.AXIS

local DIR_NE = 1 -- 0001
local DIR_SE = 2 -- 0010
local DIR_SW = 4 -- 0100
local DIR_NW = 8 -- 1000

walls.vault = require('.styles/vault')

return walls
