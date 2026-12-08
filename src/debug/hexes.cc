#include "debug/hexes.h"
#include "debug/render.h"

void ckDebugHex::switch_to(HexState newState) {
    state = newState;
    ck_debug_overlay_sync_gpu_hex(*this);
}

void ckDebugHex::switch_to_custom(DebugHexColor color) {
    state = HexState::CUSTOM;
    customColor = color;
    ck_debug_overlay_sync_gpu_hex(*this);
}

static std::map<int, ckDebugHex> gPersistentHexes;

DebugHexColor ck_debug_get_color_for_state(HexState state) {
    switch (state) {
    case HexState::BLOCKER:    return ckdbgRED;
    case HexState::WALKABLE:   return ckdbgBLUE;
    case HexState::TRANSITION: return ckdbgYELLOW;
    case HexState::SELECTED:   return ckdbgGREEN;
    case HexState::CAMERA:     return ckdbgWHITE;
    }
    return ckdbgBLUE;
}

void ck_debug_overlay_add_hex(int tile, HexState state) {
    auto &hex = gPersistentHexes[tile];
    hex = {tile, state, {0, 0}};
    ck_debug_overlay_sync_gpu_hex(hex);
}

void ck_debug_overlay_add_custom_hex(int tile, DebugHexColor color) {
    auto &hex = gPersistentHexes[tile];
    hex = {tile, HexState::CUSTOM, color};
    ck_debug_overlay_sync_gpu_hex(hex);
}

void ck_debug_overlay_remove_hex(int tile) {
    gPersistentHexes.erase(tile);
    if (gPersistentHexes.erase(tile) > 0) {
        ck_debug_overlay_remove_gpu_hex(tile);
    }
}

void ck_debug_overlay_clear_hexes_by_state(HexState state) {
    for (auto it = gPersistentHexes.begin(); it != gPersistentHexes.end();) {
        if (it->second.state == state) {
            ck_debug_overlay_remove_gpu_hex(it->first);
            it = gPersistentHexes.erase(it);
        } else {
            ++it;
        }
    }
}

void ck_debug_overlay_clear_hexes() {
    gPersistentHexes.clear();
    ck_debug_overlay_clear_gpu_hexes();
}

ckDebugHex* ck_debug_overlay_find_hex(int tile) {
    auto it = gPersistentHexes.find(tile);
    if (it != gPersistentHexes.end()) return &(it->second);
    return nullptr;
}

std::vector<ckDebugHex*> ck_debug_overlay_selected_hexes() {
    std::vector<ckDebugHex*> result;
    for (auto& [tile, hex] : gPersistentHexes)
        if (hex.state == HexState::SELECTED || hex.state == HexState::TRANSITION) result.push_back(&hex);
    return result;
}

const std::map<int, ckDebugHex>& ck_debug_overlay_get_all_hexes() {
    return gPersistentHexes;
}
