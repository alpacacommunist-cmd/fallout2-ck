#include "utils/utils.h"
#include "ck_ids.h"
#include "engine/objects.h"
#include "runtime/objects_registry/registry.h"
#include "runtime/proto_registry/registry.h"

#include "fallout2-ce/object.h"

#include "utils/log.h"
static constexpr logging::Context logger{"ck_object.cc.cc"};

static fallout::Object* ck_object_blocker_at(int tile, int elevation) {
	return fallout::_obj_blocking_at(nullptr, tile, ck::map::elevation(elevation));
}

namespace ck::object {
fallout::Rotation rotation(fallout::Object* object) {
  return object->rotation;
}

fallout::Rotation rotation(int rotation) {
  return static_cast<fallout::Rotation>(rotation);
}

int tile(fallout::Object* object) {
  return object->tile;
}

int pid(fallout::Object* object) {
  return object->pid;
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

void set_hidden(fallout::Object* object) {
  object->flags |= ::fallout::OBJECT_HIDDEN;
}

void unset_hidden(fallout::Object* object) {
  object->flags &= ~::fallout::OBJECT_HIDDEN;
}

// hides objects
void remove_at(int tile) {
  std::vector<fallout::Object*> to_delete;
  fallout::Object* object =
      fallout::objectFindFirstAtLocation(fallout::MapElevation(fallout::gElevation), tile);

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

// actual physical destroy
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

int type(int pid) {
  return static_cast<int>(fallout::ProtoId(pid).objectType());
}

int type(fallout::Object* object) {
  return static_cast<int>(fallout::ProtoId(object->pid).objectType());
}
} // namespace ck::object

bool ck_object_blocking(int tile, int elevation) {
	fallout::Object* blocker = ck_object_blocker_at(tile, elevation);

	return blocker != nullptr; // something blocks tile
}

fallout::Object* ck_object_create(int pid, int tile, int elevation, bool search_free_tile) {
  if (ck_object_blocking(tile, elevation) && !search_free_tile) return nullptr;

  fallout::Object* object = nullptr;
  if (fallout::objectCreateWithProtoId(&object, fallout::ProtoId(pid)) == 0) {
    object->flags |= fallout::ObjectFlags::OBJECT_NO_SAVE;

    if (ck::object::type(pid) == 1 && ck::proto::registry::has_pid(pid) > 0) {
      logger.debug("Object created with custom prototype flag. PID: {}", pid);
    }
  }

  if (ck_object_blocking(tile, elevation)) {
    const int radius = 3;

    for (int direction = 0; direction < 6; direction++) {
      for (int distance = 1; distance <= radius; distance++) {
        int new_tile = fallout::tileGetTileInDirection(tile, ck::object::rotation(direction), distance);

        if (!ck::object::hex_grid_tile_is_valid(new_tile)) continue;
        if (ck_object_blocking(new_tile, elevation)) continue;

        tile = new_tile;
      }
    }
  }

  if (object) {
    fallout::objectSetLocation(object, tile, ck::map::elevation(elevation), nullptr);
    return object;
  }

  return nullptr;
}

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

int player_get_pid() { return fallout::gDude->pid; };
fallout::Object* player_get_ptr() { return fallout::gDude; };
