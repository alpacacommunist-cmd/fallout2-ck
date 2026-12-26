#include "lua/ffi/system.h"
#include "runtime/mods.h"
#include "system/rendering.h"
#include "system/encoding.h"
#include "system/common.h"
#include "system/i18n.h"

namespace fallout {
// loadsave.cc
int ck_load_game_slot(int slot);
} // namespace fallout

bool system_add_mod(const char* mod_id) {
  return ck::mods::add(mod_id);
}

bool system_drop_mod(const char* mod_id) {
  return ck::mods::drop(mod_id);
}

bool system_set_mod_context(const char* mod_id) {
  return ck::mods::set_context(mod_id);
}

const char* system_current_mod_id() {
  return ck::mods::current_mod_id();
}

bool system_reloading_mods() {
  return ck::mods::reloading();
}

void system_clear_resources_for_mod(const char* mod_id) {
  return ck::mods::clear_resources(mod_id);
}

const char* sytem_mod_id() {
  return ck::mods::system_mod_id();
}

void system_load_game_slot(int slot) {
  fallout::ck_load_game_slot(slot);
}

void system_rendering_refresh() {
  ck::rendering::refresh();
}

void system_rendering_clear() {
  ck::rendering::clear();
}

void system_log(int level, int source, int style, const char* context, const char* message) {
  logging::detail::render_log(static_cast<logging::Level>(level), static_cast<logging::Source>(source),
                              static_cast<logging::Style>(style), context ? context : "", message ? message : "");
}

size_t system_cp1251_to_utf8(const char* in_cp1251, char* out_utf8, size_t max_size) {
  return ck::system::encoding::cp1251_to_utf8(in_cp1251, out_utf8, max_size);
}

const char* system_language() {
  return ck::system::common::language();
}

void system_register_translation(const char* key, const char* value) {
  return ck::i18n::register_string(key, value);
}
