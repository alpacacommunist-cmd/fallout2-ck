// src/object/ck_object.h
#ifndef CK_OBJECT_H
#define CK_OBJECT_H

#include "ck_api.h"
#include "engine/maps.h"

#include <functional>

namespace fallout {
struct Object;

enum Rotation : int;
extern Object* gEgg;
extern Object* gDude;

Object* objectFindFirstAtLocation(fallout::MapElevation elevation, int tile);
Object* objectFindNextAtLocation();
char* objectGetName(Object* obj);
int tileGetTileInDirection(int tile, Rotation rotation, int distance);
} // namespace fallout

namespace ck::object {
struct ExitGridParams {
  int target_tile;
  int target_map;
  int target_elevation;
  int target_rotation;
};

extern const int exit_grid_pid_first;
extern const int exit_grid_pid_last;

constexpr int blocker_pid=0x2000158;  // dummy collision object
constexpr int blocker_fid=0x02000015;

inline constexpr int hex_grid_width = 200;
inline constexpr int hex_grid_height = 200;
inline constexpr int hex_grid_size = hex_grid_width * hex_grid_height;

inline bool hex_grid_tile_is_valid(int tile) {
  return tile >= 0 && tile < hex_grid_size;
}

int type(int pid);
int type(fallout::Object* object);

void for_each_at(int elevation, int tile, std::function<void(fallout::Object*)> fn);

bool is_item(fallout::Object* object);
bool is_critter(fallout::Object* object);
bool is_egg(fallout::Object* object);

inline bool is_exit_grid(int pid) {
  return pid >= exit_grid_pid_first && pid <= exit_grid_pid_last;
}
bool is_exit_grid(fallout::Object* object);

void set_exit_grid_data(fallout::Object* object, const ExitGridParams& params);

fallout::Rotation rotation(fallout::Object* object);
fallout::Rotation rotation(int rotation);

char* name(fallout::Object* object);
int tile(fallout::Object* object);
int pid(fallout::Object* object);
int fid(fallout::Object* object);
int sid(fallout::Object* object);
int id(fallout::Object* object);
int script_index(fallout::Object* object);
unsigned int flags(fallout::Object* object);

void set_hidden(fallout::Object* object);
void unset_hidden(fallout::Object* object);

void show(fallout::Object* object);
void hide(fallout::Object* object);

fallout::Object* blocker_at(int tile, int elevation = fallout::gElevation);
bool set_location(fallout::Object* object, int tile, int elevation= fallout::gElevation);
fallout::Object* create(int pid);

void remove_at(int tile);
void destroy_at(int tile);

int find_at(int tile, fallout::Object** buffer, int max_count);
int find_by_pid(int pid, fallout::Object** buffer, int max_count);
fallout::Object* find_id_at(int tile, int elevation, int id);
} // namespace ck::object

void ck_object_remove(fallout::Object* object);
void ck_object_remove_blocker_at(int tile);

CK_API void ck_object_remove_at(int tile);

CK_API char* ck_object_get_name(fallout::Object* object);
CK_API char* ck_object_get_description(fallout::Object* object);
CK_API int ck_object_get_type(fallout::Object* object);
CK_API bool ck_object_has_custom_prototype(fallout::Object* object);

CK_API int ck_object_find_at_tile(int tile, fallout::Object** buffer, int max_count);
CK_API int ck_object_find_by_pid(int pid, fallout::Object** buffer, int max_count);

CK_API int player_get_pid();
CK_API fallout::Object* player_get_ptr();

#endif
