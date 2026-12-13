#include "debug/render.h"

#include <unordered_map>
#include <vector>

#include "fallout2-ce/tile.h"
#include "fallout2-ce/art.h"

#include "utils/log.h"
static constexpr logging::Context logger{"ck_debug_overlay.cc"};

namespace {
// #region COLORED_HEXES_CACHE {{{
// Colored hexes cache
// (colored original mouse HexCursor frm)
struct HexBuffer {
  std::vector<unsigned char> data;
  int width = 0;
  int height = 0;

  bool empty() const {
    return data.empty();
  }
};

std::unordered_map<int, HexBuffer> colors_cache;

const HexBuffer& get_or_create_colored_hex(unsigned char edge_color, unsigned char inner_color) {
  int color_key = (edge_color << 8) | inner_color;

  auto it = colors_cache.find(color_key);
  if (it != colors_cache.end()) {
    return it->second;
  }

  HexBuffer new_hex;
  fallout::FrmId cursor_frm = fallout::InterfaceFrameId::HexMouseCursor;
  fallout::Art* art = fallout::artLoad(cursor_frm.filePath());

  if (art != nullptr) {
    int frame = 0;
    int direction = 0;

    new_hex.width = fallout::artGetWidth(art, frame, fallout::Rotation(direction));
    new_hex.height = fallout::artGetHeight(art, frame, fallout::Rotation(direction));

    int size = new_hex.width * new_hex.height;
    new_hex.data.resize(size);

    unsigned char* pixels = fallout::artGetFrameData(art, frame, fallout::Rotation(direction));

    if (pixels != nullptr) {
      for (int index = 0; index < size; index++) {
        unsigned char pixel = pixels[index];

        if (pixel == 0)
          new_hex.data[index] = 0;
        else if (pixel > 150)
          new_hex.data[index] = edge_color;
        else
          new_hex.data[index] = inner_color;
      }
    }

    fallout::internal_free(art);
  }

  if (new_hex.empty()) {
    static const HexBuffer emptyBuffer;
    return emptyBuffer;
  }

  return colors_cache.emplace(color_key, std::move(new_hex)).first->second;
}

void blit_debug_hex_colored(const unsigned char* src, int width, int height, int src_pitch,
                            unsigned char* dest, int dest_x, int dest_y, int dest_pitch) {
  for (int y = 0; y < height; y++) {
    const unsigned char* src_row = src + (y * src_pitch);
    unsigned char* dest_row = dest + ((dest_y + y) * dest_pitch) + dest_x;

    for (int x = 0; x < width; x++) {
      unsigned char pixel = src_row[x];
      unsigned char mask = (pixel != 0) ? 0xFF : 0x00;

      // (CMOV)?
      dest_row[x] = (pixel & mask) | (dest_row[x] & ~mask);
    }
  }
}

void draw_hex(int x, int y, fallout::Rect* rect, unsigned char edge_color, unsigned char inner_color) {
  const HexBuffer& hex = get_or_create_colored_hex(edge_color, inner_color);
  if (hex.empty()) return;

  int width = hex.width;
  int height = hex.height;

  fallout::Rect art_rect;
  art_rect.left = x, art_rect.top = y, art_rect.right = x + width - 1, art_rect.bottom = y + height - 1;

  fallout::Rect intersection;
  if (fallout::rectIntersection(&art_rect, rect, &intersection) == -1) return;

  const unsigned char* src = hex.data.data();
  src += width * (intersection.top - y) + (intersection.left - x);

  blit_debug_hex_colored(src, rectGetWidth(&intersection), rectGetHeight(&intersection), width,
                         fallout::tileGetWindowBuffer(), intersection.left, intersection.top,
                         fallout::tileGetWindowPitch());
}

// #endregion }}}
} // namespace


namespace ck::debug::overlay {
void draw_hexes(fallout::Rect* rect) {
  if (gpu::enabled()) return;

  const auto& hexes = all_hexes();

  for (const auto& [tile, hex] : hexes) {
    int x, y;
    fallout::tileToScreenXY(hex.tile, &x, &y);

    DebugHexColor color = state_color(hex.state, hex.custom_color);

    draw_hex(x, y, rect, color.edge, color.inner);
  }
}

void render_clear() {
  if (gpu::enabled()) {
    gpu::clear_batch();
  } else {
    colors_cache.clear();
    fallout::tileWindowRefresh();
  }

  clear_hexes();
}
} // namespace ck::debug::overlay
