local ffi = require('ffi')

local logger = {}

logger.level = { info = 0, success = 1, debug = 2, warning = 3, error = 4 }
logger.style = { normal = 0, raw = 1, minimal = 2, rule = 3, banner = 4, box = 5, list = 6, highlight = 7 }
logger.source = { native = 0, lua = 1 }

logger.LoggerClass = {}

local LoggerClass = logger.LoggerClass
LoggerClass.__index = LoggerClass

function LoggerClass.new(level, context, style)
  local self = setmetatable({}, LoggerClass)

  self.level = level
  self.context = context
  self.style = style or logger.style.normal

  return self
end

function LoggerClass:__call(fmt, ...)
  local message
  local level = self.level

  if select('#', ...) > 0 then
    local status, res = pcall(string.format, tostring(fmt), ...)
    if status then
      message = res
    else
      message = string.format("[Log Error - bad arguments passed to fmt: %s]", tostring(fmt))
      level = logger.level.error
    end
  else
    message = tostring(fmt or "")
  end

  ffi.C.ck_system_log(level, logger.source.lua, self.style, self.context, message)
end

for name, style in pairs(logger.style) do
  if name == "normal" then goto continue end

  LoggerClass[name] = function(self, fmt, ...)
    local spawned = LoggerClass.new(self.level, self.context, style)
    if fmt ~= nil then spawned(fmt, ...) end

    return spawned
  end

  ::continue::
end

logger.LoggerContextClass = {}

local LoggerContextClass = logger.LoggerContextClass
LoggerContextClass.__index = LoggerContextClass

function LoggerContextClass.new(name)
  local self = setmetatable({}, LoggerContextClass)

  self.info    = LoggerClass.new(logger.level.info, name)
  self.success = LoggerClass.new(logger.level.success, name)
  self.debug   = LoggerClass.new(logger.level.debug, name)
  self.warning = LoggerClass.new(logger.level.warning, name)
  self.error   = LoggerClass.new(logger.level.error, name)

  return self
end

return {
  new = function(name)
    return LoggerContextClass.new(name)
  end,

  info    = LoggerClass.new(logger.level.info, ""),
  success = LoggerClass.new(logger.level.success, ""),
  debug   = LoggerClass.new(logger.level.debug, ""),
  warning = LoggerClass.new(logger.level.warning, ""),
  error   = LoggerClass.new(logger.level.error, "")
}
