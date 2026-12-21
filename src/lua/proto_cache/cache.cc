#include "src/lua/proto_cache/cache.h"
#include "src/lua/proto_cache/schema.h"
#include "sqlite3.h"

#include "fallout2-ce/message.h"
#include "fallout2-ce/proto.h"
#include "fallout2-ce/art.h"

#include <cstdio>
#include <format>

#include "utils/log.h"
static constexpr logging::Context logger{"ck_proto_cache.cc"};


CkProtoCache gProtoCache;

CkProtoCache::CkProtoCache() : db(nullptr) {}

CkProtoCache::~CkProtoCache() {
    if (db) {
        sqlite3_close(db);
    }
}

bool CkProtoCache::initialize(const std::string& cachePath) {
    bool fileExists = false;

    if (sqlite3_open_v2(cachePath.c_str(), &db, SQLITE_OPEN_READWRITE, nullptr) == SQLITE_OK) {
        fileExists = true;
        sqlite3_stmt* stmt = nullptr;
        int currentFileVoid = 0;

        if (sqlite3_prepare_v2(db, "PRAGMA user_version;", -1, &stmt, nullptr) == SQLITE_OK) {
            if (sqlite3_step(stmt) == SQLITE_ROW) {
                currentFileVoid = sqlite3_column_int(stmt, 0);
            }
        }
        sqlite3_finalize(stmt);

        if (currentFileVoid == CK_PROTO_DB_VERSION) {
            logger.info("DB version matches ({}). Cache loaded successfully.", CK_PROTO_DB_VERSION);
            return true;
        }

        logger.warning("DB version mismatch (File: {}, Code: {}). Rebuilding...", currentFileVoid, CK_PROTO_DB_VERSION);

        sqlite3_close(db);
        db = nullptr;
        std::remove(cachePath.c_str());
    } else {
        if (db) {
            sqlite3_close(db);
            db = nullptr;
        }
    }

    if (sqlite3_open_v2(cachePath.c_str(), &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr) != SQLITE_OK) {
        logger.error("Failed to create cache file at: {}", cachePath);
        if (db) {
            sqlite3_close(db);
            db = nullptr;
        }
        return false;
    }

	if (!createTables()) return false;

  return buildFromEngine();
}

bool CkProtoCache::createTables() {
    char* errMsg = nullptr;

    if (sqlite3_exec(db, CK_PROTO_SCHEMA_SQL, nullptr, nullptr, &errMsg) != SQLITE_OK) {
        logger.error("Failed to create tables: {}", errMsg ? errMsg : "Unknown SQL error");
        if (errMsg) {
            sqlite3_free(errMsg);
        }
        return false;
    }

    const char* const indexNameSql = "CREATE INDEX IF NOT EXISTS idx_protos_fid ON protos(fid);";
    const char* const indexTypeSql = "CREATE INDEX IF NOT EXISTS idx_protos_pid ON protos(pid);";

    sqlite3_exec(db, indexNameSql, nullptr, nullptr, nullptr);
    sqlite3_exec(db, indexTypeSql, nullptr, nullptr, nullptr);

    std::string versionSql = std::format("PRAGMA user_version = {};", CK_PROTO_DB_VERSION);
    sqlite3_exec(db, versionSql.c_str(), nullptr, nullptr, nullptr);

    return true;
}

bool CkProtoCache::buildFromEngine() {
    sqlite3_exec(db, "PRAGMA synchronous = OFF;", nullptr, nullptr, nullptr);
    sqlite3_exec(db, "PRAGMA journal_mode = MEMORY;", nullptr, nullptr, nullptr);

    fallout::MessageList msgLists[fallout::OBJ_TYPE_COUNT];
    bool msgListLoaded[fallout::OBJ_TYPE_COUNT] = { false };

    for (int i = 0; i < fallout::OBJ_TYPE_COUNT; i++) {
        fallout::messageListInit(&msgLists[i]);
    }

    auto loadMsg = [&](int type, const char* filename) {
        std::string fullMsgPath = "game\\" + std::string(filename);
        if (fallout::messageListLoad(&msgLists[type], const_cast<char*>(fullMsgPath.c_str()))) {
            msgListLoaded[type] = true;
            logger.info("Successfully loaded text base: {} for type {}", filename, type);
        } else {
            logger.error("Failed to load msg file: {}", fullMsgPath);
        }
    };

    loadMsg(fallout::OBJ_TYPE_ITEM,      "pro_item.msg");
    loadMsg(fallout::OBJ_TYPE_CRITTER,   "pro_crit.msg");
    loadMsg(fallout::OBJ_TYPE_SCENERY,   "pro_scen.msg");
    loadMsg(fallout::OBJ_TYPE_WALL,      "pro_wall.msg");
    loadMsg(fallout::OBJ_TYPE_TILE,      "pro_tile.msg");
    loadMsg(fallout::OBJ_TYPE_MISC,      "pro_misc.msg");

    sqlite3_exec(db, "BEGIN TRANSACTION;", nullptr, nullptr, nullptr);

    const char* insertSql = "INSERT OR REPLACE INTO protos (pid, fid, type, sid, name, filename, art_name, description) VALUES (?, ?, ?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt = nullptr;

    if (sqlite3_prepare_v2(db, insertSql, -1, &stmt, nullptr) != SQLITE_OK) {
        logger.error("Failed to prepare insert statement");
        sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
        for (int i = 0; i < fallout::OBJ_TYPE_COUNT; i++) fallout::messageListFree(&msgLists[i]);
        return false;
    }

    for (int type = 0; type < fallout::OBJ_TYPE_COUNT; type++) {
        int maxId = fallout::proto_max_id(static_cast<fallout::ObjectType>(type));
        if (maxId <= 1) continue;

        for (int id = 1; id < maxId; id++) {
            int pid = (type << 24) | id;
            fallout::Proto* proto = nullptr;

            if (fallout::protoGetProto(fallout::ProtoId(pid), &proto) != 0 || proto == nullptr) {
                continue;
            }

            int fid = proto->fid;
            int sid = proto->sid;

            std::string filenameStr = std::format("{:08d}.pro", id);
            std::string art_name = fallout::FrmId(proto).filePath();

            std::string nameStr = "";
            std::string descStr = "";

            if (msgListLoaded[type]) {
                fallout::MessageListItem msgItem;

                if (type == fallout::OBJ_TYPE_ITEM || type == fallout::OBJ_TYPE_CRITTER || type == fallout::OBJ_TYPE_SCENERY) {
                    int msgIndex = id - 1;

                    int nameMsgId = 100 + (msgIndex * 100);
                    msgItem.num = nameMsgId;
                    if (fallout::messageListGetItem(&msgLists[type], &msgItem)) nameStr = msgItem.text;

                    int descMsgId = nameMsgId + 1;
                    msgItem.num = descMsgId;
                    if (fallout::messageListGetItem(&msgLists[type], &msgItem)) descStr = msgItem.text;
                } else {
                    int nameMsgId = id * 100;
                    msgItem.num = nameMsgId;

                    if (fallout::messageListGetItem(&msgLists[type], &msgItem)) {
                        nameStr = msgItem.text;
                    }
                    descStr = "";
                }
            }

            if (nameStr.empty()) {
                nameStr = std::format("Proto_{}_{}", type, id);
            }

            sqlite3_bind_int(stmt, 1, pid);
            sqlite3_bind_int(stmt, 2, fid);
            sqlite3_bind_int(stmt, 3, type);
            sqlite3_bind_int(stmt, 4, sid);

            sqlite3_bind_text(stmt, 5, nameStr.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 6, filenameStr.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 7, art_name.c_str(), -1, SQLITE_STATIC);
            sqlite3_bind_text(stmt, 8, descStr.c_str(), -1, SQLITE_STATIC);

            sqlite3_step(stmt);
            sqlite3_reset(stmt);
        }
    }

    sqlite3_finalize(stmt);
    sqlite3_exec(db, "COMMIT;", nullptr, nullptr, nullptr);

    for (int i = 0; i < fallout::OBJ_TYPE_COUNT; i++) {
        fallout::messageListFree(&msgLists[i]);
    }

    logger.info("Database cache successfully built");
    return true;
}

