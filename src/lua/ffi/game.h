#pragma once

#include "game/common.h"

// GAME category calls
#include "ck_api.h"

namespace fallout {
  struct Object;
}

// Common
CK_API void monitor_print_message(const char *message);
CK_API void sound_play_sfx(const char *name);
CK_API bool object_float_msg(fallout::Object *object, const char *text, int msg_type = 1);
CK_API bool in_combat();
CK_API bool game_is_loading();
CK_API fallout::CombatState combat_state();
CK_API int loading_map_id();
CK_API int current_map_id();
CK_API int current_elevation();

// Time
CK_API int game_year();
CK_API int game_day();
CK_API int game_month();
CK_API int game_hour();
CK_API int game_time();

