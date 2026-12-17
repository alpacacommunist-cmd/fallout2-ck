#include "utils/ck_ids.h"
#include "utils/utils.h"
#include "engine/objects.h"
#include "runtime/objects_registry/registry.h"
#include "runtime/proto_registry/registry.h"

#include "fallout2-ce/object.h"

#include "utils/log.h"
static constexpr logging::Context logger{"ck_object.cc.cc"};

namespace ck::object {
constexpr int exit_grid_pid_first = fallout::ProtoId(fallout::MiscProtoTypeId::FirstExitGrid).pid();
constexpr int exit_grid_pid_last = fallout::ProtoId(fallout::MiscProtoTypeId::LastExitGrid).pid();

int type(int pid) {
  return static_cast<int>(fallout::ProtoId(pid).objectType());
}

int type(fallout::Object* object) {
  return static_cast<int>(fallout::ProtoId(object->pid).objectType());
}

bool is_item(fallout::Object* object) {
  return type(object->pid) == static_cast<int>(ck::ids::ObjectType::ITEM);
}

bool is_critter(fallout::Object* object) {
  return type(object->pid) == static_cast<int>(ck::ids::ObjectType::CRITTER);
}

bool is_egg(fallout::Object* object) {
  return object == fallout::gEgg;
}


bool is_exit_grid(fallout::Object* object) {
  return is_exit_grid(object->pid);
}

void set_exit_grid_data(fallout::Object* object, const ExitGridParams& params) {
  object->data.misc.tile = params.target_tile;
  object->data.misc.map = static_cast<fallout::Map>(params.target_map);
  object->data.misc.elevation = static_cast<fallout::MapElevation>(params.target_elevation);
  object->data.misc.rotation = static_cast<fallout::Rotation>(params.target_rotation);
}

void for_each_at(int elevation, int tile, std::function<void(fallout::Object*)> fn) {
  fallout::Object* object = fallout::objectFindFirstAtLocation(ck::map::elevation(elevation), tile);

  while (object != nullptr) {
    fallout::Object* next_object = fallout::objectFindNextAtLocation();
    fn(object);
    object = next_object;
  }
}

fallout::Rotation rotation(fallout::Object* object) {
  return object->rotation;
}

fallout::Rotation rotation(int rotation) {
  return static_cast<fallout::Rotation>(rotation);
}

char* name(fallout::Object* object) {
  return fallout::objectGetName(object);
}

int tile(fallout::Object* object) {
  return object->tile;
}

int pid(fallout::Object* object) {
  return object->pid;
}

int fid(fallout::Object* object) {
  return object->fid;
}

int sid(fallout::Object* object) {
  return object->sid;
}

int id(fallout::Object* object) {
  return object->pid;
}

int script_index(fallout::Object* object) {
  return object->scriptIndex;
}

unsigned int flags(fallout::Object* object) {
  return object->flags;
}

void set_hidden(fallout::Object* object) {
  object->flags |= ::fallout::OBJECT_HIDDEN;
}

void unset_hidden(fallout::Object* object) {
  object->flags &= ~::fallout::OBJECT_HIDDEN;
}

void show(fallout::Object* object) {
  fallout::objectShow(object, nullptr);
}

void hide(fallout::Object* object) {
  fallout::objectHide(object, nullptr);
}

fallout::Object* blocker_at(int tile, int elevation) {
  return fallout::_obj_blocking_at(nullptr, tile, ck::map::elevation(elevation));
}

bool set_location(fallout::Object* object, int tile, int elevation) {
  if (object == nullptr) return false;

  fallout::objectSetLocation(object, tile, ck::map::elevation(elevation), nullptr);
  return true;
}

fallout::Object* create(int pid) {
  fallout::Object* object = nullptr;
  if (fallout::objectCreateWithProtoId(&object, fallout::ProtoId(pid)) == 0) {
    object->flags |= fallout::ObjectFlags::OBJECT_NO_SAVE;

    return object;
  }

  return nullptr;
}

void remove_at(int tile) {
  std::vector<fallout::Object*> to_delete;
  fallout::Object* object = fallout::objectFindFirstAtLocation(map::elevation(), tile);

  if (object == nullptr) return;

  while (fallout::objectIsSavable(object)) {
    fallout::Object* next_object = fallout::objectFindNextAtLocation();
    to_delete.push_back(object);

    object = next_object;
  }

  for (fallout::Object* object : to_delete) {
    ck::registry::deleted::add(object);
  }
}

void destroy_at(int tile) {
  std::vector<fallout::Object*> to_destroy;
  fallout::Object* object = fallout::objectFindFirstAtLocation(ck::map::elevation(), tile);

  if (object == nullptr) return;

  while (fallout::objectIsSavable(object)) {
    fallout::Object* next_object = fallout::objectFindNextAtLocation();
    to_destroy.push_back(object);

    object = next_object;
  }

  for (fallout::Object* object : to_destroy) {
    fallout::objectDestroy(object, nullptr);
  }
}

int find_at(int tile, fallout::Object** buffer, int max_count) {
  int count = 0;

  fallout::MapElevation elevation = ck::map::elevation();
  fallout::Object* object = fallout::objectFindFirstAtLocation(elevation, tile);

  while (object != nullptr && count < max_count) {
    buffer[count] = object;

    count++;
    object = fallout::objectFindNextAtLocation();
  }

  return count;
}

int find_by_pid(int pid, fallout::Object** buffer, int max_count) {
  int count = 0;
  fallout::MapElevation elevation = ck::map::elevation();

  fallout::Object* object = fallout::objectFindFirstAtElevation(elevation);
  while (object != nullptr && count < max_count) {
    if (object->pid == pid) {
      buffer[count] = object;
      count++;
    }

    object = fallout::objectFindNextAtElevation();
  }

  return count;
}

fallout::Object* find_id_at(int tile, int elevation, int id) {
  fallout::Object* object = fallout::objectFindFirstAtLocation(ck::map::elevation(elevation), tile);

  while (object != nullptr) {
    if (object->id == id) return object;

    object = fallout::objectFindNextAtLocation();
  }

  return nullptr;
}
} // namespace ck::object

// FFI
void ck_object_remove_at(int tile) {
	ck::object::remove_at(tile);
}

char* ck_object_get_name(fallout::Object* object) {
  CK_ENSURE_VALID_OBJECT(object);
  return fallout::objectGetName(object);
}

char* ck_object_get_description(fallout::Object* object) {
  CK_ENSURE_VALID_OBJECT(object);
  return fallout::objectGetDescription(object);
}

int ck_object_get_type(fallout::Object* object) {
  CK_ENSURE_VALID_OBJECT(object);
  return ck::object::type(object->pid);
}

bool ck_object_has_custom_prototype(fallout::Object* object) {
  CK_ENSURE_VALID_OBJECT(object);

  return ck::proto::registry::get(ck::ids::clean_pid(object->pid)) != nullptr;
}

int ck_object_find_at_tile(int tile, fallout::Object** buffer, int max_count) {
  return ck::object::find_at(tile, buffer, max_count);
}

int ck_object_find_by_pid(int pid, fallout::Object** buffer, int max_count) {
  return ck::object::find_by_pid(pid, buffer, max_count);
}

int player_get_pid() {
  return fallout::gDude->pid;
};

fallout::Object* player_get_ptr() {
  return fallout::gDude;
};
