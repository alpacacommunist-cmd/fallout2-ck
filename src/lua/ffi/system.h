#pragma once

#include "ck_api.h"

CK_API bool system_add_mod(const char* mod_id);
CK_API bool system_drop_mod(const char* mod_id);
CK_API bool system_set_mod_context(const char* mod_id);
CK_API const char* system_current_mod_id();
CK_API bool system_reloading_mods();
CK_API void system_clear_resources_for_mod(const char* mod_id);
CK_API const char* system_mod_id(); // system mod_id (for global procs etc)
CK_API bool system_game_is_loading();
CK_API void system_load_game_slot(int slot);
CK_API void system_rendering_clear();
CK_API void system_rendering_refresh();

// Log
CK_API void system_log(int level, int source, int style, const char* context, const char* message);

// Encoding
CK_API size_t system_cp1251_to_utf8(const char* in_cp1251, char* out_utf8, size_t max_size);

// Language
CK_API const char* system_language();
CK_API void system_register_translation(const char* key, const char* value);
