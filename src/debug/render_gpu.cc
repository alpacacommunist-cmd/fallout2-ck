#include "debug/render.h"
#include "fallout2-ce/experimental/hw_sdl/overlay_batch.h"
#include "fallout2-ce/art.h"

namespace batch_overlay = fallout::hwSdl::overlay;

namespace {
  bool _gpu_enabled = false;

  batch_overlay::OverlayBatchId debug_hex_batch = batch_overlay::kInvalidBatchId;
  std::unordered_map<int, batch_overlay::OverlaySpriteId> debug_hex_gpu_ids;

  batch_overlay::OverlayBatchId ensure_debug_batch() {
    if (debug_hex_batch == batch_overlay::kInvalidBatchId) {
      debug_hex_batch = batch_overlay::createBatch(batch_overlay::RenderStage::PostFloor);
    }

    return debug_hex_batch;
  }

  int raw_dbg_hex_id = -1;
  int get_or_register_base_hex() {
    if (raw_dbg_hex_id != -1 && batch_overlay::isRawSpriteValid(raw_dbg_hex_id)) {
      return raw_dbg_hex_id;
    }

    fallout::FrmId cursor_frm = fallout::InterfaceFrameId::HexMouseCursor;
    fallout::Art* art = fallout::artLoad(cursor_frm.filePath());
    if (art == nullptr) {
      return -1;
    }

    const int width = fallout::artGetWidth(art, 0, fallout::ROTATION_NE);
    const int height = fallout::artGetHeight(art, 0, fallout::ROTATION_NE);
    const unsigned char* pixels = fallout::artGetFrameData(art, 0, fallout::ROTATION_NE);

    int id = -1;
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

      id = batch_overlay::registerRawArgbSprite(argb.data(), width, height);
    }

    fallout::internal_free(art);
    raw_dbg_hex_id = id;

    return id;
  }
}

namespace ck::debug::overlay::gpu {
  bool enabled() {
    return _gpu_enabled;
  }

  void enabled(bool enabled) {
    _gpu_enabled = enabled;
  }

  void sync_hex(const ckDebugHex& hex) {
    if (!_gpu_enabled) return;

    const int id = get_or_register_base_hex();
    if (id == -1) return;

    batch_overlay::OverlaySpriteDesc desc;
    desc.fid = id;
    desc.tile = hex.tile;
    desc.anchor = batch_overlay::AnchorMode::TileTopLeft;
    desc.useWorldLight = false;
    desc.tint = state_color_sdl(hex.state, hex.custom_color);

    const batch_overlay::OverlayBatchId batch = ensure_debug_batch();

    auto it = debug_hex_gpu_ids.find(hex.tile);
    if (it != debug_hex_gpu_ids.end()) {
      batch_overlay::updateSprite(batch, it->second, desc);
    } else {
      debug_hex_gpu_ids[hex.tile] = batch_overlay::addSprite(batch, desc);
    }
  }

  void remove_hex(int tile) {
    auto it = debug_hex_gpu_ids.find(tile);
    if (it != debug_hex_gpu_ids.end()) {
      if (debug_hex_batch != batch_overlay::kInvalidBatchId) {
        batch_overlay::removeSprite(debug_hex_batch, it->second);
      }

      debug_hex_gpu_ids.erase(it);
    }
  }

  // Sets fallout2-ce's overlay batch visibility
  void visible(bool visible) {
    if (debug_hex_batch != batch_overlay::kInvalidBatchId) {
      batch_overlay::setBatchVisible(debug_hex_batch, visible);
    }
  }

  // Clears overlay batch items
  void clear_batch() {
    debug_hex_gpu_ids.clear();
    if (debug_hex_batch != batch_overlay::kInvalidBatchId) {
      batch_overlay::clearBatch(debug_hex_batch);
    }
  }
} // namespace ck::debug::overlay
