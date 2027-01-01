local ffi = require('ffi')

local inventory = {}

-- proto_types.h
local ITEM_TYPE_ARMOR     = 0
local ITEM_TYPE_CONTAINER = 1
local ITEM_TYPE_DRUG      = 2
local ITEM_TYPE_WEAPON    = 3
local ITEM_TYPE_AMMO      = 4
local ITEM_TYPE_MISC      = 5
local ITEM_TYPE_KEY       = 6

function inventory.add(owner, pid, qty)
  if owner == nil then return false end

  return ffi.C.ck_inventory_add(owner, pid, qty or 1)
end

-- Iterates over all valid slots in raw fallout_Object inventory
function inventory.each(owner, callback)
  if owner == nil then return end

  local inventory = owner.data.inventory
  if inventory.items == nil or inventory.length <= 0 then return end

  for index = 0, inventory.length - 1 do
    local slot = inventory.items[index]

    if slot.item ~= nil and slot.quantity > 0 then
      local stop = callback(slot.item, slot.quantity, index)

      if stop then break end
    end
  end
end

-- Returns total count of items matching PID across all inventory stacks
function inventory.count(owner, target_pid)
  local total = 0

  inventory.each(owner, function(item, qty)
    if item.pid == target_pid then
      total = total + qty
    end
  end)

  return total
end

function inventory.has(owner, target_pid, min_qty)
  return inventory.count(owner, target_pid) >= (min_qty or 1)
end

-- Finds the first matching item in inventory and returns Object* (or nil)
function inventory.find(owner, target_pid)
  local found = nil

  inventory.each(owner, function(item)
    if item.pid == target_pid then
      found = item
      return true
    end
  end)

  return found
end

-- Serializes inventory into a clean Lua table for state persistence.
function inventory.serialize(raw_owner)
  local result = {}

  inventory.each(raw_owner, function(item, qty)
    local pid = item.pid
    local item_type = ffi.C.ck_item_get_type(item)

    if item_type == ITEM_TYPE_WEAPON then
      local wpn = item.data.item.weapon
      if wpn.ammoTypePid > 0 and wpn.ammoQuantity > 0 then
        -- Store weapon instances with loaded ammo as a list of entries
        if type(result[pid]) ~= "table" then
          local existing_qty = result[pid]
          result[pid] = existing_qty and { { qty = existing_qty } } or {}
        end

        table.insert(result[pid], {
          qty = qty,
          ammo_pid = wpn.ammoTypePid,
          ammo_qty = wpn.ammoQuantity
        })

        return
      end
    end

    -- Standard stackable items or unloaded weapons
    if type(result[pid]) == "table" then
      table.insert(result[pid], { qty = qty })
    else
      result[pid] = (result[pid] or 0) + qty
    end
  end)

  return result
end

function inventory.restore(raw_owner, saved_inventory)
  if raw_owner == nil or type(saved_inventory) ~= "table" then return end

  for pid, entry in pairs(saved_inventory) do
    if type(entry) == "number" then
      -- Legacy/simple stack
      ffi.C.ck_inventory_add(raw_owner, pid, entry)
    elseif type(entry) == "table" then
      for _, stack in ipairs(entry) do
        if stack.ammo_pid and stack.ammo_qty then
          -- Create and load each weapon instance individually
          for _ = 1, (stack.qty or 1) do
            ffi.C.ck_inventory_add_loaded_weapon(raw_owner, pid, stack.ammo_pid, stack.ammo_qty)
          end
        else
          ffi.C.ck_inventory_add(raw_owner, pid, stack.qty or 1)
        end
      end
    end
  end
end

return inventory
