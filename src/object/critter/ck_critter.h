// src/object/ck_critter.h
#ifndef CK_CRITTER_H
#define CK_CRITTER_H

#include "ck_api.h"

namespace fallout {
    struct Object;
}

// passed from lua
struct CritterLuaSpawnParams {
    const char* tag = nullptr;
    int elevation = 0;
    int script_index = -1;
    int team = -1;
    int rotation = 0;
    int damage_flags = 0;
};

namespace ck::critter {
    fallout::Object* spawn(int pid, int tile, const CritterLuaSpawnParams& spawn_params);
    void assign_script(fallout::Object* critter, int script_index);
    bool kill(fallout::Object* object);
}

CK_API fallout::Object* ck_critter_spawn(int pid, int tile, CritterLuaSpawnParams* params);
CK_API int ck_anim_begin(void* ptr, int request_options);
CK_API int ck_take_out_weapon(fallout::Object* critter);
CK_API int ck_critter_anim_move_to(fallout::Object* critter, int tile, int elevation, int delay);
CK_API int ck_critter_anim_run_to(fallout::Object* critter, int tile, int elevation, int delay);
CK_API int ck_critter_anim_face_to(fallout::Object* critter, int tile);
CK_API int ck_critter_anim_play(fallout::Object* critter, int anim_id, int delay);
CK_API int ck_critter_anim_clear(fallout::Object* critter);
CK_API int ck_anim_end();
CK_API bool ck_critter_is_busy(fallout::Object* critter);
CK_API bool ck_critter_process_turn(fallout::Object* critter);

CK_API bool ck_critter_bind(fallout::Object* object);
CK_API bool ck_critter_kill(fallout::Object* object);
CK_API void ck_critter_handle_dead_critter_spawn(int id, int pid, int tile);

#endif
