#include "engine/objects.h"
#include "geometry/geometry.h"
#include "geometry/landscape.h"
#include "runtime/mods.h"
#include "runtime/objects_registry/registry.h"

#include "fallout2-ce/proto_types.h"

#include "utils/log.h"
static constexpr logging::Context logger{"geometry/landscape.cc"};

// FFI

void ck_landscape_destroy_exit_grid_in_rect(int left, int right, int top, int bottom) {
  std::vector<int> tiles = {left, right, top, bottom};
  HexRect rect = geometry_build_rect_from_points(tiles);
  if (!rect.is_valid()) return;

  rect.for_each_tile([](int tile) {
    fallout::Object* object = fallout::objectFindFirstAtLocation(ck::map::elevation(), tile);
    while (object != nullptr) {
      fallout::Object* next_object = fallout::objectFindNextAtLocation();

      if (ck::object::is_exit_grid(object)) {
        ck::registry::deleted::add(object);
      }
      object = next_object;
    }
  });
}

void ck_landscape_create_exit_grid_in_rect(int t1, int t2, int t3, int t4, int pid, CKExitGridData data) {
  std::vector<int> tiles = {t1, t2, t3, t4};
  HexRect rect = geometry_build_rect_from_points(tiles);

  if (!rect.is_valid()) return;

  rect.for_each_tile([pid, &data](int tile) {
    fallout::Object* object = ck::object::create(pid);

    if (object == nullptr) return;
    if (!ck::object::set_location(object, tile, ck::map::elevation())) return;

    int object_id = ck::registry::created::add(object, nullptr, ck::mods::current_mod_id());

    if (object_id != -1) {
      object->data.misc.tile = data.target_tile;
      object->data.misc.map = ck::map::id(data.target_map);
      object->data.misc.elevation = ck::map::elevation(data.target_elevation);
      object->data.misc.rotation = ck::object::rotation(data.target_rotation);
    } else {
      logger.error("Couldn't created registry entry for created object: {}", object->pid);
    }
  });
}

void ck_landscape_create_exit_grid_at_tile(int tile, int pid, const CKExitGridData* data) {
  if (data == nullptr) return;

  fallout::Object* object = ck::object::create(pid);

  if (object == nullptr) return;
  if (!ck::object::set_location(object, tile, ck::map::elevation())) return;

  int object_id = ck::registry::created::add(object, nullptr, ck::mods::current_mod_id());

  if (object_id != -1) {
    object->data.misc.tile = data->target_tile;
    object->data.misc.map = ck::map::id(data->target_map);
    object->data.misc.elevation = ck::map::elevation(data->target_elevation);
    object->data.misc.rotation = ck::object::rotation(data->target_rotation);
  }
}
