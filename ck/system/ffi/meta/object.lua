local ffi      = require('ffi')
local ck       = require('ck')
local encoding = require('ck.fallout2.encoding')

local log      = ck.log.new('system/ffi/meta/object.lua')

local ObjectClass  = require('ck.fallout2.classes.object')
local CritterClass = require('ck.fallout2.classes.critter')

local FalloutObjectMethods = {}

function FalloutObjectMethods:is_critter()
  return bit.rshift(self.pid, 24) == 1
end

function FalloutObjectMethods:get_name()
  local c_str = ffi.C.ck_object_get_name(self)
  return c_str ~= nil and encoding.cp1251_to_utf8(c_str) or "Unknown"
end

function FalloutObjectMethods:restore()
  return ffi.C.ck_registry_restore_modified_object(self)
end

function FalloutObjectMethods:bind()
  local mod_id = ck.common.current_mod_id()
  local mod_registry = ck.registries.bound_objects[mod_id]

  -- current mod owns registry entry
  if mod_registry[self.id] then
    return mod_registry[self.id]
  end

  -- other mod owns registry entry
  if ck.registries.bound_objects_by_id[self.id] then
    log.error("object %d: already bound by other mod", self.id)
    return nil
  end

  if not ffi.C.ck_registry_modify_object(self) then
    log.error("Couldn't bind to object id %d", self.id)
    return nil
  end

  local bound_instance
  if self:is_critter() then
    bound_instance = CritterClass.wrap(self)
  else
    bound_instance = ObjectClass.wrap(self)
  end

  bound_instance.mod_id = mod_id
  bound_instance.modified = true
  bound_instance.handlers = {}

  mod_registry[self.id] = bound_instance
  ck.registries.bound_objects_by_id[self.id] = bound_instance

  return bound_instance
end

ffi.metatype("struct fallout_Object", {
    __index = FalloutObjectMethods
})
