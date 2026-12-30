#include "engine/proto_instance.h"
#include "fallout2-ce/proto_instance.h"

namespace ck::proto_instance {
bool open(fallout::Object* object) {
  if (object == nullptr) return false;
  return fallout::objectOpen(object) == 0;
}

bool close(fallout::Object* object) {
  if (object == nullptr) return false;
  return fallout::objectClose(object) == 0;
}

bool is_open(fallout::Object* object) {
  if (object == nullptr) return false;
  return fallout::objectIsOpen(object);
}

bool lock(fallout::Object* object) {
  if (object == nullptr) return false;
  return fallout::objectLock(object) == 0;
}

bool unlock(fallout::Object* object) {
  if (object == nullptr) return false;
  return fallout::objectUnlock(object) == 0;
}

bool is_locked(fallout::Object* object) {
  if (object == nullptr) return false;
  return fallout::objectIsLocked(object);
}

bool jam_lock(fallout::Object* object) {
  if (object == nullptr) return false;
  return fallout::objectJamLock(object) == 0;
}

bool unjam_lock(fallout::Object* object) {
  if (object == nullptr) return false;
  return fallout::objectUnjamLock(object) == 0;
}

} // namespace ck::proto_instance
