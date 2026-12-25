#include "utils/utils.h"
#include "lua/ffi/vendor.h"

#include <sqlite3.h>
#include <string>

sqlite3* vendor_sqlite_open(const char* path, bool readonly) {
  if (!path) return nullptr;

  std::string clean_path(path);
  ck::utils::normalize_path(clean_path);

  sqlite3* db = nullptr;
  int flags = readonly ? SQLITE_OPEN_READONLY : (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE);

  if (sqlite3_open_v2(clean_path.c_str(), &db, flags, nullptr) != SQLITE_OK) {
    if (db) sqlite3_close(db);
    return nullptr;
  }

  if (!readonly) {
    sqlite3_exec(db, "PRAGMA journal_mode=WAL; PRAGMA synchronous=NORMAL;", nullptr, nullptr, nullptr);
  }

  return db;
}

void vendor_sqlite_close(sqlite3* db) {
  if (db) sqlite3_close(db);
}

const char* vendor_sqlite_errmsg(sqlite3* db) {
  return db ? sqlite3_errmsg(db) : "null db handle";
}

bool vendor_sqlite_exec(sqlite3* db, const char* sql) {
  return db && sql && sqlite3_exec(db, sql, nullptr, nullptr, nullptr) == SQLITE_OK;
}

sqlite3_stmt* vendor_sqlite_prepare(sqlite3* db, const char* sql) {
  if (!db || !sql) return nullptr;

  sqlite3_stmt* stmt = nullptr;
  if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
    return nullptr;
  }

  return stmt;
}

int vendor_sqlite_step(sqlite3_stmt* stmt) {
  return stmt ? sqlite3_step(stmt) : SQLITE_ERROR;
}

void vendor_sqlite_reset(sqlite3_stmt* stmt) {
  if (stmt) sqlite3_reset(stmt);
}

void vendor_sqlite_finalize(sqlite3_stmt* stmt) {
  if (stmt) sqlite3_finalize(stmt);
}

bool vendor_sqlite_bind_text(sqlite3_stmt* stmt, int index, const char* val) {
  if (!stmt) return false;
  if (!val) return sqlite3_bind_null(stmt, index) == SQLITE_OK;

  return sqlite3_bind_text(stmt, index, val, -1, SQLITE_TRANSIENT) == SQLITE_OK;
}

bool vendor_sqlite_bind_int64(sqlite3_stmt* stmt, int index, int64_t val) {
  return stmt && sqlite3_bind_int64(stmt, index, val) == SQLITE_OK;
}

bool vendor_sqlite_bind_blob(sqlite3_stmt* stmt, int index, const void* data, int size) {
  if (!stmt) return false;
  if (!data || size <= 0) return sqlite3_bind_null(stmt, index) == SQLITE_OK;

  return sqlite3_bind_blob(stmt, index, data, size, SQLITE_TRANSIENT) == SQLITE_OK;
}

const char* vendor_sqlite_column_text(sqlite3_stmt* stmt, int col) {
  if (!stmt) return nullptr;

  return reinterpret_cast<const char*>(sqlite3_column_text(stmt, col));
}

int64_t vendor_sqlite_column_int64(sqlite3_stmt* stmt, int col) {
  return stmt ? sqlite3_column_int64(stmt, col) : 0;
}

const void* vendor_sqlite_column_blob(sqlite3_stmt* stmt, int col, int* out_size) {
  if (!stmt) {
    if (out_size) *out_size = 0;
    return nullptr;
  }

  const void* ptr = sqlite3_column_blob(stmt, col);
  if (out_size) *out_size = sqlite3_column_bytes(stmt, col);

  return ptr;
}

int vendor_sqlite_column_type(sqlite3_stmt* stmt, int col) {
    return stmt ? sqlite3_column_type(stmt, col) : SQLITE_NULL;
}

double vendor_sqlite_column_double(sqlite3_stmt* stmt, int col) {
    return stmt ? sqlite3_column_double(stmt, col) : 0.0;
}
