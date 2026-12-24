local ffi = require('ffi')
local buffer = require('string.buffer')

ffi.cdef[[
  typedef struct sqlite3 sqlite3;
  typedef struct sqlite3_stmt sqlite3_stmt;

  sqlite3* vendor_sqlite_open(const char* path, bool readonly);
  void vendor_sqlite_close(sqlite3* db);
  const char* vendor_sqlite_errmsg(sqlite3* db);
  bool vendor_sqlite_exec(sqlite3* db, const char* sql);

  sqlite3_stmt* vendor_sqlite_prepare(sqlite3* db, const char* sql);
  int vendor_sqlite_step(sqlite3_stmt* stmt);
  void vendor_sqlite_reset(sqlite3_stmt* stmt);
  void vendor_sqlite_finalize(sqlite3_stmt* stmt);

  bool vendor_sqlite_bind_text(sqlite3_stmt* stmt, int index, const char* val);
  bool vendor_sqlite_bind_int64(sqlite3_stmt* stmt, int index, int64_t val);
  bool vendor_sqlite_bind_blob(sqlite3_stmt* stmt, int index, const void* data, int size);

  const char* vendor_sqlite_column_text(sqlite3_stmt* stmt, int col);
  int64_t vendor_sqlite_column_int64(sqlite3_stmt* stmt, int col);
  const void* vendor_sqlite_column_blob(sqlite3_stmt* stmt, int col, int* out_size);
]]

local SQLITE_ROW  = 100
local SQLITE_DONE = 101

local sqlite = {}

sqlite.ROW = SQLITE_ROW
sqlite.DONE = SQLITE_DONE

local DB = {}
DB.__index = DB

function sqlite.open(path, readonly)
  local raw = ffi.C.vendor_sqlite_open(path, readonly == true)
  if raw == nil then return nil end

  ffi.gc(raw, ffi.C.vendor_sqlite_close)
  return setmetatable({ raw = raw }, DB)
end

function DB:close()
  if self.raw ~= nil then
    ffi.gc(self.raw, nil)
    ffi.C.vendor_sqlite_close(self.raw)
    self.raw = nil
  end
end

function DB:exec(sql)
  if not ffi.C.vendor_sqlite_exec(self.raw, sql) then
    error('SQLite exec error: ' .. ffi.string(ffi.C.vendor_sqlite_errmsg(self.raw)))
  end
end

function DB:transaction(fn)
  self:exec('BEGIN IMMEDIATE TRANSACTION;')
  local ok, err = pcall(fn, self)
  if ok then
    self:exec('COMMIT;')
  else
    pcall(function() self:exec('ROLLBACK;') end)
    error(err)
  end
end

function DB:decode_blob(stmt, col)
  local len = ffi.new('int[1]')
  local ptr = ffi.C.vendor_sqlite_column_blob(stmt, col, len)
  if ptr == nil or len[0] <= 0 then return nil end

  local buf = buffer.new()
  buf:set(ffi.cast('const char*', ptr), len[0])

  return buf:decode()
end

return sqlite
