#pragma once

#include "ck_api.h"
#include <cstdint>

struct sqlite3;
struct sqlite3_stmt;

CK_API sqlite3* vendor_sqlite_open(const char* path, bool readonly);
CK_API void vendor_sqlite_close(sqlite3* db);
CK_API const char* vendor_sqlite_errmsg(sqlite3* db);
CK_API bool vendor_sqlite_exec(sqlite3* db, const char* sql);

CK_API sqlite3_stmt* vendor_sqlite_prepare(sqlite3* db, const char* sql);
CK_API int vendor_sqlite_step(sqlite3_stmt* stmt);
CK_API void vendor_sqlite_reset(sqlite3_stmt* stmt);
CK_API void vendor_sqlite_finalize(sqlite3_stmt* stmt);

CK_API bool vendor_sqlite_bind_text(sqlite3_stmt* stmt, int index, const char* val);
CK_API bool vendor_sqlite_bind_int64(sqlite3_stmt* stmt, int index, int64_t val);
CK_API bool vendor_sqlite_bind_blob(sqlite3_stmt* stmt, int index, const void* data, int size);

CK_API const char* vendor_sqlite_column_text(sqlite3_stmt* stmt, int col);
CK_API int64_t vendor_sqlite_column_int64(sqlite3_stmt* stmt, int col);
CK_API const void* vendor_sqlite_column_blob(sqlite3_stmt* stmt, int col, int* out_size);

CK_API int vendor_sqlite_column_type(sqlite3_stmt* stmt, int col);
CK_API double vendor_sqlite_column_double(sqlite3_stmt* stmt, int col);
