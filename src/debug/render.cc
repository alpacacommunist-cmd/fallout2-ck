#include "debug/render.h"

#include <unordered_map>
#include <vector>
#include <cstring>

#include "fallout2-ce/tile.h"
#include "fallout2-ce/art.h"
#include "fallout2-ce/experimental/hw_sdl/overlay_batch.h"
#include "fallout2-ce/experimental/hw_sdl/gpu.h"

#include "log.h"
static constexpr logging::Context logger{"ck_debug_overlay.cc"};

namespace fallout {
    unsigned char* directDrawGetPalette();
}

namespace {
    using namespace fallout::hwSdl::overlay;

    OverlayBatchId gDebugHexBatch = kInvalidBatchId;
    std::unordered_map<int, OverlaySpriteId> gDebugHexGpuIds;
    std::unordered_map<int, int> gGpuHexSpriteIds;

    OverlayBatchId ensureDebugBatch()
    {
        if (gDebugHexBatch == kInvalidBatchId) {
            gDebugHexBatch = createBatch(RenderStage::PostFloor);
        }
        return gDebugHexBatch;
    }

}

struct HexBuffer {
    std::vector<unsigned char> data;
    int width = 0;
    int height = 0;

    bool empty() const { return data.empty(); }
};

static std::unordered_map<int, HexBuffer> gPrecoloredCache;

static const HexBuffer& get_or_create_colored_hex(unsigned char edgeColor, unsigned char innerColor) {
    int colorKey = (edgeColor << 8) | innerColor;

    // search cache
    auto it = gPrecoloredCache.find(colorKey);
    if (it != gPrecoloredCache.end()) {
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

    return gPrecoloredCache.emplace(colorKey, std::move(new_hex)).first->second;
}

int get_or_register_gpu_hex_fid(unsigned char edgeColor, unsigned char innerColor) {
    const int colorKey = (edgeColor << 8) | innerColor;
    auto it = gGpuHexSpriteIds.find(colorKey);
    if (it != gGpuHexSpriteIds.end()) return it->second;

    const HexBuffer &hex = get_or_create_colored_hex(edgeColor, innerColor);
    if (hex.empty()) { return -1; }

    const int rawFid = registerRawSprite(hex.data.data(), hex.width, hex.height);
    if (rawFid != -1) { gGpuHexSpriteIds[colorKey] = rawFid; }
    return rawFid;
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

    const DebugHexColor color = (hex.state == HexState::CUSTOM)
        ? hex.customColor
        : ck_debug_get_color_for_state(hex.state);

    const int fid = get_or_register_gpu_hex_fid(color.edge, color.inner);
    if (fid == -1) {
        return;
    }

    OverlaySpriteDesc desc;
    desc.fid = fid;
    desc.tile = hex.tile;
    desc.anchor = AnchorMode::TileTopLeft;
    desc.useWorldLight = false;
    // white tint (pixels colored already)
    desc.tint = { 255, 255, 255, 210 };

    const OverlayBatchId batch = ensureDebugBatch();
    auto it = gDebugHexGpuIds.find(hex.tile);
    if (it != gDebugHexGpuIds.end()) {
        updateSprite(batch, it->second, desc);
    } else {
        gDebugHexGpuIds[hex.tile] = addSprite(batch, desc);
    }
}

void ck_debug_overlay_remove_gpu_hex(int tile)
{
    auto it = gDebugHexGpuIds.find(tile);
    if (it != gDebugHexGpuIds.end()) {
        if (gDebugHexBatch != kInvalidBatchId) {
            removeSprite(gDebugHexBatch, it->second);
        }
        gDebugHexGpuIds.erase(it);
    }
}

void ck_debug_overlay_set_gpu_visible(bool visible)
{
    if (gDebugHexBatch != fallout::hwSdl::overlay::kInvalidBatchId) {
        fallout::hwSdl::overlay::setBatchVisible(gDebugHexBatch, visible);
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
                              : ck_debug_get_color_for_state(hex.state);

        draw_misc_art(screenX, screenY, rect, color.edge, color.inner);
    }
}

void ck_debug_overlay_clear_gpu_hexes()
{
    gDebugHexGpuIds.clear();

    if (gDebugHexBatch != fallout::hwSdl::overlay::kInvalidBatchId) {
        fallout::hwSdl::overlay::clearBatch(gDebugHexBatch);
    }
}

void ck_debug_overlay_render_clear()
{
    ck_debug_overlay_clear_hexes();
    gPrecoloredCache.clear();

    if (!fallout::hwSdl::gpu::enabled()) {
        fallout::tileWindowRefresh();
    }
}
