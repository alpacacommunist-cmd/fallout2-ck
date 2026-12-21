local ffi = require('ffi')
local geometry = require('ck.fallout2.map.geometry')
local map = require('ck.fallout2.map')

local wall_utils = {}

-- Направления стыковки (битовые маски соседей для автотайлинга)
local DIR_NE = 1 -- 0001
local DIR_SE = 2 -- 0010
local DIR_SW = 4 -- 0100
local DIR_NW = 8 -- 1000

-- Таблица соответствия маски соседей -> роль тайла в наборе
local MASK_TO_ROLE = {
  [DIR_NE]          = "ne",
  [DIR_SW]          = "ne",
  [DIR_NE + DIR_SW] = "ne", -- прямая линия NE-SW

  [DIR_NW]          = "nw",
  [DIR_SE]          = "nw",
  [DIR_NW + DIR_SE] = "nw", -- прямая линия NW-SE

  -- Углы (внешние и внутренние в изометрии FO2)
  [DIR_SE + DIR_SW] = "corner_top",    -- верхний угол (крыша домика /\ )
  [DIR_NE + DIR_NW] = "corner_bottom", -- нижний угол ( \/ )
  [DIR_NE + DIR_SE] = "corner_left",   -- левый угол ( < )
  [DIR_NW + DIR_SW] = "corner_right",  -- правый угол ( > )

  -- Перекрестки и Т-образные стыки (с фоллбэком на pillar/corner)
  [DIR_NE + DIR_SE + DIR_SW]          = "t_right",
  [DIR_NW + DIR_SE + DIR_SW]          = "t_left",
  [DIR_NE + DIR_NW + DIR_SW]          = "t_top",
  [DIR_NE + DIR_NW + DIR_SE]          = "t_bottom",
  [DIR_NE + DIR_NW + DIR_SE + DIR_SW] = "cross",
  [0]                                 = "pillar",
}

local function pick_pid(set, role)
  local entry = set[role]
  -- Фоллбэк, если у набора нет специфического Т-стыка или торца
  if not entry then
    entry = set.pillar or set.corner_top or set.ne
  end
  if type(entry) == "table" then
    return entry[math.random(#entry)]
  end

  return entry
end

-- 1. Строительство прямой стены с опциональными торцами
function wall_utils.line(start_tile, dir, length, set)
  local tiles = geometry.axis_line(start_tile, dir, length)
  local role = (dir == geometry.AXIS.NE or dir == geometry.AXIS.SW) and "ne" or "nw"

  for _, tile in ipairs(tiles) do
    local pid = pick_pid(set, role)
    if pid then
      map.objects.floor.create(pid, tile)
    end
  end
  return tiles
end

-- 2. Прямоугольная комната по 4 углам (от верхнего угла top_tile)
-- len_se: длина стены вниз-вправо (ось SE)
-- len_sw: длина стены вниз-влево (ось SW)
function wall_utils.room(top_tile, len_se, len_sw, set, doors)
  doors = doors or {} -- например: { sw = { [3] = true } } -> дверь на 3-м тайле SW стены

  local se_line = geometry.axis_line(top_tile, geometry.AXIS.SE, len_se)
  local sw_line = geometry.axis_line(top_tile, geometry.AXIS.SW, len_sw)

  local right_tile  = se_line[#se_line]
  local left_tile   = sw_line[#sw_line]
  local bottom_line = geometry.axis_line(left_tile, geometry.AXIS.SE, len_se)
  local bottom_tile = bottom_line[#bottom_line]

  -- Углы
  map.objects.floor.create(pick_pid(set, "corner_top"), top_tile)
  map.objects.floor.create(pick_pid(set, "corner_right"), right_tile)
  map.objects.floor.create(pick_pid(set, "corner_left"), left_tile)
  map.objects.floor.create(pick_pid(set, "corner_bottom"), bottom_tile)

  -- Стена NW-SE (верхняя правая)
  for i = 2, #se_line - 1 do
    local role = (doors.se and doors.se[i]) and "door_nw" or "nw"
    map.objects.floor.create(pick_pid(set, role), se_line[i])
  end

  -- Стена NE-SW (верхняя левая)
  for i = 2, #sw_line - 1 do
    local role = (doors.sw and doors.sw[i]) and "door_ne" or "ne"
    map.objects.floor.create(pick_pid(set, role), sw_line[i])
  end

  -- Нижняя левая (параллельна se_line)
  for i = 2, #bottom_line - 1 do
    local role = (doors.nw and doors.nw[i]) and "door_nw" or "nw"
    map.objects.floor.create(pick_pid(set, role), bottom_line[i])
  end

  -- Нижняя правая (параллельна sw_line)
  local right_sw_line = geometry.axis_line(right_tile, geometry.AXIS.SW, len_sw)
  for i = 2, #right_sw_line - 1 do
    local role = (doors.ne and doors.ne[i]) and "door_ne" or "ne"
    map.objects.floor.create(pick_pid(set, role), right_sw_line[i])
  end
end

-- 3. Авто-стыковка по 2D-сетке (если рисуешь план здания таблицей)
function wall_utils.from_grid(anchor_tile, grid, set)
  -- grid: массив строк, где '#' — стена, 'D' — дверь, '.' — пусто
  local w = geometry.grid_width()
  local ax, ay = geometry.tile_to_xy(anchor_tile)

  local function is_wall(gx, gy)
    local row = grid[gy]
    if not row then return false end
    local ch = row:sub(gx, gx)
    return ch == "#" or ch == "D"
  end

  for y = 1, #grid do
    local row = grid[y]
    for x = 1, #row do
      local ch = row:sub(x, x)
      if ch == "#" or ch == "D" then
        local mask = 0
        if is_wall(x, y - 1) then mask = mask + DIR_NE end
        if is_wall(x, y + 1) then mask = mask + DIR_SW end
        if is_wall(x - 1, y) then mask = mask + DIR_NW end
        if is_wall(x + 1, y) then mask = mask + DIR_SE end

        local role = MASK_TO_ROLE[mask] or "pillar"
        if ch == "D" then
          role = (role == "ne") and "door_ne" or "door_nw"
        end

        local dx, dy = x - 1, y - 1
        local tx = ax - dx - math.floor((ay + dy) / 2) + math.floor(ay / 2)
        local ty = ay + dy
        local tile = geometry.xy_to_tile(tx, ty)

        if geometry.is_valid(tile) then
          map.objects.floor.create(pick_pid(set, role), tile)
        end
      end
    end
  end
end

return wall_utils
