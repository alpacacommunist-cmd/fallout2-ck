#ifndef CK_PROTO_SCHEMA_H
#define CK_PROTO_SCHEMA_H

#include <string>

// current schema version
const int CK_PROTO_DB_VERSION = 1;

const char* const CK_PROTO_SCHEMA_SQL =
    "CREATE TABLE IF NOT EXISTS protos ("
    "pid INTEGER PRIMARY KEY, "
    "fid INTEGER, "
    "type INTEGER, "
    "sid INTEGER, "
    "name TEXT, "
    "filename TEXT, "
    "art_name TEXT, "
    "description TEXT);";

struct CkProtoInfo {
  int pid = -1;
  int fid = -1;
  int type = -1;
  int sid = -1;
  std::string name;
  std::string filename;
  std::string art_name;
  std::string description;
};

#endif
