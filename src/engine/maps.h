// src/map/ck_map.h
#ifndef CK_MAP_H
#define CK_MAP_H

#include "ck_api.h"

namespace ck::map {
int current_map_id();

bool map_has_camera_borders(int map_index);
bool map_is_camera_position_allowed(int tile);
int floor_fid_at_tile(int tile, int elevation);
int roof_fid_at_tile(int tile, int elevation);
} // namespace ck::map

void ck_map_add_scenery(int fid, int tile);
void ck_map_add_tile(int fid, int tile);

void ck_map_add_roof_scenery(int fid, int tile);
void ck_map_add_roof_tile(int fid, int tile);

CK_API int  ck_map_get_id();

CK_API void ck_map_add_scenery_fid(int fid, int tile);
CK_API void ck_map_add_tile_fid(int fid, int tile);

CK_API void ck_map_add_roof_tile_fid(int fid, int tile, int roof_block_id = -1);
CK_API void ck_map_add_roof_scenery_fid(int fid, int tile, int offset_y = 0);

CK_API int  ck_map_create_blocker_at(int tile);
CK_API void ck_map_create_object(int artId, int tile);
CK_API void ck_map_create_object_fid(int fid, int tile);
CK_API int  ck_map_register_object(int artId, int tile);

CK_API int  ck_map_get_mvar(int index);
CK_API void ck_map_set_mvar(int index, int value);

CK_API bool ck_tile_is_blocked(int tile, int elevation);
CK_API int ck_current_elevation();

#endif
