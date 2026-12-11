#pragma once

#include <vector>
#include <SDL.h>
#include <map>

enum class HexState { BLOCKER, WALKABLE, TRANSITION, SELECTED, CAMERA, CUSTOM };

struct DebugHexColor {
  unsigned char edge;
  unsigned char inner;
};

struct ckDebugHex {
  int tile;
  HexState state;
  DebugHexColor custom_color{0, 0};

  DebugHexColor color();
  void switch_to(HexState newState);
  void switch_to_custom(DebugHexColor color);
};

constexpr DebugHexColor ckdbgRED{135, 135};
constexpr DebugHexColor ckdbgGREEN{215, 215};
constexpr DebugHexColor ckdbgBLUE{105, 105};
constexpr DebugHexColor ckdbgYELLOW{58, 58};
constexpr DebugHexColor ckdbgWHITE{2, 2};

DebugHexColor state_color(HexState state, DebugHexColor custom);
SDL_Color state_color_sdl(HexState state, DebugHexColor custom);

void ck_debug_overlay_add_hex(int tile, HexState state);
void ck_debug_overlay_add_custom_hex(int tile, DebugHexColor color);
void ck_debug_overlay_remove_hex(int tile);
void ck_debug_overlay_clear_hexes_by_state(HexState state);
void ck_debug_overlay_clear_hexes();

namespace ck::debug::overlay {
ckDebugHex* get_hex(int tile);
std::vector<ckDebugHex*> selected_hexes();
const std::map<int, ckDebugHex>& all_hexes();
void clear_hexes();
}
