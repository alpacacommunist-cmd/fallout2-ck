local ffi = require('ffi')
local bit = require('bit')

local inventory = {}

-- proto_types.h
local ITEM_TYPE_ARMOR     = 0
local ITEM_TYPE_CONTAINER = 1
local ITEM_TYPE_DRUG      = 2
local ITEM_TYPE_WEAPON    = 3
local ITEM_TYPE_AMMO      = 4
local ITEM_TYPE_MISC      = 5
local ITEM_TYPE_KEY       = 6

local HAND_LEFT  = 0
local HAND_RIGHT = 1

local function get_equipped_slot(flags)
  if bit.band(flags, ffi.C.OBJECT_EQUIPPED) == 0 then return nil end
  if bit.band(flags, ffi.C.OBJECT_WORN) ~= 0 then return "armor" end
  if bit.band(flags, ffi.C.OBJECT_IN_RIGHT_HAND) ~= 0 then return "right" end
  if bit.band(flags, ffi.C.OBJECT_IN_LEFT_HAND) ~= 0 then return "left" end
  return nil
end

function inventory.add(owner, pid, qty)
  if owner == nil then return false end

  return ffi.C.ck_inventory_add(owner, pid, qty or 1)
end

function inventory.total_count(owner)
  if owner == nil then return end

  return owner.data.inventory.length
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
    local slot = get_equipped_slot(item.flags)

    local ammo_pid, ammo_qty
    if item_type == ITEM_TYPE_WEAPON then
      local wpn = item.data.item.weapon
      if wpn.ammoTypePid > 0 and wpn.ammoQuantity > 0 then
        ammo_pid = wpn.ammoTypePid
        ammo_qty = wpn.ammoQuantity
      end
    end

    -- If item has loaded ammo OR is currently equipped, store detailed entry
    if ammo_pid or slot then
      if type(result[pid]) ~= "table" then
        local existing_qty = result[pid]
        result[pid] = existing_qty and { { qty = existing_qty } } or {}
      end
      table.insert(result[pid], {
        qty = qty,
        ammo_pid = ammo_pid,
        ammo_qty = ammo_qty,
        slot = slot
      })
      return
    end

    -- Plain stackable item
    if type(result[pid]) == "table" then
      table.insert(result[pid], { qty = qty })
    else
      result[pid] = (result[pid] or 0) + qty
    end
  end)

  return result
end

function inventory.restore(owner, saved_inventory)
  if owner == nil or type(saved_inventory) ~= "table" then return end

  for pid, entry in pairs(saved_inventory) do
    if type(entry) == "number" then
      ffi.C.ck_inventory_add(owner, pid, entry)
    elseif type(entry) == "table" then
      for _, stack in ipairs(entry) do
        local qty = stack.qty or 1

        if stack.ammo_pid or stack.slot then
          -- Add items one by one so we get the exact Object* pointer for each instance
          for index = 1, qty do
            local item_ptr = ffi.C.ck_inventory_add(owner, pid, 1)

            if item_ptr == nil then goto continue end

            if stack.ammo_pid and stack.ammo_qty then
              item_ptr.data.item.weapon.ammoTypePid = stack.ammo_pid
              item_ptr.data.item.weapon.ammoQuantity = stack.ammo_qty
            end

            -- Equip only on the first instance of the stack
            if index == 1 and stack.slot then
              local hand = (stack.slot == "left") and HAND_LEFT or HAND_RIGHT
              ffi.C.ck_item_equip(owner, item_ptr, hand)
            end

            ::continue::
          end
        else
          ffi.C.ck_inventory_add(owner, pid, qty)
        end
      end
    end
  end
end

return inventory
