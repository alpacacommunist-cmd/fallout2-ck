#pragma once

namespace fallout {
struct Object;
}

namespace ck::proto_instance {
bool open(fallout::Object* object);
bool close(fallout::Object* object);
bool is_open(fallout::Object* object);

bool lock(fallout::Object* object);
bool unlock(fallout::Object* object);
bool is_locked(fallout::Object* object);

bool jam_lock(fallout::Object* object);
bool unjam_lock(fallout::Object* object);
} // namespace ck::proto_instance
