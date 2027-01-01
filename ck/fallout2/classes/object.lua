local ck = require('ck')
local ffi = require('ffi')

local log = ck.log.new('classes/object')
local utils = require('ck.system.utils')

local objects = require('ck.fallout2.objects')
local items   = require('ck.fallout2.objects.items')
local monitor = require('ck.fallout2.monitor')
local state = require('ck.fallout2.state')

local Object = {}
Object.__index = Object

-- Subclass promoters registry (keyed by object type string, e.g. 'critter').
-- Avoids circular require dependencies between Object and its subclasses.
local type_wrappers = {}

function Object.register_type(object_type, wrapper_fn)
  type_wrappers[object_type] = wrapper_fn
end

-- Creates a base FFI wrapper without subclass promotion (used internally by subclasses)
function Object._wrap_base(fallout_Object)
  if fallout_Object == nil then return nil end

  local self = setmetatable({}, Object)
  self.raw = ffi.cast("struct fallout_Object*", fallout_Object)

  self.id = self.raw.id
  self.sid = self.raw.sid
  self.pid = self.raw.pid
  self.elevation = self.raw.elevation

  self.proto = ck.registries.prototypes_by_pid[self.pid]

  return self
end

-- Wraps a raw engine Object pointer and promotes it to a specific subclass if registered
function Object.wrap(fallout_Object)
  local base = Object._wrap_base(fallout_Object)
  if not base then return nil end

  local promote = type_wrappers[base:type()]
  if promote then
    return promote(base)
  end

  return base
end

function Object.new(fallout_Object)
  local self = Object.wrap(fallout_Object)
  self.mod_id = ck.mods.current()

  local tag = ffi.C.ck_registry_object_get_lua_tag(self.raw)
  self.tag = tag ~= nil and ffi.string(tag) or nil
  self.handlers = {}

  local object_state = self:state()
  if object_state and object_state.inventory then
    for pid, qty in pairs(object_state.inventory) do
      self:give_item(pid, qty)
    end
  end

  objects.registry[self.mod_id][self.id] = self

  return self
end

function Object:has_lua_script_index()
  return ffi.C.ck_ids_is_ck_script_index(self.raw.scriptIndex)
end

function Object:use_lua_script()
  if self.modified then
    log.error("Can't use 'use_lua_script' on modified object")
    return false
  end

  if self:has_lua_script_index() then
    log.error("use_lua_script: already bound to lua script index")
    return false
  end

  ffi.C.ck_registry_use_lua_script(self.raw)
end

function Object:on(event_name, callback)
  self.handlers[event_name] = callback

  return self
end

-- Registers a handler for a specific skill (accepts skill name string like 'repair' or numeric ID).
-- Multiple skills can be registered on the same object without overwriting each other.
function Object:on_skill(skill, callback)
  local skill_id = nil

  if (type(skill) == 'string') then
    skill_id = ck.common.skills[skill]
  end

  if (not skill_id and type(skill) == "number" and ck.common.skill_names[skill] ~= nil) then
    skill_id = skill
  end

  if not skill_id then
    log.warning("Unknown skill passed to Object:on_skill: %s", tostring(skill))

    return self
  end

  self._skill_handlers = self._skill_handlers or {}
  self._skill_handlers[skill_id] = callback

  -- Attach the low-level 'use_skill_on' dispatcher once per object
  if not self._has_skill_dispatcher then
    self._has_skill_dispatcher = true

    self:on('use_skill_on', function(obj, user, used_skill_id)
      local handler = obj._skill_handlers and obj._skill_handlers[used_skill_id]
      if handler then
        return handler(obj, user)
      end
    end)
  end

  return self
end

-- Registers a handler triggered when a specific item is used on this object (use_obj_on).
-- Multiple items can be registered on the same target without overwriting each other.
function Object:on_item(pid, callback)
  if (type(pid) ~= "number") then
    log.warning("Unknown item passed to Object:on_item: %s", tostring(item_ref))
    return self
  end

  self._item_handlers = self._item_handlers or {}
  self._item_handlers[pid] = callback

  -- Attach the low-level 'use_obj_on' dispatcher once per object
  if not self._has_item_dispatcher then
    self._has_item_dispatcher = true

    self:on('use_obj_on', function(obj, user, used_item)
      if not used_item then return nil end

      local handler = obj._item_handlers and obj._item_handlers[used_item.pid]
      if handler then
        return handler(obj, user, used_item)
      end
    end)
  end

  return self
end

function Object:emit(event_name, ...)
  if self.handlers[event_name] then
    local ok, err = xpcall(self.handlers[event_name], debug.traceback, self, ...)

    if not ok then
      log.error("in object '%s' on event '%s':\n%s", self.tag, event_name, err)
    end
  end

  return self
end

Object.default_handlers = {
  look_at = function(self, fixed_param)
    if self.name then
      monitor.print(self.name)
      return true
    end
  end,

  description = function(self, fixed_param)
    if self.description then
      monitor.print(self.description)
      return true
    end
  end,

  damage = function(self, fixed_param)
    log.info('damaged object: ' .. tostring(self.id))
    return false
  end,

  destroy = function(self, fixed_param)
    if ffi.C.system_reloading_mods() then return false end

    log.info('Object destroyed: ' .. tostring(self.id))

    if self:type() == 'critter' then
      log.info('Critter destroyed: ' .. tostring(self.id))

      ffi.C.ck_critter_kill(self.raw)
      objects.registry[self.id] = nil
    end
  end
}

-- Dispatches an event through the object's inheritance chain:
--   1. Instance handler (`self.handlers`)
--   2. Prototype handler (`self.proto.handlers`)
--   3. Subclass default handler (`self.class_default_handlers`)
--   4. Base Object default handler (`Object.default_handlers`)
--
-- Return value contract:
--   * `true`  -> event handled; sets `scriptOverrides = 1` to block default engine behavior
--   * `false` -> event handled; leaves `scriptOverrides = 0` to allow default engine behavior
--   * `nil`   -> not handled at this level; continues propagation up the chain
function Object:_handle_event(event_name, ...)
  -- Personal instance events
  local instance_handler = self.handlers and self.handlers[event_name]
  if instance_handler then
    local result = instance_handler(self, ...)
    if result ~= nil then return result end
  end

  -- Prototype
  local proto_handler = self.proto and self.proto.handlers and self.proto.handlers[event_name]
  if proto_handler then
    local result = proto_handler(self, ...)
    if result ~= nil then return result end
  end

  -- Subclass
  local class_handler = self.class_default_handlers and self.class_default_handlers[event_name]
  if class_handler then
    local result = class_handler(self, ...)
    if result ~= nil then return result end
  end

  -- Object
  local base_handler = Object.default_handlers[event_name]
  if base_handler then
    local result = base_handler(self, ...)
    if result ~= nil then return result end
  end

  return nil
end

function Object:_handle_proc(proc_id, fixed_param)
  local event_name = ck.common.script_proc_names[proc_id]
  if not event_name then return false end

  return self:_handle_event(event_name, fixed_param)
end

function Object:restore()
  return ffi.C.ck_registry_restore_modified_object(self.raw)
end

function Object:float_message(text, type)
  return ffi.C.game_float_message(self.raw, text, type)
end

function Object:tile()
  return self.raw.tile
end

function Object:rotation()
  return tonumber(self.raw.rotation)
end

function Object:get_name()
  return ffi.string(ffi.C.ck_object_get_name(self.raw))
end

function Object:get_description()
  return ffi.string(ffi.C.ck_object_get_description(self.raw))
end

function Object:type()
  return ck.common.object_type_names[ffi.C.ck_object_get_type(self.raw)]
end

function Object:give_item(item_pid, count)
  count = count or 1
  items.add(self.raw, item_pid, count)
end

function Object:item_count(item_pid)
  return items.count(self.raw, item_pid)
end

function Object:has_item(item_pid)
  return self:item_count(item_pid) > 0
end

function Object:state()
  if (not self.tag or not self.mod_id or ck.map_id == -1) then return nil end

  return state.db.maps[ck.map_id][self.mod_id].objects[self.tag]
end

function Object:state_readonly()
  local original_state = self:state()
  if not original_state then return nil end

  return utils.make_readonly(original_state, self.tag)
end

function Object:inventory_table()
  local inventory_table = {}
  local items_count = ffi.C.ck_total_inventory_count(self.raw)

  local pid_ptr = ffi.new("int[1]")
  local qty_ptr = ffi.new("int[1]")

  for index = 0, items_count - 1 do
    if ffi.C.ck_get_inventory_item(self.raw, index, pid_ptr, qty_ptr) then
      local pid = pid_ptr[0]
      local qty = qty_ptr[0]

      inventory_table[pid] = (inventory_table[pid] or 0) + qty
    end
  end

  return inventory_table
end

function Object:has_inventory()
  local current_state = self:state()
  if not current_state then return false end

  local inventory = current_state.inventory

  return type(inventory) == "table" and next(inventory) ~= nil
end

-- Actions
function Object:is_open()
  return ffi.C.game_actions_is_open(self.raw)
end

function Object:is_locked()
  return ffi.C.game_actions_is_locked(self.raw)
end

function Object:lock()
  return ffi.C.game_actions_lock(self.raw)
end

function Object:unlock()
  return ffi.C.game_actions_unlock(self.raw)
end

function Object:open(opts)
  if opts and opts.force and self:is_locked() then
    self:unlock()
  end

  return ffi.C.game_actions_open(self.raw)
end

function Object:close(opts)
  local ok = ffi.C.game_actions_close(self.raw)
  if ok and opts and opts.lock then
    self:lock()
  end

  return ok
end

function Object:jam_lock()
  return ffi.C.game_actions_jam_lock(self.raw)
end

function Object:unjam_lock()
  return ffi.C.game_actions_unjam_lock(self.raw)
end

return Object
