#include "system/rendering.h"
#include "game/map_edit.h"
#include "runtime/objects_registry/registry.h"
#include "runtime/mods.h"

#include "utils/log.h"
static constexpr logging::Context logger{"game/map_edit.cc"};

namespace {
void show_object(fallout::Object* object) {
  if (!ck::object::is_critter(object) && !ck::object::is_egg(object)) {
    ck::registry::deleted::remove(object);
  }
}

void hide_object(fallout::Object* object) {
  if (!ck::object::is_critter(object) && !ck::object::is_egg(object)) {
    ck::registry::deleted::add(object);
  }
}

void hide_if_exit_grid(fallout::Object* object) {
  if (ck::object::is_exit_grid(object)) {
    ck::registry::deleted::add(object);
  }
}
} // namespace

namespace ck::map::edit {
const int exit_grid_pid_first() {
 return ck::object::exit_grid_pid_first; 
}

const int exit_grid_pid_last() {
 return ck::object::exit_grid_pid_first; 
}

void toggle_visibility_in_rect(const HexRect& rect, bool visible) {
  auto action = visible ? &show_object : &hide_object;

  rect.for_each_tile([action](int tile) { ck::object::for_each_at(ck::map::elevation(), tile, action); });
}

void destroy_exit_grid_in_rect(const HexRect& rect) {
  if (!rect.is_valid()) {
    return;
  }

  rect.for_each_tile([](int tile) {
    ck::object::for_each_at(ck::map::elevation(), tile, &hide_if_exit_grid);
  });
}

void create_exit_grid_at_tile(int tile, int pid, const object::ExitGridParams& data) {
  fallout::Object* object = ck::object::create(pid);
  if (object == nullptr) {
    return;
  }

  if (!ck::object::set_location(object, tile, ck::map::elevation())) {
    return;
  }

  int object_id = ck::registry::created::add(object, nullptr, ck::mods::current_mod_id());
  if (object_id == -1) {
    logger.error("Couldn't create registry entry for created object: {}", ck::object::id(object));
    return;
  }

  ck::object::set_exit_grid_data(object, data);
}

void batch_tiles(const ck::map::edit::Tile* tiles, int count) {
  const char* mod_id_ptr = ck::mods::current_mod_id();
  if (count <= 0 || mod_id_ptr == nullptr || tiles == nullptr) return;

  for (int index = 0; index < count; ++index) {
    const auto& tile = tiles[index];
    ck_rendering_add_tile(tile.fid, tile.tile);
  }
}

void batch_blockers(const int* tiles, int count) {
  const char* mod_id_ptr = ck::mods::current_mod_id();
  if (count <= 0 || mod_id_ptr == nullptr || tiles == nullptr) return;

  for (int index = 0; index < count; ++index) {
    if (tiles[index] != -1) {
      ck_map_create_blocker_at(tiles[index]);
    }
  }
}

} // namespace ck::map::edit
