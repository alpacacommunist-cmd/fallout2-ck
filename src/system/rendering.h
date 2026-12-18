#ifndef CK_RENDERING_H
#define CK_RENDERING_H

#include <cstdint>
#include <vector>

namespace fallout {
struct Rect;
}

namespace ck::rendering {
enum class Layer { Floor, Roof };

struct Scenery {
  int tile = -1;
  int offset_y = 0;
  int fid = -1;
  uint64_t gpu_id = 0;

  const char* mod_id;
};

struct Tile {
  int tile = -1;
  int offset_y = 0;
  int fid = -1;
  int roof_block_id = -1;
  int flags = 0;
  uint64_t gpu_id = 0;

  const char* mod_id;
};

extern std::vector<Scenery> scenery;
extern std::vector<Tile> tiles;

extern std::vector<Scenery> roof_scenery;
extern std::vector<Tile> roof_tiles;

bool gpu_enabled();

constexpr auto kCompareByTile = [](const auto& a, const auto& b) { return a.tile < b.tile; };
template <typename T> void insert_sorted_by_tile(std::vector<T>& vector, const T& item) {
  auto it = std::upper_bound(vector.begin(), vector.end(), item, kCompareByTile);
  vector.insert(it, item);
}

void sort_tiles(Layer layer);
void sort_scenery(Layer layer);

void add_scenery(int fid, int tile, Layer layer, int offset_y);
void add_tile(int fid, int tile);
void add_tile_roof(int fid, int tile, int roof_block_id);

void update_roof_visibility();
void register_tile_gpu(Tile& inst, bool is_roof);
void register_scenery_gpu(Scenery& inst, bool is_roof);

void clear_for_mod(const char* mod_id);

void refresh();
void clear();

void floor(fallout::Rect* rect);
void roof(fallout::Rect* rect);
} // namespace ck::rendering

#endif
