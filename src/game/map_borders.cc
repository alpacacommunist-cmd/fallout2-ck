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
std::unordered_map<int, ck::map::borders::Borders> _borders;

// mod_id -> map_id
std::unordered_map<const char*, std::vector<int>> _mod_borders;
}

namespace ck::map::borders {
void clear() {
  _borders.clear();
  _mod_borders.clear();

  logger.info("Camera borders registry cleared.");
}

void clear_for_mod(const char* mod_id) {
  if (mod_id == nullptr) return;

  auto it = _mod_borders.find(mod_id);
  if (it != _mod_borders.end()) {
    for (int map_id : it->second) {
      _borders.erase(map_id);
    }

    _mod_borders.erase(it);
    logger.info("Hot Reload: Cleared custom camera borders for mod '{}'", mod_id);
  }
}

bool has_borders_for_map(int map_id) {
  return _borders.find(map_id) != _borders.end();
}

bool is_camera_position_allowed(int tile) {
  int map_id = game::common::current_map_id();

  auto it = _borders.find(map_id);
  if (it == _borders.end()) {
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

  _borders[map_id] = borders;

  auto& map_list = _mod_borders[mod_id_ptr];
  if (std::find(map_list.begin(), map_list.end(), map_id) == map_list.end()) {
    map_list.push_back(map_id);
  }

  logger.debug("Registered borders for map {} (Mod: {}): T:{}, L:{}, R:{}, B:{}", map_id, mod_id_ptr,
      borders.top, borders.left, borders.right, borders.bottom);
}

Borders get(int map_id) {
  auto it = _borders.find(map_id);
  if (it != _borders.end()) {
    return it->second;
  }

  return Borders{};
}

bool present(int map_id) {
  return has_borders_for_map(map_id);
}
} // namespace ck::map::borders

