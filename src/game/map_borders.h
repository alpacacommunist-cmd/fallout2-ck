#pragma once


namespace ck::map::borders {
struct Borders {
  int top = 0;
  int left = 0;
  int right = 0;
  int bottom = 0;

  bool valid() {
    return (top > 0 && left > 0 && right > 0 && bottom > 0);
  }
};

void clear();
void clear_for_mod();

bool has_borders_for_map(int map_id);
bool is_camera_position_allowed(int tile);

void set(int map_id, int top, int left, int right, int bottom);
Borders get(int map_id);
bool present(int map_id);
} // namespace ck::map::borders

void ck_map_clear_camera_borders();
