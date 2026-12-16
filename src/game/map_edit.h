#pragma once

#include "geometry/geometry.h"

namespace ck::map::edit {
const int exit_grid_pid_first();
const int exit_grid_pid_last();

void toggle_visibility_in_rect(const HexRect& rect, bool visible);
}

