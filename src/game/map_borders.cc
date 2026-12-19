#include "game/common.h"
#include "game/map_borders.h"
#include "runtime/mods.h"
#include "engine/objects.h"

#include <unordered_map>
#include <vector>
#include <algorithm>

#include "utils/log.h"
static constexpr logging::Context logger{"src/map/ck_map_camera_borders.cc"};

namespace fallout {
void mapEdgeFree();
}

namespace {
//  map_id -> coordinates
std::unordered_map<int, ck::map::borders::Borders> camera_borders;

// mod_id -> map_id
std::unordered_map<const char*, std::vector<int>> mod_camera_borders;
}

namespace ck::map::borders {
void clear() {
  camera_borders.clear();
  mod_camera_borders.clear();

  logger.info("Camera borders registry cleared.");
}

void clear_for_mod(const char* mod_id) {
  if (mod_id == nullptr) return;

  auto it = mod_camera_borders.find(mod_id);
  if (it != mod_camera_borders.end()) {
    for (int map_id : it->second) {
      camera_borders.erase(map_id);
    }

    mod_camera_borders.erase(it);
    logger.info("Hot Reload: Cleared custom camera borders for mod '{}'", mod_id);
  }
}

bool has_borders_for_map(int map_id) {
  return camera_borders.find(map_id) != camera_borders.end();
}

bool is_camera_position_allowed(int tile) {
  int map_id = game::common::current_map_id();

  auto it = camera_borders.find(map_id);
  if (it == camera_borders.end()) {
    return true;
  }

  int tile_x = object::hex_grid_width - 1 - tile % object::hex_grid_width;
  int tile_y = tile / object::hex_grid_width;

  const auto& bounds = it->second;
  return tile_x >= bounds.left && tile_x <= bounds.right && tile_y >= bounds.top && tile_y <= bounds.bottom;
}

void set(int map_id, int top, int left, int right, int bottom) {
  const char* mod_id_ptr = ck::mods::current_mod_id();
  Borders borders;
  borders.top = top;
  borders.left = left;
  borders.right = right;
  borders.bottom = bottom;

  if (!borders.valid() || !mod_id_ptr) return;

  camera_borders[map_id] = borders;

  auto& map_list = mod_camera_borders[mod_id_ptr];
  if (std::find(map_list.begin(), map_list.end(), map_id) == map_list.end()) {
    map_list.push_back(map_id);
  }

  logger.debug("Registered borders for map {} (Mod: {}): T:{}, L:{}, R:{}, B:{}", map_id, mod_id_ptr,
      borders.top, borders.left, borders.right, borders.bottom);
}

Borders get(int map_id) {
  auto it = camera_borders.find(map_id);
  if (it != camera_borders.end()) {
    return it->second;
  }

  return Borders{};
}

bool present(int map_id) {
  return has_borders_for_map(map_id);
}
} // namespace ck::map::borders

void ck_map_clear_camera_borders() {
  ck::map::borders::clear();
}

