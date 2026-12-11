#ifndef CK_DEBUG_OVERLAY_RENDER_H
#define CK_DEBUG_OVERLAY_RENDER_H

#include "debug/hexes.h"
#include "debug/render_gpu.h"

namespace fallout {
    struct Rect;
}

void blit_debug_hex_colored(
    const unsigned char* src, int width, int height, int srcPitch,
    unsigned char* dest, int destX, int destY, int destPitch
);

namespace ck::debug::overlay {
  void draw_hexes(fallout::Rect* rect);
  void render_clear();
}

namespace ck::debug::overlay::gpu {
  bool enabled();
  void enabled(bool enabled);

  void sync_hex(const ckDebugHex& hex);
  void remove_hex(int tile);

  void visible(bool visible);
  void clear_batch();
}

#endif // CK_DEBUG_OVERLAY_RENDER_H
