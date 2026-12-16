#include "engine/objects.h"
#include "runtime/objects_registry/registry.h"
#include "game/map_edit.h"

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
} // namespace ck::map::edit
