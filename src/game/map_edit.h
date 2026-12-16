#pragma once

#include "geometry/geometry.h"
#include "engine/objects.h"

namespace ck::map::edit {
const int exit_grid_pid_first();
const int exit_grid_pid_last();

void toggle_visibility_in_rect(const HexRect& rect, bool visible);

void destroy_exit_grid_in_rect(const HexRect& rect);
void create_exit_grid_at_tile(int tile, int pid, const object::ExitGridParams& data);
void create_exit_grid_in_rect(const HexRect& rect, int pid, const object::ExitGridParams& data);
}

