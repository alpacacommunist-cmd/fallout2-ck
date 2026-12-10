#include "debug/hexes.h"
#include "debug/render.h"
#include "system/common.h"

namespace overlay = ck::debug::overlay;

namespace fallout {
}

void ckDebugHex::switch_to(HexState new_state) {
  state = new_state;

  if (overlay::gpu_enabled()) ck_debug_overlay_sync_gpu_hex(*this);
}

void ckDebugHex::switch_to_custom(DebugHexColor color) {
  state = HexState::CUSTOM;
  custom_color = color;

  if (overlay::gpu_enabled()) ck_debug_overlay_sync_gpu_hex(*this);
}

DebugHexColor ckDebugHex::color() {
  return state_color(state, custom_color);
}

DebugHexColor state_color(HexState state, DebugHexColor custom) {
  switch (state) {
  case HexState::BLOCKER: return ckdbgRED;
  case HexState::WALKABLE: return ckdbgBLUE;
  case HexState::TRANSITION: return ckdbgYELLOW;
  case HexState::SELECTED: return ckdbgGREEN;
  case HexState::CAMERA: return ckdbgWHITE;
  case HexState::CUSTOM: return custom;
  }

  return ckdbgBLUE;
}

SDL_Color state_color_sdl(HexState state, DebugHexColor custom_color) {
  switch (state) {
  case HexState::BLOCKER: return {255, 45, 45, 245};     // bright red
  case HexState::WALKABLE: return {55, 145, 255, 245};   // bright blue
  case HexState::TRANSITION: return {255, 225, 30, 245}; // bright yellow
  case HexState::SELECTED: return {40, 245, 65, 245};    // bright green
  case HexState::CAMERA: return {255, 255, 255, 245};    // white
  case HexState::CUSTOM: return ck::system::common::palette_index_to_sdl(custom_color.edge, 220);
  }

  return {65, 135, 245, 220};
}

static std::map<int, ckDebugHex> hexes;

void ck_debug_overlay_add_hex(int tile, HexState state) {
    auto &hex = hexes[tile];
    hex = {tile, state, {0, 0}};

    if (overlay::gpu_enabled()) ck_debug_overlay_sync_gpu_hex(hex);
}

void ck_debug_overlay_add_custom_hex(int tile, DebugHexColor color) {
    auto &hex = hexes[tile];
    hex = {tile, HexState::CUSTOM, color};
    if (overlay::gpu_enabled()) ck_debug_overlay_sync_gpu_hex(hex);
}

void ck_debug_overlay_remove_hex(int tile) {
    hexes.erase(tile);
    if (hexes.erase(tile) > 0) {
        ck_debug_overlay_remove_gpu_hex(tile);
    }
}

void ck_debug_overlay_clear_hexes_by_state(HexState state) {
    for (auto it = hexes.begin(); it != hexes.end();) {
        if (it->second.state == state) {
            ck_debug_overlay_remove_gpu_hex(it->first);
            it = hexes.erase(it);
        } else {
            ++it;
        }
    }
}


ckDebugHex* ck_debug_overlay_find_hex(int tile) {
    auto it = hexes.find(tile);
    if (it != hexes.end()) return &(it->second);
    return nullptr;
}

std::vector<ckDebugHex*> ck_debug_overlay_selected_hexes() {
    std::vector<ckDebugHex*> result;
    for (auto& [tile, hex] : hexes)
        if (hex.state == HexState::SELECTED || hex.state == HexState::TRANSITION) result.push_back(&hex);
    return result;
}

const std::map<int, ckDebugHex>& ck_debug_overlay_get_all_hexes() {
    return hexes;
}

namespace ck::debug::overlay {

void clear_hexes() {
  hexes.clear();

  if (gpu_enabled()) clear_gpu_batch();
}

} // namespace ck::debug::overlay
