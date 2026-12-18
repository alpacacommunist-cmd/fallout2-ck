#include "system/rendering.h"
#include "engine/maps.h"
#include "engine/objects.h"
#include "runtime/objects_registry/registry.h"
#include "runtime/mods.h"
#include "game/common.h"
#include "map/ck_map_camera_borders.h"

#include "utils/log.h"
static constexpr logging::Context logger{"ck_config_maps.cc"};

namespace fallout {
int squareTileFromTile(int tile);
Map mapGetCurrentMap();
} // namespace fallout

namespace {
static int square_tile_data_for_tile(int tile, int elevation) {
  if (!ck::game::common::hex_grid_tile_is_valid(tile) || elevation < 0 || elevation > 2) return -1;

  int square_tile = fallout::squareTileFromTile(tile);
  if (!ck::game::common::square_grid_tile_is_valid(square_tile)) return -1;

  return ck::game::common::square(elevation, square_tile);
}
} // namespace

namespace ck::map {
fallout::Map id() {
  return fallout::mapGetCurrentMap();
}

fallout::Map id(int id) {
  return static_cast<fallout::Map>(id);
}

fallout::MapElevation elevation() {
  return fallout::gElevation;
}

fallout::MapElevation elevation(int elevation) {
  return static_cast<fallout::MapElevation>(elevation);
}

// ref: [static void op_get_tile_fid(Program* program)]
int floor_fid_at_tile(int tile, int elevation) {
  int square_data = square_tile_data_for_tile(tile, elevation);
  int floor_index = square_data & 0x3FFF;

  return 0x04000000 | floor_index;
}

// ref: [static void op_get_tile_fid(Program* program)]
int roof_fid_at_tile(int tile, int elevation) {
  int square_data = square_tile_data_for_tile(tile, elevation);
  int roof_index = (square_data >> 16) & 0x3FFF;

  if (roof_index == 0) return -1;
  return 0x04000000 | roof_index; // just the fid
}

bool has_camera_borders(int map_index) {
  return ck::map::borders::has_borders_for_map(map_index);
}

bool camera_position_allowed(int tile) {
  return ck::map::borders::is_camera_position_allowed(tile);
}

int mvar(int index) {
  if (fallout::gMapLocalVars == nullptr || index < 0 || index >= fallout::gMapLocalVarsLength) return 0;
  return fallout::gMapLocalVars[index];
}

void set_mvar(int index, int value) {
  if (fallout::gMapLocalVars == nullptr || index < 0 || index >= fallout::gMapLocalVarsLength) return;
  fallout::gMapLocalVars[index] = value;
}

bool tile_is_blocked(int tile, int elevation) {
	fallout::Object* blocker = ck::object::blocker_at(tile, elevation);

	return blocker != nullptr;
}

int find_free_tile_around(int tile, int elevation) {
  const int radius = 3;

  int new_tile = -1;
  for (int direction = 0; direction < 6; direction++) {
    for (int distance = 1; distance <= radius; distance++) {
      int _tile = fallout::tileGetTileInDirection(tile, ck::object::rotation(direction), distance);

      if (!ck::object::hex_grid_tile_is_valid(_tile)) continue;
      if (ck::map::tile_is_blocked(_tile, elevation)) continue;

      new_tile = _tile;
    }
  }

  return new_tile;
}
} // namespace ck::map

void ck_map_add_scenery(int fid, int tile) {
  ck::rendering::add_scenery(fid, tile, ck::rendering::Layer::Floor, 0);
}

void ck_map_add_tile(int fid, int tile) {
  ck::rendering::add_tile(fid, tile);
}

void ck_map_add_roof_scenery(int fid, int tile, int offset_y) {
  ck::rendering::add_scenery(fid, tile, ck::rendering::Layer::Roof, offset_y);
}

void ck_map_add_roof_tile(int fid, int tile, int roof_block_id) {
  ck::rendering::add_tile_roof(fid, tile, roof_block_id);
}

// FFI
void ck_map_add_scenery_fid(int fid, int tile) { ck_map_add_scenery(fid, tile); }
void ck_map_add_roof_scenery_fid(int fid, int tile, int offset_y) { ck_map_add_roof_scenery(fid, tile, offset_y); }

void ck_map_add_tile_fid(int fid, int tile) { ck_map_add_tile(fid, tile); }
void ck_map_add_roof_tile_fid(int fid, int tile, int roof_block_id ) { ck_map_add_roof_tile(fid, tile, roof_block_id); }

int ck_map_register_object(int pid, int tile) {
    fallout::Object* object = ck::object::create(pid);

    if (object == nullptr) return -1;
    if (!ck::object::set_location(object, tile, ck::map::elevation())) return -1;

    int object_id = ck::registry::created::add(object, nullptr, ck::mods::current_mod_id());
    return object_id;
}

int ck_map_create_blocker_at(int tile) {
    fallout::Object* object = ck::object::create(ck::object::blocker_pid);

    if (object == nullptr) return -1;
    if (!ck::object::set_location(object, tile, ck::map::elevation())) return -1;

    int object_id = ck::registry::created::add(object, nullptr, ck::mods::current_mod_id());
    return object_id;
}

int map_get_mvar(int index) {
  return ck::map::mvar(index);
}

void map_set_mvar(int index, int value) {
  ck::map::set_mvar(index, value);
}

bool ck_tile_is_blocked(int tile, int elevation) { return ck::map::tile_is_blocked(tile, elevation); }
