local ffi = require('ffi')

local logger = {}

logger.level = { info = 0, success = 1, debug = 2, warning = 3, error = 4 }
logger.style = { normal = 0, raw = 1, minimal = 2, rule = 3, banner = 4, box = 5, list = 6, highlight = 7 }
logger.source = { native = 0, lua = 1 }

logger.LoggerClass = {}
logger.LoggerClass.__index = logger.LoggerClass

function logger.LoggerClass.new(level, context, style)
  local self = setmetatable({}, logger.LoggerClass)

  self.level = level
  self.context = context
  self.style = style or logger.style.normal

  return self
end

function logger.LoggerClass:__call(fmt, ...)
  local message
  local level = self.level

  local args_count = select('#', ...)

  if args_count > 0 then
    local status, res = pcall(string.format, tostring(fmt), ...)
    if status then
      message = res
    else
      message = string.format("[Log Error - bad arguments passed to fmt: %s]", tostring(fmt))
      level = level.error
    end
  else
    message = tostring(fmt or "")
  end

  ffi.C.ck_system_log(self.level, logger.source.lua, self.style, self.context, message)
end

function logger.LoggerClass:rule(fmt, ...)
  local spawned = logger.LoggerClass.new(self.level, self.context, logger.style.rule)
  if fmt then spawned(fmt, ...) end
  return spawned
end

function logger.LoggerClass:minimal(fmt, ...)
  local spawned = logger.LoggerClass.new(self.level, self.context, logger.style.minimal)
  if fmt then spawned(fmt, ...) end
  return spawned
end

function logger.LoggerClass:banner(fmt, ...)
  local spawned = logger.LoggerClass.new(self.level, self.context, logger.style.banner)
  if fmt then spawned(fmt, ...) end
  return spawned
end

function logger.LoggerClass:box(fmt, ...)
    local spawned = logger.LoggerClass.new(self.level, self.context, logger.style.box)
    if fmt then spawned(fmt, ...) end
    return spawned
end

function logger.LoggerClass:list(fmt, ...)
    local spawned = logger.LoggerClass.new(self.level, self.context, logger.style.list)
    if fmt then spawned(fmt, ...) end
    return spawned
end

function logger.LoggerClass:highlight(fmt, ...)
    local spawned = logger.LoggerClass.new(self.level, self.context, logger.style.highlight)
    if fmt then spawned(fmt, ...) end
    return spawned
end

logger.LoggerContextClass = {}
logger.LoggerContextClass.__index = logger.LoggerContextClass

function logger.LoggerContextClass.new(name)
  local self = setmetatable({}, logger.LoggerContextClass)

  self.info    = logger.LoggerClass.new(logger.level.info, name)
  self.success = logger.LoggerClass.new(logger.level.success, name)
  self.debug   = logger.LoggerClass.new(logger.level.debug, name)
  self.warning = logger.LoggerClass.new(logger.level.warning, name)
  self.error   = logger.LoggerClass.new(logger.level.error, name)
  return self
end

return {
  new = function(name)
    return logger.LoggerContextClass.new(name)
  end,

  info    = logger.LoggerClass.new(logger.level.info, ""),
  success = logger.LoggerClass.new(logger.level.success, ""),
  debug   = logger.LoggerClass.new(logger.level.debug, ""),
  warning = logger.LoggerClass.new(logger.level.warning, ""),
  error   = logger.LoggerClass.new(logger.level.error, ""),
}
