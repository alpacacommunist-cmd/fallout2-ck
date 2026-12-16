#include "lua/ffi/game.h"
#include "game/time.h"
#include "game/dialogs.h"

using namespace ck::game;

// Common
bool game_float_message(fallout::Object* object, const char* text, int msg_type) {
  return common::object_float_msg(object, text, msg_type);
}

void game_print_message(const char* message) {
  common::print_monitor_message(message);
}

void game_play_sfx(const char* name) {
  if (name != nullptr) common::play_sfx(name);
}

bool game_in_combat() {
  return common::in_combat();
}

bool game_is_loading() {
  return common::game_is_loading();
}

int game_loading_map_id() {
  return common::loading_map_id();
}

fallout::CombatState game_combat_state() {
  return common::combat_state();
}

int game_map_id() {
  return common::current_map_id();
}

int game_elevation() {
  return common::current_elevation();
}

// Time
int game_time_year() {
  return ck::game::time::year();
}

int game_time_day() {
  return ck::game::time::day();
}

int game_time_month() {
  return ck::game::time::month();
}

int game_time_hour() {
  return ck::game::time::hour();
}

int game_time() {
  return ck::game::time::time();
}

// Dialogs
bool game_dialogs_init_ui() {
  return ck::game::dialogs::init_ui() != -1;
}

void game_dialogs_set_reply(const char* text) {
  ck::game::dialogs::set_reply(text);
}

void game_dialogs_add_option(const char* text, int reaction) {
  ck::game::dialogs::add_option(text, reaction);
}

int game_dialogs_go() {
  return ck::game::dialogs::go();
}

void game_dialogs_exit() {
  ck::game::dialogs::exit();
}

void game_dialogs_close_ui() {
  ck::game::dialogs::close_ui();
}

// Map edit
int game_exit_grid_pid_first() {
  return ck::map::edit::exit_grid_pid_first();
}

int game_exit_grid_pid_last() {
  return ck::map::edit::exit_grid_pid_last();
}

void game_toggle_visibility_in_rect(const HexRect& rect, bool visible) {
  ck::map::edit::toggle_visibility_in_rect(rect, visible);
}

void game_destroy_exit_grid_in_rect(const HexRect& rect) {
  ck::map::edit::destroy_exit_grid_in_rect(rect);
}

void game_create_exit_grid_at_tile(int tile, int pid, const ck::object::ExitGridParams& data) {
  ck::map::edit::create_exit_grid_at_tile(tile, pid, data);
}

void game_create_exit_grid_in_rect(const HexRect& rect, int pid, const ck::object::ExitGridParams& data) {
  ck::map::edit::create_exit_grid_in_rect(rect, pid, data);
}
