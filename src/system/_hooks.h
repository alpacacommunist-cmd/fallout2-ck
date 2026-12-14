#ifndef CK_HOOKS_PRIVATE_H
#define CK_HOOKS_PRIVATE_H

namespace fallout {
struct Object;
struct Script;

bool _combat_reload_map();
void mapEdgeFree();
} // namespace fallout

namespace ck::config {
    bool apply_worldmap_patches();
}

namespace ck::mods {
    const char* system_mod_id();
    const char* current_mod_id();
}

namespace ck::state {
    bool load(const char* path);
    void save(const char* path);
}

namespace ck::rendering {
    void refresh();
    void clear();
}

namespace ck::game::common {
    bool game_is_loading();
    bool in_combat();
    int current_map_id();
}

namespace ck::game::dialogs {
void last_choice_index(int option_index);
int last_choice_index();
} // namespace ck::game::dialogs

namespace ck::critter {
    bool kill(fallout::Object* object);
}

#endif
