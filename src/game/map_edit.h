#pragma once

#include "utils/geometry.h"
#include "engine/objects.h"

namespace ck::map::edit {
// Received from LUA
struct Tile {
  int tile;
  int fid;
  int roof_block_id;
};

struct Scenery {
  int tile;
  int fid;
};

const int exit_grid_pid_first();
const int exit_grid_pid_last();

void toggle_visibility_in_rect(const HexRect& rect, bool visible);

void destroy_exit_grid_in_rect(const HexRect& rect);
void create_exit_grid_at_tile(int tile, int pid, const object::ExitGridParams& data);

// Custom Tiles/Scenery
void batch_tiles(std::span<const Tile> tiles);
void batch_roof_tiles(std::span<const Tile> tiles);
void batch_blockers(std::span<const int> tiles);
void batch_clear(std::span<const int> tiles);
void batch_scenery(std::span<const Scenery> scenery);
}

