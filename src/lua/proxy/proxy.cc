#include "lua/proxy/proxy.h"

#include <lua.hpp>
#include <array>

#include "utils/log.h"
static constexpr logging::Context logger{"lua/proxy/proxy.cc"};

lua_State* gLuaState = nullptr;

extern const char* g_current_mod_id;

namespace ck::proxy::detail {
    int bootstrap          = LUA_NOREF;
    int reload_mods        = LUA_NOREF;
    int emit               = LUA_NOREF;
    int emit_for_mod       = LUA_NOREF;
    int on_proc            = LUA_NOREF;
    int on_proto_proc      = LUA_NOREF;
    int on_map_update      = LUA_NOREF;
    int map_exit           = LUA_NOREF;
    int clear_registries   = LUA_NOREF;
    int critter_killed     = LUA_NOREF;
    int get_state_data     = LUA_NOREF;
    int send_proto_list    = LUA_NOREF;
    int receive_proto_list = LUA_NOREF;
    int state_sync_load    = LUA_NOREF;
    int state_sync_save    = LUA_NOREF;
    int knowledge_sync     = LUA_NOREF;
    int set_language       = LUA_NOREF;
}

struct LuaHookBinding { std::string_view module_name; std::string_view function_name; int* target_ref; };
const std::array<LuaHookBinding, 17> hooks = {{
	{ "ck.system.bootstrap",   "bootstrap",             &ck::proxy::detail::bootstrap },
	{ "ck.system.bootstrap",   "set_language",          &ck::proxy::detail::set_language },
    { "ck.system.loader",      "reload_mods",           &ck::proxy::detail::reload_mods },
	{ "ck.system.events",      "emit",                  &ck::proxy::detail::emit},
    // TODO: remove (dispatch through lua)
	{ "ck.system.events",      "emit_for_mod",          &ck::proxy::detail::emit_for_mod },
	{ "ck.system.events",      "on_proc",               &ck::proxy::detail::on_proc },
	{ "ck.system.events",      "on_proto_proc",         &ck::proxy::detail::on_proto_proc },
	{ "ck.system.events",      "on_map_update",         &ck::proxy::detail::on_map_update },
	{ "ck.system.events",      "map_exit",              &ck::proxy::detail::map_exit },
	{ "ck.system.events",      "clear_registries",      &ck::proxy::detail::clear_registries },
	{ "ck.system.events",      "critter_killed",        &ck::proxy::detail::critter_killed },
	{ "ck.fallout2.state",     "get_state_data",        &ck::proxy::detail::get_state_data },
	{ "ck.fallout2.state",     "send_proto_list",       &ck::proxy::detail::send_proto_list },
	{ "ck.fallout2.state",     "receive_proto_list",    &ck::proxy::detail::receive_proto_list },
	{ "ck.fallout2.state",     "sync_load",             &ck::proxy::detail::state_sync_load },
	{ "ck.fallout2.state",     "sync_save",             &ck::proxy::detail::state_sync_save },
	{ "ck.fallout2.knowledge", "sync",                  &ck::proxy::detail::knowledge_sync }
}};

static int cache_module_function(const char* module_name, const char* function_name) {
	lua_getglobal(gLuaState, "require");
	lua_pushstring(gLuaState, module_name);

	if (lua_pcall(gLuaState, 1, 1, 0) != LUA_OK) {
		logger.error("Failed to require module '{}': {}", module_name, lua_tostring(gLuaState, -1));
		lua_pop(gLuaState, 1);
		return LUA_NOREF;
	}

	lua_getfield(gLuaState, -1, function_name);
	if (!lua_isfunction(gLuaState, -1)) {
		logger.error("Function '{}' not found in module '{}'!", function_name, module_name);
		lua_pop(gLuaState, 2);
		return LUA_NOREF;
	}

	int ref = luaL_ref(gLuaState, LUA_REGISTRYINDEX);

	lua_pop(gLuaState, 1);
	return ref;
}

static void set_load_paths(std::string_view package_path) {
    // get package.path, add package_path
    lua_getglobal(gLuaState, "package");
    lua_getfield(gLuaState, -1, "path");
    std::string current_path = lua_tostring(gLuaState, -1);

    // "current_paths;package_path"
    current_path += ";";
    current_path += package_path;

    lua_pushstring(gLuaState, current_path.c_str());
    lua_setfield(gLuaState, -3, "path"); // writes back to package.path
    lua_pop(gLuaState, 2); // clear stack (package, old string)
}

namespace ck::proxy {
    LuaStackGuard::LuaStackGuard() {
        initial_top = gLuaState ? lua_gettop(gLuaState) : 0;
    }

    LuaStackGuard::~LuaStackGuard() {
        if (gLuaState) lua_settop(gLuaState, initial_top);
    }

    bool is_ready() { return gLuaState != nullptr; }

	void push_arg(int val)               { lua_pushinteger(gLuaState, val); }
	void push_arg(unsigned int val)      { lua_pushinteger(gLuaState, val); }
	void push_arg(double val)            { lua_pushnumber(gLuaState, val); }
	void push_arg(const char* val)       { lua_pushstring(gLuaState, val); }
	void push_arg(const std::string& val) { lua_pushstring(gLuaState, val.c_str()); }
	void push_arg(bool val)              { lua_pushboolean(gLuaState, val); }
    void push_arg(const void* val) {
        lua_pushlightuserdata(gLuaState, const_cast<void*>(val));
    }

	bool safe_pcall_with_traceback(int nargs, int nresults) {
		int func_idx = lua_gettop(gLuaState) - nargs;
		lua_getglobal(gLuaState, "debug");
		lua_getfield(gLuaState, -1, "traceback");
		lua_remove(gLuaState, -2);
		lua_insert(gLuaState, func_idx);

		int err_handler_idx = func_idx;
		int status = lua_pcall(gLuaState, nargs, nresults, err_handler_idx);
		lua_remove(gLuaState, err_handler_idx);
		return status == LUA_OK;
	}

	bool internal_call_start(int func_ref) {
		if (!gLuaState || func_ref == LUA_NOREF) return false;
		lua_rawgeti(gLuaState, LUA_REGISTRYINDEX, func_ref);
		return true;
	}

	bool internal_call_execute(int nargs, int nresults) {
		if (!safe_pcall_with_traceback(nargs, nresults)) {
			std::string error_msg = "Unknown Lua error";
			if (lua_isstring(gLuaState, -1)) error_msg = lua_tostring(gLuaState, -1);

			logger.error("Runtime error during Lua proxy execution:\n{}", error_msg);

			lua_pop(gLuaState, 1);
			return false;
		}

		return true;
	}

	template<typename T>
    static T internal_pop() {
        T res{};
        if constexpr (std::is_same_v<T, int>) res = static_cast<int>(lua_tointeger(gLuaState, -1));
        else if constexpr (std::is_same_v<T, bool>) res = lua_toboolean(gLuaState, -1);
        else if constexpr (std::is_same_v<T, std::string>) res = lua_isstring(gLuaState, -1) ? lua_tostring(gLuaState, -1) : "";

        lua_pop(gLuaState, 1);
        return res;
    }

	template<typename T>
	static T read_table_value(const char* key, T default_val) {
        if (!gLuaState || !lua_istable(gLuaState, -1)) return default_val;

        lua_getfield(gLuaState, -1, key);

        bool type_ok = false;
        if constexpr (std::is_same_v<T, int>)              type_ok = lua_isnumber(gLuaState, -1);
        else if constexpr (std::is_same_v<T, bool>)        type_ok = lua_isboolean(gLuaState, -1);
        else if constexpr (std::is_same_v<T, std::string>) type_ok = lua_isstring(gLuaState, -1);

        if (type_ok) return internal_pop<T>();

        lua_pop(gLuaState, 1);
        return default_val;
    }

	int         internal_pop_int()    { return internal_pop<int>(); }
	bool        internal_pop_bool()   { return internal_pop<bool>(); }
	std::string internal_pop_string() { return internal_pop<std::string>(); }

    int  read_table_int(const char* key, int default_val)   { return read_table_value<int>(key, default_val); }
    bool read_table_bool(const char* key, bool default_val) { return read_table_value<bool>(key, default_val); }
    std::string read_table_string(const char* key, const std::string& default_val) {
        return read_table_value<std::string>(key, default_val);
    }

    void init_lua_state(std::string_view package_path) {
        gLuaState = luaL_newstate();
        if (!gLuaState) {
            logger.error("Failed to initialize LuaJIT state!");
            return;
        }

        luaL_openlibs(gLuaState);
        set_load_paths(package_path);
    }

    void cache_functions() {
        for (const auto& hook : hooks) {
            *hook.target_ref = cache_module_function(hook.module_name.data(), hook.function_name.data());

            if (*hook.target_ref == LUA_NOREF) logger.error("Can't cache ref: {}.{}", hook.module_name, hook.function_name);
        }

        logger.info("successfully initialized and cached Lua hooks.");
    }

    void shutdown() {
        for (const auto& hook : hooks) {
            int* ref_ptr = hook.target_ref;

            if (*ref_ptr != LUA_NOREF) {
                luaL_unref(gLuaState, LUA_REGISTRYINDEX, *ref_ptr);
                *ref_ptr = LUA_NOREF;
            }
        }
    }

    // explicit function calls
    bool lua_proc(int lua_id, int proc_id, int param, const char* object_mod_id) {
        return execute_proxy_call<bool>(detail::on_proc, lua_id, proc_id, param, object_mod_id);
    }

    bool lua_proto_proc(int proc_id, int param, fallout::Object* object) {
        if (object == nullptr) {
            logger.warning("object is nullptr (proc_id: {}, param: {})", proc_id, param);
            return false;
        }

        return execute_proxy_call<bool>(detail::on_proto_proc, proc_id, param, object);
    }

    bool lua_critter_killed(fallout::Object* victim, fallout::Object* killer) {
        // In some cases there's no killer
        if (killer == nullptr) killer = victim;

        return execute_proxy_call<bool>(detail::critter_killed, victim, killer);
    }

    void lua_map_update(int ticks) {
        execute_proxy_call<bool>(detail::on_map_update, ticks);
    }

    void emit_global(const char* event_name, std::initializer_list<ProxyArg> args) {
		if (!internal_call_start(detail::emit)) return;

        push_arg(event_name);
		for (const auto& arg : args) std::visit([](const auto& val) { push_arg(val); }, arg);
		int total_args = 1 + args.size();

		if (!internal_call_execute(total_args, 0)) {
			std::string error_msg = lua_isstring(gLuaState, -1) ? lua_tostring(gLuaState, -1) : "Unknown error";
			logger.error("Error routing event '{}': {}", event_name, error_msg);
			lua_pop(gLuaState, 1);
		}
    }

}
