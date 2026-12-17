#include "utils/ck_ids.h"
#include "ck_assets/ck_asset_registry.h"

#include <unordered_map>
#include <string>

#include "utils/log.h"
static constexpr logging::Context logger{"ck_asset_registry.cc"};

namespace ck::assets {
    // [frm_id] -> "/mods/my_mod/art/..."
    static std::unordered_map<int, std::string> g_custom_paths;
    static int g_next_free_frm_id = ck::ids::frm::base;

    int register_path(const char* path) {
        if (!path || g_next_free_frm_id > ck::ids::frm::limit) {
            return -1;
        }

        int assigned_id = g_next_free_frm_id++;
        g_custom_paths[assigned_id] = path;

        logger.debug("assigned asset path: {} to id: {}", path, assigned_id);

        return assigned_id;
    }

    const char* get_custom_mod_file_path(int frm_id) {
        auto it = g_custom_paths.find(frm_id);
        if (it != g_custom_paths.end()) {
            return it->second.c_str();
        }
        return nullptr;
    }

    void clear() {
        g_custom_paths.clear();
        g_next_free_frm_id = ck::ids::frm::base;

        logger.debug("Registry cleared, next_frm_id: {}", g_next_free_frm_id);
    }

    bool is_ck_frm(int fid) {
        return ck::ids::is_ck_frm(fid);
    }
}

int ck_assets_register_path(const char* path) {
    return ck::assets::register_path(path);
}
