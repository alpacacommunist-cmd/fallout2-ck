#pragma once

#include "game/common.h"

// GAME category calls
#include "ck_api.h"

namespace fallout {
  struct Object;
}

// Common
CK_API bool game_float_message(fallout::Object *object, const char *text, int msg_type = 1);
CK_API void game_print_message(const char *message);
CK_API void game_play_sfx(const char *name);
CK_API bool game_in_combat();
CK_API bool game_is_loading();
CK_API fallout::CombatState game_combat_state();
CK_API int game_loading_map_id();
CK_API int game_map_id();
CK_API int game_elevation();

// Time
CK_API int game_year();
CK_API int game_day();
CK_API int game_month();
CK_API int game_hour();
CK_API int game_time();

