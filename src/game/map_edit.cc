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

template <typename Fn>
void for_each_valid_tile(std::span<const int> tiles, Fn&& fn) {
  if (tiles.empty() || ck::mods::current_mod_id() == nullptr) {
    return;
  }

  for (int tile : tiles) {
    if (tile != -1) {
      fn(tile);
    }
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

void batch_tiles(std::span<const Tile> tiles) {
  if (tiles.empty() || ck::mods::current_mod_id() == nullptr) {
    return;
  }

  for (const auto& tile : tiles) {
    ck::rendering::add_tile(tile.fid, tile.tile);
  }
}

void batch_blockers(std::span<const int> tiles) {
  for_each_valid_tile(tiles, [](int tile) {
    ck_map_create_blocker_at(tile);
  });
}

void batch_clear(std::span<const int> tiles) {
  for_each_valid_tile(tiles, [](int tile) {
    ck::object::remove_at(tile);
  });
}

void batch_roof_tiles(std::span<const Tile> tiles) {
  const char* mod_id_ptr = ck::mods::current_mod_id();
  if (tiles.empty() || mod_id_ptr == nullptr) return;

  gRoofTiles.reserve(gRoofTiles.size() + tiles.size());

  for (const auto& src : tiles) {
    CkTileInstance instance;
    instance.tile = src.tile;
    instance.fid = src.fid;
    instance.roof_block_id = src.roof_block_id;
    instance.flags = 0;
    instance.mod_id = mod_id_ptr;

    ck::rendering::register_tile_gpu(instance, true);
    gRoofTiles.push_back(instance);
  }

  std::sort(gRoofTiles.begin(), gRoofTiles.end(),
            [](const CkTileInstance& a, const CkTileInstance& b) { return a.tile < b.tile; });
}

void batch_scenery(std::span<const Scenery> scenery) {
  const char* mod_id_ptr = ck::mods::current_mod_id();
  if (scenery.empty() || mod_id_ptr == nullptr) return;

  gScenery.reserve(gScenery.size() + scenery.size());

  for (const auto& src : scenery) {
    CkSceneryInstance instance;
    instance.tile = src.tile;
    instance.fid = src.fid;
    instance.mod_id = mod_id_ptr;

    ck::rendering::register_scenery_gpu(instance, false);
    gScenery.push_back(instance);
  }

  std::sort(gScenery.begin(), gScenery.end(),
            [](const CkSceneryInstance& a, const CkSceneryInstance& b) { return a.tile < b.tile; });
}

} // namespace ck::map::edit
