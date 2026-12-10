#include "debug/hexes.h"
#include "debug/render.h"

namespace overlay = ck::debug::overlay;

namespace fallout {
unsigned char* directDrawGetPalette();
}

void ckDebugHex::switch_to(HexState newState) {
  state = newState;

  if (overlay::gpu_enabled()) ck_debug_overlay_sync_gpu_hex(*this);
}

void ckDebugHex::switch_to_custom(DebugHexColor color) {
  state = HexState::CUSTOM;
  customColor = color;

  if (overlay::gpu_enabled()) ck_debug_overlay_sync_gpu_hex(*this);
}

DebugHexColor ckDebugHex::color() {
  return state_color(state, customColor);
}

DebugHexColor state_color(HexState state, DebugHexColor custom) {
    switch (state) {
        case HexState::BLOCKER:    return ckdbgRED;
        case HexState::WALKABLE:   return ckdbgBLUE;
        case HexState::TRANSITION: return ckdbgYELLOW;
        case HexState::SELECTED:   return ckdbgGREEN;
        case HexState::CAMERA:     return ckdbgWHITE;
        case HexState::CUSTOM:     return custom;
    }
}

SDL_Color paletteIndexToSdlColor(unsigned char index, Uint8 alpha) {
    const unsigned char *pal = fallout::directDrawGetPalette();
    const unsigned char r6 = pal[index * 3 + 0];
    const unsigned char g6 = pal[index * 3 + 1];
    const unsigned char b6 = pal[index * 3 + 2];

    return SDL_Color {
        static_cast<Uint8>((r6 << 2) | (r6 >> 4)),
        static_cast<Uint8>((g6 << 2) | (g6 >> 4)),
        static_cast<Uint8>((b6 << 2) | (b6 >> 4)),
        alpha
    };
}

SDL_Color getDebugSdlColor(HexState state, DebugHexColor customColor) {
    switch (state) {
        case HexState::BLOCKER:    return { 255,  45,  45, 245 }; // bright red
        case HexState::WALKABLE:   return {  55, 145, 255, 245 }; // bright blue
        case HexState::TRANSITION: return { 255, 225,  30, 245 }; // bright yellow
        case HexState::SELECTED:   return {  40, 245,  65, 245 }; // bright green
        case HexState::CAMERA:     return { 255, 255, 255, 245 }; // white
        case HexState::CUSTOM:     return paletteIndexToSdlColor(customColor.edge, 220);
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
