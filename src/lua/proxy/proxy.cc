#include "lua/proxy/proxy.h"

#include <lua.hpp>
#include <array>

#include "utils/log.h"
static constexpr logging::Context logger{"lua/proxy/proxy.cc"};

lua_State* lua_state = nullptr;

namespace ck::proxy::detail {
int bootstrap = LUA_NOREF;
int reload_mods = LUA_NOREF;
int emit = LUA_NOREF;
int on_proc = LUA_NOREF;
int on_proto_proc = LUA_NOREF;
int on_map_update = LUA_NOREF;
int map_exit = LUA_NOREF;
int clear_registries = LUA_NOREF;
int critter_killed = LUA_NOREF;
int get_state_data = LUA_NOREF;
int state_load_file = LUA_NOREF;
int state_save_file = LUA_NOREF;
int knowledge_sync = LUA_NOREF;
} // namespace ck::proxy::detail

struct LuaHookBinding {
  std::string_view module_name;
  std::string_view function_name;
  int* target_ref;
};
const std::array<LuaHookBinding, 13> hooks = {
    {{"ck.system.bootstrap", "bootstrap", &ck::proxy::detail::bootstrap},
     {"ck.system.loader", "reload_mods", &ck::proxy::detail::reload_mods},
     {"ck.system.events", "emit", &ck::proxy::detail::emit},
     {"ck.system.events", "on_proc", &ck::proxy::detail::on_proc},
     {"ck.system.events", "on_proto_proc", &ck::proxy::detail::on_proto_proc},
     {"ck.system.events", "on_map_update", &ck::proxy::detail::on_map_update},
     {"ck.system.events", "map_exit", &ck::proxy::detail::map_exit},
     {"ck.system.events", "clear_registries", &ck::proxy::detail::clear_registries},
     {"ck.system.events", "critter_killed", &ck::proxy::detail::critter_killed},
     {"ck.fallout2.state", "get_state_data", &ck::proxy::detail::get_state_data},
     {"ck.fallout2.state", "load_file", &ck::proxy::detail::state_load_file},
     {"ck.fallout2.state", "save_file", &ck::proxy::detail::state_save_file},
     {"ck.fallout2.knowledge", "sync", &ck::proxy::detail::knowledge_sync}}};

static int cache_module_function(const char* module_name, const char* function_name) {
  lua_getglobal(lua_state, "require");
  lua_pushstring(lua_state, module_name);

  if (lua_pcall(lua_state, 1, 1, 0) != LUA_OK) {
    logger.error("Failed to require module '{}': {}", module_name, lua_tostring(lua_state, -1));
    lua_pop(lua_state, 1);
    return LUA_NOREF;
  }

  lua_getfield(lua_state, -1, function_name);
  if (!lua_isfunction(lua_state, -1)) {
    logger.error("Function '{}' not found in module '{}'!", function_name, module_name);
    lua_pop(lua_state, 2);
    return LUA_NOREF;
  }

  int ref = luaL_ref(lua_state, LUA_REGISTRYINDEX);

  lua_pop(lua_state, 1);
  return ref;
}

static void set_load_paths(std::string_view package_path) {
  // get package.path, add package_path
  lua_getglobal(lua_state, "package");
  lua_getfield(lua_state, -1, "path");
  std::string current_path = lua_tostring(lua_state, -1);

  // "current_paths;package_path"
  current_path += ";";
  current_path += package_path;

  lua_pushstring(lua_state, current_path.c_str());
  lua_setfield(lua_state, -3, "path"); // writes back to package.path
  lua_pop(lua_state, 2);               // clear stack (package, old string)
}

namespace ck::proxy {
LuaStackGuard::LuaStackGuard() {
  initial_top = lua_state ? lua_gettop(lua_state) : 0;
}

LuaStackGuard::~LuaStackGuard() {
  if (lua_state) lua_settop(lua_state, initial_top);
}

bool is_ready() {
  return lua_state != nullptr;
}

void push_arg(int val) {
  lua_pushinteger(lua_state, val);
}
void push_arg(unsigned int val) {
  lua_pushinteger(lua_state, val);
}
void push_arg(double val) {
  lua_pushnumber(lua_state, val);
}
void push_arg(const char* val) {
  lua_pushstring(lua_state, val);
}
void push_arg(const std::string& val) {
  lua_pushstring(lua_state, val.c_str());
}
void push_arg(bool val) {
  lua_pushboolean(lua_state, val);
}
void push_arg(const void* val) {
  if (val == nullptr) {
    lua_pushnil(lua_state);
  } else {
    lua_pushlightuserdata(lua_state, const_cast<void*>(val));
  }
}

bool safe_pcall_with_traceback(int nargs, int nresults) {
  int func_idx = lua_gettop(lua_state) - nargs;
  lua_getglobal(lua_state, "debug");
  lua_getfield(lua_state, -1, "traceback");
  lua_remove(lua_state, -2);
  lua_insert(lua_state, func_idx);

  int err_handler_idx = func_idx;
  int status = lua_pcall(lua_state, nargs, nresults, err_handler_idx);
  lua_remove(lua_state, err_handler_idx);
  return status == LUA_OK;
}

bool internal_call_start(int func_ref) {
  if (!lua_state || func_ref == LUA_NOREF) return false;
  lua_rawgeti(lua_state, LUA_REGISTRYINDEX, func_ref);
  return true;
}

bool internal_call_execute(int nargs, int nresults) {
  if (!safe_pcall_with_traceback(nargs, nresults)) {
    std::string error_msg = "Unknown Lua error";
    if (lua_isstring(lua_state, -1)) error_msg = lua_tostring(lua_state, -1);

    logger.error("Runtime error during Lua proxy execution:\n{}", error_msg);

    lua_pop(lua_state, 1);
    return false;
  }

  return true;
}

template <typename T> static T internal_pop() {
  T res{};
  if constexpr (std::is_same_v<T, int>) res = static_cast<int>(lua_tointeger(lua_state, -1));
  else if constexpr (std::is_same_v<T, bool>) res = lua_toboolean(lua_state, -1);
  else if constexpr (std::is_same_v<T, std::string>)
    res = lua_isstring(lua_state, -1) ? lua_tostring(lua_state, -1) : "";

  lua_pop(lua_state, 1);
  return res;
}

template <typename T> static T read_table_value(const char* key, T default_val) {
  if (!lua_state || !lua_istable(lua_state, -1)) return default_val;

  lua_getfield(lua_state, -1, key);

  bool type_ok = false;
  if constexpr (std::is_same_v<T, int>) type_ok = lua_isnumber(lua_state, -1);
  else if constexpr (std::is_same_v<T, bool>) type_ok = lua_isboolean(lua_state, -1);
  else if constexpr (std::is_same_v<T, std::string>) type_ok = lua_isstring(lua_state, -1);

  if (type_ok) return internal_pop<T>();

  lua_pop(lua_state, 1);
  return default_val;
}

int internal_pop_int() {
  return internal_pop<int>();
}
bool internal_pop_bool() {
  return internal_pop<bool>();
}
std::string internal_pop_string() {
  return internal_pop<std::string>();
}

int read_table_int(const char* key, int default_val) {
  return read_table_value<int>(key, default_val);
}
bool read_table_bool(const char* key, bool default_val) {
  return read_table_value<bool>(key, default_val);
}
std::string read_table_string(const char* key, const std::string& default_val) {
  return read_table_value<std::string>(key, default_val);
}

void init_lua_state(std::string_view package_path) {
  lua_state = luaL_newstate();
  if (!lua_state) {
    logger.error("Failed to initialize LuaJIT state!");
    return;
  }

  luaL_openlibs(lua_state);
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
      luaL_unref(lua_state, LUA_REGISTRYINDEX, *ref_ptr);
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
  for (const auto& arg : args) {
    std::visit([](const auto& val) { push_arg(val); }, arg);
  }
  int total_args = 1 + args.size();

  if (!internal_call_execute(total_args, 0)) {
    std::string error_msg = lua_isstring(lua_state, -1) ? lua_tostring(lua_state, -1) : "Unknown error";
    logger.error("Error routing event '{}': {}", event_name, error_msg);
    lua_pop(lua_state, 1);
  }
}

} // namespace ck::proxy
