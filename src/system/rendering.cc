#include <unordered_map>
#include <algorithm>
#include <chrono>

#include "fallout2-ce/art.h"
#include "fallout2-ce/light.h"
#include "fallout2-ce/tile.h"
#include "fallout2-ce/experimental/hw_sdl/gpu.h"

#include "system/rendering.h"
#include "runtime/mods.h"

#include "log.h"
static constexpr logging::Context logger{"ck_rendering.cc"};

std::vector<CkSceneryInstance> gScenery;
std::vector<CkSceneryInstance> gRoofScenery;

std::vector<CkTileInstance> gTiles;
std::vector<CkTileInstance> gRoofTiles;

namespace {
    using namespace fallout::hwSdl::overlay;

    OverlayBatchId gFloorOverlayBatch = kInvalidBatchId;
    OverlayBatchId gRoofOverlayBatch  = kInvalidBatchId;

    OverlayBatchId ensureFloorBatch()
    {
        if (gFloorOverlayBatch == kInvalidBatchId) {
            gFloorOverlayBatch = createBatch(RenderStage::PostFloor);
        }
        return gFloorOverlayBatch;
    }

    OverlayBatchId ensureRoofBatch()
    {
        if (gRoofOverlayBatch == kInvalidBatchId) {
            gRoofOverlayBatch = createBatch(RenderStage::PostRoof);
        }
        return gRoofOverlayBatch;
    }
}


struct CachedArt {
    fallout::Art* art = nullptr;
    fallout::CacheEntry* cacheEntry = nullptr;
    int width = 0;
    int height = 0;
    unsigned char* frameData = nullptr;
};

// global texture cache
static std::unordered_map<int, CachedArt> gArtCache;

static const CachedArt* get_or_cache_art(int fid) {
    auto it = gArtCache.find(fid);
    if (it != gArtCache.end()) return &(it->second);

    fallout::CacheEntry* entry = nullptr;
    fallout::Art* art = fallout::artLock(fallout::FrmId(fid), &entry);

    if (art == nullptr) return nullptr;

    CachedArt cached;
    cached.art = art;
    cached.cacheEntry = entry;
    cached.width = fallout::artGetWidth(art, 0, static_cast<fallout::Rotation>(0));
    cached.height = fallout::artGetHeight(art, 0, static_cast<fallout::Rotation>(0));
    cached.frameData = fallout::artGetFrameData(art, 0, static_cast<fallout::Rotation>(0));

    gArtCache[fid] = cached;
    return &gArtCache[fid];
}

static void blit_sub_buffer(const unsigned char* pixels, int src_width, int dest_x, int dest_y, int width, int height, fallout::Rect* screen_rect) {
    fallout::Rect artRect;
    artRect.left   = dest_x;
    artRect.top    = dest_y;
    artRect.right  = dest_x + width - 1;
    artRect.bottom = dest_y + height - 1;

    fallout::Rect intersection;
    // out of screen
    if (fallout::rectIntersection(&artRect, screen_rect, &intersection) == -1) return;

    // src buf offset
    const unsigned char* src = pixels + src_width * (intersection.top - dest_y) + (intersection.left - dest_x);

    int light = fallout::lightGetAmbientIntensity();

    fallout::_dark_trans_buf_to_buf(
        const_cast<unsigned char*>(src),
        fallout::rectGetWidth(&intersection), fallout::rectGetHeight(&intersection), src_width,
        fallout::tileGetWindowBuffer(),
        intersection.left, intersection.top,
        fallout::tileGetWindowPitch(),
        light
    );
}

static inline bool is_tile_visible(int screenX, int screenY, const fallout::Rect* rect, int paddingX, int paddingY) {
    return screenX >= (rect->left - paddingX) && screenX <= (rect->right + paddingX) &&
           screenY >= (rect->top - paddingY) && screenY <= (rect->bottom + paddingY);
}

void ck_rendering_clear_art_cache() {
    for (auto &[fid, cached] : gArtCache) {
        if (cached.cacheEntry) {
            fallout::artUnlock(cached.cacheEntry);
        }
    }
    gArtCache.clear();
    // ck::assets::clear();
}

void ck_rendering_add_scenery(int fid, int tile, CkRenderLayer layer, int offset_y) {
    const bool isRoof = (layer == CkRenderLayer::Roof);

    CkSceneryInstance instance;
    instance.tile = tile;
    instance.offset_y = offset_y;
    instance.fid  = fid;
    instance.mod_id = ck::mods::current_mod_id();

    ck::rendering::register_scenery_gpu(instance, isRoof);
    auto& target_vector = isRoof ? gRoofScenery : gScenery;

    auto it = std::upper_bound(target_vector.begin(), target_vector.end(), instance,
            [](const CkSceneryInstance& a, const CkSceneryInstance& b) {
                return a.tile < b.tile;
            });

    target_vector.insert(it, instance);
}

void ck_rendering_add_tile(int fid, int tile) {
    CkTileInstance instance;
    instance.tile = tile;
    instance.fid = fid;
    instance.mod_id = ck::mods::current_mod_id();

    ck::rendering::register_tile_gpu(instance, false);
    gTiles.push_back(instance);
}

void ck_rendering_add_tile_roof(int fid, int tile, int roof_block_id) {
    CkTileInstance instance;
    instance.tile = tile;
    instance.fid = fid;
    instance.roof_block_id = roof_block_id;
    instance.mod_id = ck::mods::current_mod_id();

    auto it = std::upper_bound(gRoofTiles.begin(), gRoofTiles.end(), instance,
        [](const CkTileInstance& a, const CkTileInstance& b) {
            return a.tile < b.tile;
        });

    gRoofTiles.insert(it, instance);
}

static void draw_scenery_art(int fid, int x, int y, fallout::Rect* rect) {
    const CachedArt* cached = get_or_cache_art(fid);
    if (cached == nullptr || cached->frameData == nullptr) return;

    blit_sub_buffer(cached->frameData, cached->width, x, y, cached->width, cached->height, rect);
}


static int ck_rendering_tiles(fallout::Rect* rect, const std::vector<CkTileInstance>& tiles, CkRenderLayer layer) {
    const int TILE_PADDING_X = 80;
    const int TILE_PADDING_Y = 40;
    int visible_count = 0;

    for (const auto& tile_instance : tiles) {
        if (tile_instance.flags & fallout::ObjectFlags::OBJECT_HIDDEN) {
            continue;
        }

        int screenX, screenY;
        fallout::tileToScreenXY(tile_instance.tile, &screenX, &screenY);

        if (layer == CkRenderLayer::Roof) {
            // screenY += tile_instance.offset_y;
            screenY -= 96;
        }

        if (!is_tile_visible(screenX, screenY, &fallout::tileWindowRect(), TILE_PADDING_X, TILE_PADDING_Y)) {
            continue;
        }

        visible_count++;

        if (layer == CkRenderLayer::Roof) {
            fallout::tileRenderRoofExternal(tile_instance.fid, screenX, screenY, rect);
        } else {
            fallout::tileRenderFloorExternal(tile_instance.fid, screenX, screenY, rect);
        }
    }

    return visible_count;
}

static int ck_rendering_scenery(fallout::Rect* rect, const std::vector<CkSceneryInstance>& scenery_list, CkRenderLayer layer) {
    const int SCENERY_PADDING_X = 240;
    const int SCENERY_PADDING_Y = 240;
    int visible_count = 0;

    for (const auto& scenery : scenery_list) {
        int screenX, screenY;
        fallout::tileToScreenXY(scenery.tile, &screenX, &screenY);

        if (layer == CkRenderLayer::Roof) {
            screenY += scenery.offset_y;
        }

        if (!is_tile_visible(screenX, screenY, &fallout::tileWindowRect(), SCENERY_PADDING_X, SCENERY_PADDING_Y)) {
            continue;
        }

        visible_count++;

        const CachedArt* cached = get_or_cache_art(scenery.fid);
        if (cached == nullptr || cached->frameData == nullptr) continue;

        int frameX = 0, frameY = 0;
        int rotationX = 0, rotationY = 0;

        fallout::artGetFrameOffsets(cached->art, 0, static_cast<fallout::Rotation>(0), &frameX, &frameY);
        fallout::artGetRotationOffsets(cached->art, static_cast<fallout::Rotation>(0), &rotationX, &rotationY);

        int screenCenterX = screenX + 16, screenCenterY = screenY + 12;

        int offsetX = screenCenterX + frameX + rotationX - (cached->width / 2);
        int offsetY = screenCenterY + frameY + rotationY - cached->height;

        draw_scenery_art(scenery.fid, offsetX, offsetY, rect);
    }

    return visible_count;
}

namespace ck::rendering {
    void update_roof_visibility() {
        if (fallout::gDude == nullptr || gRoofTiles.empty()) return;

        int player_tile = fallout::gDude->tile;
        int active_roof_block_id = -1;

        auto it = std::lower_bound(gRoofTiles.begin(), gRoofTiles.end(), player_tile,
                                   [](const CkTileInstance &a, int tile_idx) { return a.tile < tile_idx; });

        if (it != gRoofTiles.end() && it->tile == player_tile) { active_roof_block_id = it->roof_block_id; }

        const bool gpu_active = fallout::hwSdl::gpu::enabled();
        bool state_changed = false;

        for (auto &tile_instance : gRoofTiles) {
            bool should_hide =
                (tile_instance.roof_block_id != -1 && tile_instance.roof_block_id == active_roof_block_id);
            bool is_currently_hidden = (tile_instance.flags & fallout::ObjectFlags::OBJECT_HIDDEN) != 0;

            if (should_hide != is_currently_hidden) {
                if (should_hide) {
                    tile_instance.flags |= fallout::ObjectFlags::OBJECT_HIDDEN;
                } else {
                    tile_instance.flags &= ~fallout::ObjectFlags::OBJECT_HIDDEN;
                }

                if (gpu_active && gRoofOverlayBatch != kInvalidBatchId && tile_instance.gpuId != kInvalidSpriteId) {
                    OverlaySpriteDesc desc;
                    if (fallout::hwSdl::overlay::getSprite(gRoofOverlayBatch, tile_instance.gpuId, desc)) {
                        desc.hidden = should_hide;
                        fallout::hwSdl::overlay::updateSprite(gRoofOverlayBatch, tile_instance.gpuId, desc);
                    }
                }

                state_changed = true;
            }
        }

        if (state_changed && !gpu_active) { fallout::tileWindowRefresh(); }
    }

    void register_tile_gpu(CkTileInstance &instance, bool isRoof) {
        if (!fallout::hwSdl::gpu::enabled()) return;

        OverlaySpriteDesc desc;
        desc.fid = instance.fid;
        desc.tile = instance.tile;
        desc.offsetY = isRoof ? (instance.offset_y - 96) : instance.offset_y;
        desc.anchor = AnchorMode::TileTopLeft;
        desc.hidden = (instance.flags & fallout::ObjectFlags::OBJECT_HIDDEN) != 0;

        instance.gpuId = addSprite(isRoof ? ensureRoofBatch() : ensureFloorBatch(), desc);
    }

    void register_scenery_gpu(CkSceneryInstance &instance, bool isRoof) {
        if (!fallout::hwSdl::gpu::enabled()) return;

        OverlaySpriteDesc desc;
        desc.fid = instance.fid;
        desc.tile = instance.tile;
        desc.offsetY = instance.offset_y;
        desc.anchor = AnchorMode::HexBottomCenter;

        instance.gpuId = addSprite(isRoof ? ensureRoofBatch() : ensureFloorBatch(), desc);
    }

    void clear_for_mod(const char *mod_id) {
        const char *mod_id_ptr = ck::mods::ptr(mod_id);
        if (mod_id_ptr == nullptr) return;

        auto erase_mod_items = [mod_id_ptr](auto &vec, OverlayBatchId batchId) {
            std::erase_if(vec, [mod_id_ptr, batchId](auto &instance) {
                if (instance.mod_id != mod_id_ptr) return false;

                if (batchId != kInvalidBatchId && instance.gpuId != kInvalidSpriteId) {
                    fallout::hwSdl::overlay::removeSprite(batchId, instance.gpuId);
                    instance.gpuId = kInvalidSpriteId;
                }

                return true;
            });
        };

        erase_mod_items(gScenery, gFloorOverlayBatch);
        erase_mod_items(gTiles, gFloorOverlayBatch);
        erase_mod_items(gRoofScenery, gRoofOverlayBatch);
        erase_mod_items(gRoofTiles, gRoofOverlayBatch);

        refresh();
    }

    void refresh() {
        if (fallout::hwSdl::gpu::enabled()) {
            fallout::hwSdl::overlay::markBatchesDirty();
        } else {
            fallout::tileWindowRefresh();
        }
    }

    void clear() {
        auto clear_vector = [](auto& vec) {
            vec.clear();
            vec.shrink_to_fit();
        };

        clear_vector(gScenery);
        clear_vector(gTiles);
        clear_vector(gRoofScenery);
        clear_vector(gRoofTiles);

        if (gFloorOverlayBatch != kInvalidBatchId) fallout::hwSdl::overlay::clearBatch(gFloorOverlayBatch);
        if (gRoofOverlayBatch  != kInvalidBatchId) fallout::hwSdl::overlay::clearBatch(gRoofOverlayBatch);


        ck_rendering_clear_art_cache();
    }

    void floor(fallout::Rect* rect) {
        int visible_tiles   = ck_rendering_tiles(rect, gTiles, CkRenderLayer::Floor);
        int visible_scenery = ck_rendering_scenery(rect, gScenery, CkRenderLayer::Floor);

        static auto last_log_time = std::chrono::steady_clock::now();
        auto now = std::chrono::steady_clock::now();

        if (now - last_log_time >= std::chrono::seconds(10)) {
            last_log_time = now;

            logger.debug("Culling info [floor]: Tiles: {}/{} | Scenery: {}/{}",
                    visible_tiles, gTiles.size(), visible_scenery, gScenery.size());
        }
    }

    void roof(fallout::Rect* rect) {
        update_roof_visibility();

        int visible_tiles   = ck_rendering_tiles(rect, gRoofTiles, CkRenderLayer::Roof);
        int visible_scenery = ck_rendering_scenery(rect, gRoofScenery, CkRenderLayer::Roof);

        static auto last_log_time = std::chrono::steady_clock::now();
        auto now = std::chrono::steady_clock::now();

        if (now - last_log_time >= std::chrono::seconds(10)) {
            last_log_time = now;

            logger.debug("Culling info [roof]: Tiles: {}/{} | Scenery: {}/{}",
                    visible_tiles, gRoofTiles.size(), visible_scenery, gRoofScenery.size());
        }
    }
}

// FFI
void ck_rendering_refresh() { ck::rendering::refresh(); }
void ck_rendering_clear() { ck::rendering::clear(); }

