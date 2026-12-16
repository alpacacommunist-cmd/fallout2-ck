#pragma once

#include "ck_api.h"
#include "geometry/geometry.h"

namespace ck::map::edit {
void toggle_visibility_in_rect(const HexRect& rect, bool visible);
}

CK_API int game_exit_grid_pid_first();
CK_API int game_exit_grid_pid_last();
