#include <vector>
#include <unordered_set>

#include "utils/ck_ids.h"
#include "lua/proxy/proxy.h"
#include "runtime/mods.h"
#include "runtime/proto_registry/registry.h"
#include "game/common.h"

#include "utils/log.h"
static constexpr logging::Context logger{"src/ck_mods/ck_mods.cc"};

// LUA calls
namespace ck::proxy::detail {
    extern int reload_mods;
}

// Forward declaration for resource purge
namespace ck {
    // objects registry
    namespace registry {
        void clear_resources_for_mod(const char* target_mod_id);
    }
    // map/ck_map_camera_borders.cc
    namespace map::borders {
        void clear_for_mod(const char* mod_id);
    }
    // ck_rendering.cc
    namespace rendering {
        void clear_for_mod(const char* mod_id);
    }
}

namespace ck::mods {
    // Used for global proc/events
    static const char* _SYSTEM_MOD_ID = "__ck_system__";

    // Current mod id
    static const char* _current_mod_id = nullptr;

    // mod_id strings pool
    static std::unordered_set<std::string> g_immutable_string_pool;
    // mod_id pointers
    static std::vector<const char*> _active_mods;
    // mod reload in progress
    static bool g_reloading_mods = false;

    bool set_context(const char* mod_id) {
        // Means no context
        if (mod_id == nullptr) {
            _current_mod_id = nullptr;
            return true;
        }

        // MOD context
        const char* mod_id_ptr = ck::mods::ptr(mod_id);
        if (mod_id_ptr != nullptr) {
            _current_mod_id = mod_id_ptr;
            return true;
        }

        // Couldn't set context (context unknown)
        return false;
    }

    const char* system_mod_id() {
        return _SYSTEM_MOD_ID;
    }

    const char* current_mod_id() {
        return _current_mod_id;
    }

    const std::vector<const char*>& all() {
        return _active_mods;
    }

    const char* ptr(const char* mod_id) {
        auto it = g_immutable_string_pool.find(mod_id);
        if (it == g_immutable_string_pool.end()) {
            return nullptr;
        }

        return it->c_str();
    }

    bool reload() {
        if (ck::game::common::in_combat()) {
            ck::game::common::print_monitor_message("Disabled in combat");

            return false;
        }

        logger.info.banner("Reloading mods");

        g_reloading_mods = true;
        ck::proxy::execute_proxy_call<bool>(ck::proxy::detail::reload_mods);
        g_reloading_mods = false;

        return true;
    }

    bool reloading() {
        return g_reloading_mods;
    }

    bool add(const char* mod_id) {
        if (mod_id == nullptr) return false;

        auto [it, inserted] = g_immutable_string_pool.insert(mod_id);
        const char* permanent_ptr = it->c_str();

        for (const char* active_mod_ptr : _active_mods) {
            if (active_mod_ptr == permanent_ptr) {
                return false;
            }
        }

        _active_mods.push_back(permanent_ptr);
        return true;
    }

    bool drop(const char* mod_id) {
        if (mod_id == nullptr) return false;
        const char* mod_id_ptr = ptr(mod_id);

        bool removed = (std::erase(_active_mods, mod_id_ptr) > 0);

        removed ? logger.debug("Removed mod_id: {}", mod_id) : logger.error("Not found: {}", mod_id);
        return removed;
    }

    void clear_resources(const char *mod_id) {
        const char *mod_id_ptr = ck::mods::ptr(mod_id);

        ck::registry::clear_resources_for_mod(mod_id_ptr);
        ck::proto::registry::clear_for_mod(mod_id_ptr);
        ck::map::borders::clear_for_mod(mod_id_ptr);
        ck::rendering::clear_for_mod(mod_id_ptr);
        ck::ids::clear_for_mod(mod_id_ptr);
    }
}
