#ifndef CK_LUA_PROXY_H
#define CK_LUA_PROXY_H

#include <string>

void ck_lua_proxy_init();
void ck_lua_proxy_shutdown();

namespace fallout {
    struct Object;
}

namespace ck::proxy {
	bool is_ready();

	void push_arg(int val);
	void push_arg(unsigned int val);
	void push_arg(double val);
	void push_arg(const char* val);
	void push_arg(const std::string& val);
	void push_arg(bool val);
    void push_arg(const void* val);

	bool safe_pcall_with_traceback(int nargs, int nresults);

	int         internal_pop_int();
	bool        internal_pop_bool();
	std::string internal_pop_string();

	int         read_table_int(const char* key, int default_val = -1);
	bool        read_table_bool(const char* key, bool default_val = false);
	std::string read_table_string(const char* key, const std::string& default_val = "");

	struct LuaStackGuard {
		int initial_top;
		LuaStackGuard();
		~LuaStackGuard();

		LuaStackGuard(const LuaStackGuard&) = delete;
		LuaStackGuard& operator=(const LuaStackGuard&) = delete;
	};

	bool internal_call_start(int func_ref);
	bool internal_call_execute(int nargs, int nresults);

	template<typename ReturnType, typename... Args>
	ReturnType execute_proxy_call(int func_ref, Args... args) {
		LuaStackGuard guard;
		if (!internal_call_start(func_ref)) return ReturnType{};

		(push_arg(args), ...);

		int total_args = sizeof...(Args);
		if (!internal_call_execute(total_args, 1)) {
			return ReturnType{};
		}

		ReturnType result{};
		if constexpr (std::is_same_v<ReturnType, int>) {
			result = internal_pop_int();
		} else if constexpr (std::is_same_v<ReturnType, bool>) {
			result = internal_pop_bool();
		} else if constexpr (std::is_same_v<ReturnType, std::string>) {
			result = internal_pop_string();
		}

		return result;
	}

    void init_lua_state(std::string_view package_path);
    void cache_functions();
    void shutdown();

	bool lua_proc(int lua_id, int proc_id, int param, const char* object_mod_id);
	bool lua_proto_proc(int proc_id, int param, fallout::Object* object);
    bool lua_critter_killed(fallout::Object* victim, fallout::Object* killer);
    void lua_map_update(int ticks);

    using ProxyArg = std::variant<int, unsigned int, double, const char*, std::string, bool, fallout::Object*>;
    void emit_global(const char* event_name, std::initializer_list<ProxyArg> args);

	template<typename... Args>
    void emit(const char* event_name, Args... args) {
		LuaStackGuard stack_guard;
		emit_global(event_name, { ProxyArg(args)... });
    }
}

#endif
