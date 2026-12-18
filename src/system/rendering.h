#ifndef CK_RENDERING_H
#define CK_RENDERING_H

#include <cstdint>
#include <vector>

namespace fallout {
struct Rect;
}

struct CkSceneryInstance {
  int tile;
  int offset_y = 0;
  int fid = -1;
  uint64_t gpu_id = 0;

  const char* mod_id;
};

struct CkTileInstance {
  int tile;
  int offset_y = 0;
  int fid = -1;
  int roof_block_id = -1;
  int flags = 0;
  uint64_t gpu_id = 0;

  const char* mod_id;
};

extern std::vector<CkSceneryInstance> gScenery;
extern std::vector<CkTileInstance> gTiles;

extern std::vector<CkSceneryInstance> gRoofScenery;
extern std::vector<CkTileInstance> gRoofTiles;

const std::vector<CkSceneryInstance>& ck_rendering_get_scenery();
const std::vector<CkTileInstance>& ck_rendering_get_tiles();


namespace ck::rendering {
enum class Layer { Floor, Roof };

void add_scenery(int fid, int tile, Layer layer, int offset_y = 0);
void add_tile(int fid, int tile);
void add_tile_roof(int fid, int tile, int roof_block_id);

void update_roof_visibility();
void register_tile_gpu(CkTileInstance& inst, bool isRoof);
void register_scenery_gpu(CkSceneryInstance& inst, bool isRoof);

void clear_for_mod(const char* mod_id);

void refresh();
void clear();

void floor(fallout::Rect* rect);
void roof(fallout::Rect* rect);
} // namespace ck::rendering

#endif
