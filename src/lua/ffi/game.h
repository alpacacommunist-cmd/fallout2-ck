#pragma once

#include "game/common.h"
#include "game/map_edit.h"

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
CK_API int game_time_year();
CK_API int game_time_day();
CK_API int game_time_month();
CK_API int game_time_hour();
CK_API int game_time();

// Dialogs
CK_API bool game_dialogs_init_ui();
CK_API void game_dialogs_set_reply(const char* text);
CK_API void game_dialogs_add_option(const char* text, int reaction);
CK_API int game_dialogs_go();
CK_API void game_dialogs_exit();
CK_API void game_dialogs_close_ui();

// Map Edit
CK_API int game_exit_grid_pid_first();
CK_API int game_exit_grid_pid_last();
CK_API void game_destroy_exit_grid_in_rect(int left, int top, int right, int bottom);
CK_API void game_create_exit_grid_at_tile(int tile, int pid, const ck::object::ExitGridParams* data);

CK_API void game_batch_tiles(const ck::map::edit::Tile* tiles, int count);
CK_API void game_batch_roof_tiles(const ck::map::edit::Tile* tiles, int count);
CK_API void game_batch_blockers(const int* tiles, int count);
CK_API void game_batch_clear(const int* tiles, int count);
CK_API void game_batch_scenery(const ck::map::edit::Scenery* tiles, int count);
// Map Borders
CK_API void game_set_map_borders(int map_id, int top, int left, int right, int bottom);
CK_API void game_clear_map_borders();
// Actions
CK_API bool game_actions_open(fallout::Object* object);
CK_API bool game_actions_close(fallout::Object* object);
CK_API bool game_actions_is_open(fallout::Object* object);
CK_API bool game_actions_lock(fallout::Object* object);
CK_API bool game_actions_unlock(fallout::Object* object);
CK_API bool game_actions_is_locked(fallout::Object* object);
CK_API bool game_actions_jam_lock(fallout::Object* object);
CK_API bool game_actions_unjam_lock(fallout::Object* object);
