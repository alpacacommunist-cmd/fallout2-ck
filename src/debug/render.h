#pragma once

#include "debug/hexes.h"

namespace fallout {
  struct Rect;
}

namespace ck::debug::overlay {
void draw_hexes(fallout::Rect* rect);
void render_clear();
} // namespace ck::debug::overlay

namespace ck::debug::overlay::gpu {
bool enabled();
void enabled(bool enabled);

void sync_hex(const DebugHex& hex);
void remove_hex(int tile);

void visible(bool visible);
void clear_batch();
} // namespace ck::debug::overlay::gpu

