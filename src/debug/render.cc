#include "debug/render.h"

#include <unordered_map>
#include <vector>

#include "fallout2-ce/tile.h"
#include "fallout2-ce/art.h"
#include "fallout2-ce/experimental/hw_sdl/overlay_batch.h"
#include "fallout2-ce/experimental/hw_sdl/gpu.h"

#include "log.h"
static constexpr logging::Context logger{"ck_debug_overlay.cc"};

namespace {
    using namespace fallout::hwSdl::overlay;

    OverlayBatchId debug_hex_batch = kInvalidBatchId;
    std::unordered_map<int, OverlaySpriteId> debug_hex_gpu_ids;

    OverlayBatchId ensure_debug_batch()
    {
        if (debug_hex_batch == fallout::hwSdl::overlay::kInvalidBatchId) {
            debug_hex_batch = fallout::hwSdl::overlay::createBatch(RenderStage::PostFloor);
        }
        return debug_hex_batch;
    }

    int debug_hex_raw_fid = -1;
}

struct HexBuffer {
    std::vector<unsigned char> data;
    int width = 0;
    int height = 0;

    bool empty() const { return data.empty(); }
};

static std::unordered_map<int, HexBuffer> precolored_hexes_cache;

static const HexBuffer& get_or_create_colored_hex(unsigned char edgeColor, unsigned char innerColor) {
    int colorKey = (edgeColor << 8) | innerColor;

    // search cache
    auto it = precolored_hexes_cache.find(colorKey);
    if (it != precolored_hexes_cache.end()) {
        return it->second;
    }

    // new buffer if nothing found in cache
    HexBuffer new_hex;
    fallout::FrmId cursor_frm = fallout::InterfaceFrameId::HexMouseCursor;
    fallout::Art* art = fallout::artLoad(cursor_frm.filePath());

    if (art != nullptr) {
        int frameNum = 0;
        int direction = 0;

        new_hex.width = fallout::artGetWidth(art, frameNum, fallout::Rotation(direction));
        new_hex.height = fallout::artGetHeight(art, frameNum, fallout::Rotation(direction));

        int size = new_hex.width * new_hex.height;
        new_hex.data.resize(size);

        unsigned char *pixels = fallout::artGetFrameData(art, frameNum, fallout::Rotation(direction));

        if (pixels != nullptr) {
            for (int i = 0; i < size; i++) {
                unsigned char pixel = pixels[i];
                if (pixel == 0) new_hex.data[i] = 0;
                else if (pixel > 150) new_hex.data[i] = edgeColor;
                else new_hex.data[i] = innerColor;
            }
        }

        fallout::internal_free(art);
    }

    if (new_hex.empty()) {
        static const HexBuffer emptyBuffer;
        return emptyBuffer;
    }

    return precolored_hexes_cache.emplace(colorKey, std::move(new_hex)).first->second;
}

// TODO: move to /gpu
int get_or_register_base_hex() {
    if (debug_hex_raw_fid != -1 && isRawSpriteValid(debug_hex_raw_fid)) {
        return debug_hex_raw_fid;
    }

    fallout::FrmId cursor_frm = fallout::InterfaceFrameId::HexMouseCursor;
    fallout::Art* art = fallout::artLoad(cursor_frm.filePath());
    if (art == nullptr) {
        return -1;
    }

    const int width = fallout::artGetWidth(art, 0, fallout::ROTATION_NE);
    const int height = fallout::artGetHeight(art, 0, fallout::ROTATION_NE);
    const unsigned char* pixels = fallout::artGetFrameData(art, 0, fallout::ROTATION_NE);

    int fid = -1;
    if (pixels != nullptr && width > 0 && height > 0) {
        std::vector<uint32_t> argb(static_cast<size_t>(width) * height, 0x00000000u);
        for (int i = 0; i < width * height; ++i) {
            const unsigned char p = pixels[i];
            if (p == 0) {
                argb[i] = 0x00000000u; // transparent background
            } else if (p > 150) {
                argb[i] = 0xFFFFFFFFu; // white edge
            } else {
                argb[i] = 0xD8FFFFFFu; // inner (100% white, ~85% non-transparency)
            }
        }

        fid = registerRawArgbSprite(argb.data(), width, height);
    }

    fallout::internal_free(art);
    debug_hex_raw_fid = fid;

    return fid;
}

void blit_debug_hex_colored(const unsigned char* src, int width, int height, int srcPitch,
        unsigned char* dest, int destX, int destY, int destPitch) {
    for (int y = 0; y < height; y++) {
        const unsigned char* srcRow = src + (y * srcPitch);
        unsigned char* destRow = dest + ((destY + y) * destPitch) + destX;

        for (int x = 0; x < width; x++) {
            unsigned char pixel = srcRow[x];
            unsigned char mask = (pixel != 0) ? 0xFF : 0x00;

            // (CMOV)?
            destRow[x] = (pixel & mask) | (destRow[x] & ~mask);
        }
    }
}

static void draw_misc_art(int x, int y, fallout::Rect* rect,
                          unsigned char edgeColor, unsigned char innerColor) {
     const HexBuffer& hex = get_or_create_colored_hex(edgeColor, innerColor);
     if (hex.empty()) return;

     int width = hex.width;
     int height = hex.height;

     fallout::Rect artRect;
     artRect.left = x, artRect.top = y, artRect.right = x + width - 1, artRect.bottom = y + height - 1;

     fallout::Rect intersection;
     if (fallout::rectIntersection(&artRect, rect, &intersection) == -1) return;

     const unsigned char* src = hex.data.data();
     src += width * (intersection.top - y) + (intersection.left - x);

     blit_debug_hex_colored(src, rectGetWidth(&intersection), rectGetHeight(&intersection),
              width, fallout::tileGetWindowBuffer(), intersection.left, intersection.top,
              fallout::tileGetWindowPitch());
}

void ck_debug_overlay_sync_gpu_hex(const ckDebugHex& hex)
{
    if (!fallout::hwSdl::gpu::enabled()) {
        return;
    }

    const int fid = get_or_register_base_hex();
    if (fid == -1) {
        return;
    }

    OverlaySpriteDesc desc;
    desc.fid = fid;
    desc.tile = hex.tile;
    desc.anchor = AnchorMode::TileTopLeft;
    desc.useWorldLight = false;
    desc.tint = getDebugSdlColor(hex.state, hex.customColor);

    const OverlayBatchId batch = ensure_debug_batch();
    auto it = debug_hex_gpu_ids.find(hex.tile);
    if (it != debug_hex_gpu_ids.end()) {
        fallout::hwSdl::overlay::updateSprite(batch, it->second, desc);
    } else {
        debug_hex_gpu_ids[hex.tile] = fallout::hwSdl::overlay::addSprite(batch, desc);
    }
}

void ck_debug_overlay_remove_gpu_hex(int tile)
{
    auto it = debug_hex_gpu_ids.find(tile);
    if (it != debug_hex_gpu_ids.end()) {
        if (debug_hex_batch != kInvalidBatchId) {
            removeSprite(debug_hex_batch, it->second);
        }
        debug_hex_gpu_ids.erase(it);
    }
}

void ck_debug_overlay_set_gpu_visible(bool visible)
{
    if (debug_hex_batch != fallout::hwSdl::overlay::kInvalidBatchId) {
        fallout::hwSdl::overlay::setBatchVisible(debug_hex_batch, visible);
    }
}

void ck_debug_overlay_persistent_hexes(fallout::Rect* rect) {
    if (fallout::hwSdl::gpu::enabled()) {
        return;
    }

    const auto& hexes = ck_debug_overlay_get_all_hexes();

    for (const auto& [tile, hex] : hexes) {
        int screenX, screenY;
        fallout::tileToScreenXY(hex.tile, &screenX, &screenY);

        DebugHexColor color = (hex.state == HexState::CUSTOM)
                              ? hex.customColor
                              : ck_debug_get_color_for_state(hex.state, hex.customColor);

        draw_misc_art(screenX, screenY, rect, color.edge, color.inner);
    }
}

void ck_debug_overlay_clear_gpu_hexes()
{
    if (!fallout::hwSdl::gpu::enabled()) return;

    debug_hex_gpu_ids.clear();
    if (debug_hex_batch != fallout::hwSdl::overlay::kInvalidBatchId) {
        fallout::hwSdl::overlay::clearBatch(debug_hex_batch);
    }

    debug_hex_raw_fid = -1;
}

namespace ck::debug::overlay {

void render_clear() {
  ck_debug_overlay_clear_hexes();
  precolored_hexes_cache.clear();

  if (!fallout::hwSdl::gpu::enabled()) {
    fallout::tileWindowRefresh();
  }
}

} // namespace ck::debug::overlay
