#pragma once

#include "ck_api.h"

CK_API bool system_add_mod(const char* mod_id);
CK_API bool system_drop_mod(const char* mod_id);
CK_API bool system_set_mod_context(const char* mod_id);
CK_API const char* system_current_mod_id();
CK_API bool system_reloading_mods();
CK_API void system_clear_resources_for_mod(const char* mod_id);
CK_API const char* system_mod_id();
CK_API bool system_game_is_loading();
// system mod_id (for global procs etc)
CK_API void system_load_game_slot(int slot);

// Log
CK_API void system_log(int level, int source, int style, const char* context, const char* message);
