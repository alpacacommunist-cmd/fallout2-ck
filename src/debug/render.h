#ifndef CK_DEBUG_OVERLAY_RENDER_H
#define CK_DEBUG_OVERLAY_RENDER_H

#include "debug/hexes.h"
namespace fallout {
    struct Rect;
}

void blit_debug_hex_colored(
    const unsigned char* src, int width, int height, int srcPitch,
    unsigned char* dest, int destX, int destY, int destPitch
);

void ck_debug_overlay_remove_gpu_hex(int tile);
void ck_debug_overlay_sync_gpu_hex(const ckDebugHex& hex);
void ck_debug_overlay_set_gpu_visible(bool visible);

int ck_debug_overlay_build_interface_fid(int artId);

namespace ck::debug::overlay {
  bool gpu_enabled();
  void gpu_enabled(bool enabled);

  // Sets fallout2-ce's overlay batch visibility
  void set_gpu_visible(bool visible);
  // Clears hexes batch
  void clear_gpu_batch();

  // CPU hexes
  void draw_hexes(fallout::Rect* rect);

  void render_clear();
}

#endif // CK_DEBUG_OVERLAY_RENDER_H
