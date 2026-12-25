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

  int vendor_sqlite_column_type(sqlite3_stmt* stmt, int col);
  double vendor_sqlite_column_double(sqlite3_stmt* stmt, int col);
]]

local SQLITE_ROW  = 100
local SQLITE_DONE = 101

local sqlite = {}

sqlite.ROW = SQLITE_ROW
sqlite.DONE = SQLITE_DONE

local DB = {}
DB.__index = DB

-- Thin LuaJIT FFI wrapper and fluent query builder over the vendored SQLite3 amalgamation.
-- Automatically encodes/decodes marked BLOB columns via LuaJIT `string.buffer` to preserve
-- exact Lua table types (numeric vs string keys, booleans, nested tables) across saves.

-- Opens an SQLite database and attaches a `ffi.gc` finalizer as a safety net
-- in case `:close()` is skipped on an early return or error.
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

-- Executes `fn` inside an `IMMEDIATE` transaction, rolling back automatically on error.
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

-- Reads a BLOB column directly from the current SQLite row and decodes it into a Lua table.
function DB:decode_blob(stmt, col)
  local len = ffi.new('int[1]')
  local ptr = ffi.C.vendor_sqlite_column_blob(stmt, col, len)
  if ptr == nil or len[0] <= 0 then return nil end

  local buf = buffer.new()
  buf:set(ffi.cast('const char*', ptr), len[0])

  return buf:decode()
end

-- ============================================================================
-- Minimal Fluent Query DSL
-- ============================================================================

local function bind_param(stmt, idx, val, is_blob)
  if val == nil then
    ffi.C.vendor_sqlite_bind_text(stmt, idx, nil)
  elseif is_blob then
    local encoded = buffer.encode(val)
    ffi.C.vendor_sqlite_bind_blob(stmt, idx, encoded, #encoded)
  elseif type(val) == 'number' and math.floor(val) == val then
    ffi.C.vendor_sqlite_bind_int64(stmt, idx, val)
  else
    ffi.C.vendor_sqlite_bind_text(stmt, idx, tostring(val))
  end
end

local function read_column(db, stmt, col_idx, is_blob)
  if is_blob then
    return db:decode_blob(stmt, col_idx)
  end

  local col_type = ffi.C.vendor_sqlite_column_type(stmt, col_idx)
  if col_type == 1 then -- SQLITE_INTEGER
    return tonumber(ffi.C.vendor_sqlite_column_int64(stmt, col_idx))
  elseif col_type == 2 then -- SQLITE_FLOAT
    return ffi.C.vendor_sqlite_column_double(stmt, col_idx)
  elseif col_type == 5 then -- SQLITE_NULL
    return nil
  end

  local ptr = ffi.C.vendor_sqlite_column_text(stmt, col_idx)
  return ptr ~= nil and ffi.string(ptr) or nil
end

-- --- SELECT Builder ---
local SelectQuery = {}
SelectQuery.__index = SelectQuery

function DB:select(...)
  return setmetatable({
    db         = self,
    cols       = { ... },
    table_name = nil,
    wheres     = {},
    order_col  = nil,
    limit_num  = nil,
    blob_cols  = {},
  }, SelectQuery)
end

function SelectQuery:from(table_name)
  self.table_name = table_name

  return self
end

function SelectQuery:where(col, op_or_val, val)
  if val == nil then
    table.insert(self.wheres, { col = col, op = '=', val = op_or_val })
  else
    table.insert(self.wheres, { col = col, op = op_or_val, val = val })
  end

  return self
end

function SelectQuery:blob(...)
  for _, col in ipairs({ ... }) do
    self.blob_cols[col] = true
  end

  return self
end

function SelectQuery:order_by(col)
  self.order_col = col
  return self
end

function SelectQuery:limit(n)
  self.limit_num = n
  return self
end

function SelectQuery:all()
  assert(self.table_name, 'SQLite select: :from(table) is required')

  local cols = (#self.cols > 0) and self.cols or { '*' }
  local sql = 'SELECT ' .. table.concat(cols, ', ') .. ' FROM ' .. self.table_name

  if #self.wheres > 0 then
    local parts = {}
    for _, w in ipairs(self.wheres) do
      table.insert(parts, string.format('%s %s ?', w.col, w.op))
    end
    sql = sql .. ' WHERE ' .. table.concat(parts, ' AND ')
  end

  if self.order_col then
    sql = sql .. ' ORDER BY ' .. self.order_col
  end

  if self.limit_num then
    sql = sql .. ' LIMIT ' .. tostring(self.limit_num)
  end

  sql = sql .. ';'

  local stmt = ffi.C.vendor_sqlite_prepare(self.db.raw, sql)
  if stmt == nil then
    error('SQLite prepare failed: ' .. ffi.string(ffi.C.vendor_sqlite_errmsg(self.db.raw)))
  end

  for i, w in ipairs(self.wheres) do
    bind_param(stmt, i, w.val, false)
  end

  local results = {}
  while ffi.C.vendor_sqlite_step(stmt) == sqlite.ROW do
    local row = {}
    for i, col_name in ipairs(cols) do
      row[col_name] = read_column(self.db, stmt, i - 1, self.blob_cols[col_name])
    end
    table.insert(results, row)
  end

  ffi.C.vendor_sqlite_finalize(stmt)

  return results
end

function SelectQuery:first()
  self.limit_num = 1

  local rows = self:all()
  return rows[1]
end

-- --- INSERT / REPLACE Builder ---
local InsertQuery = {}
InsertQuery.__index = InsertQuery

function DB:insert(table_name, or_replace)
  return setmetatable({
    db         = self,
    table_name = table_name,
    or_replace = or_replace == true,
    blob_cols  = {},
  }, InsertQuery)
end

function DB:upsert(table_name)
  return self:insert(table_name, true)
end

function InsertQuery:blob(...)
  for _, col in ipairs({ ... }) do
    self.blob_cols[col] = true
  end
  return self
end

function InsertQuery:values(row)
  self:batch(function(put) put(row) end)
end

-- Executes a batch of inserts using a single reused prepared statement for minim
function InsertQuery:batch(fn)
  local stmt = nil
  local cols = nil

  local function put(row)
    if stmt == nil then
      cols = {}
      local placeholders = {}
      for k in pairs(row) do
        table.insert(cols, k)
        table.insert(placeholders, '?')
      end
      table.sort(cols)

      local verb = self.or_replace and 'INSERT OR REPLACE INTO ' or 'INSERT INTO '
      local sql = string.format('%s%s (%s) VALUES (%s);',
        verb, self.table_name, table.concat(cols, ', '), table.concat(placeholders, ', '))

      stmt = ffi.C.vendor_sqlite_prepare(self.db.raw, sql)
      if stmt == nil then
        error('SQLite insert prepare failed: ' .. ffi.string(ffi.C.vendor_sqlite_errmsg(self.db.raw)))
      end
    end

    for i, col_name in ipairs(cols) do
      bind_param(stmt, i, row[col_name], self.blob_cols[col_name])
    end

    local rc = ffi.C.vendor_sqlite_step(stmt)
    if rc ~= sqlite.DONE then
      local err = ffi.string(ffi.C.vendor_sqlite_errmsg(self.db.raw))
      ffi.C.vendor_sqlite_finalize(stmt)
      error('SQLite insert step failed: ' .. err)
    end
    ffi.C.vendor_sqlite_reset(stmt)
  end

  local ok, err = pcall(fn, put)
  if stmt ~= nil then
    ffi.C.vendor_sqlite_finalize(stmt)
  end
  if not ok then error(err) end
end

-- --- DELETE Builder ---
local DeleteQuery = {}
DeleteQuery.__index = DeleteQuery

function DB:delete(table_name)
  return setmetatable({
    db         = self,
    table_name = table_name,
    wheres     = {},
  }, DeleteQuery)
end

function DeleteQuery:where(col, op_or_val, val)
  if val == nil then
    table.insert(self.wheres, { col = col, op = '=', val = op_or_val })
  else
    table.insert(self.wheres, { col = col, op = op_or_val, val = val })
  end
  return self
end

function DeleteQuery:run()
  local sql = 'DELETE FROM ' .. self.table_name

  if #self.wheres > 0 then
    local parts = {}
    for _, w in ipairs(self.wheres) do
      table.insert(parts, string.format('%s %s ?', w.col, w.op))
    end
    sql = sql .. ' WHERE ' .. table.concat(parts, ' AND ')
  end

  sql = sql .. ';'

  local stmt = ffi.C.vendor_sqlite_prepare(self.db.raw, sql)
  if stmt == nil then
    error('SQLite delete prepare failed: ' .. ffi.string(ffi.C.vendor_sqlite_errmsg(self.db.raw)))
  end

  for i, w in ipairs(self.wheres) do
    bind_param(stmt, i, w.val, false)
  end

  ffi.C.vendor_sqlite_step(stmt)
  ffi.C.vendor_sqlite_finalize(stmt)
end

return sqlite
