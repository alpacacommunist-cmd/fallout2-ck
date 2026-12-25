#include "lua/proxy/proxy.h"
#include "lua/proxy/state.h"
#include "runtime/mods.h"

#include <lua.hpp>
#include <functional>

#include "utils/log.h"
static constexpr logging::Context logger{"lua/proxy/state.cc"};

extern lua_State* gLuaState;

namespace ck::proxy::detail {
    extern int get_state_data;

    extern int state_load_file;
    extern int state_save_file;
}

namespace ck::proxy {
    template <typename T, typename... Args>
    T execute_proxy_call_custom_table(int func_ref, std::function<T()> parser, Args... args) {
        LuaStackGuard guard;
        T result{};

        if (!internal_call_start(func_ref)) return result;
        (push_arg(args), ...);
        if (!internal_call_execute(sizeof...(Args), 1)) return result;
        if (lua_istable(gLuaState, -1)) result = parser();

        return result;
    }

    ObjectState get_object_state(int map_id, const std::string &lua_tag) {
        auto parser = []() -> ObjectState {
            ObjectState object_state;
            object_state.tile = read_table_int("tile", -1);
            object_state.elevation = read_table_int("elevation", -1);
            object_state.hp = read_table_int("hp", -1);
            object_state.id = read_table_int("id", -1);
            object_state.rotation = read_table_int("rotation", -1);
            object_state.injuries = read_table_int("injuries", 0);

            return object_state;
        };

        const char* mod_id = ck::mods::current_mod_id();
        return execute_proxy_call_custom_table<ObjectState>(detail::get_state_data, parser, mod_id, map_id, lua_tag);
    }
}
