#include "utils/fallout/types.h"
#include "ck_ids.h"
#include "utils.h"

#include "lua/proxy/state.h"
#include "runtime/mods.h"
#include "runtime/objects_registry/registry.h"
#include "runtime/proto_registry/registry.h"
#include "object/critter/ck_critter.h"
#include "engine/objects.h"
#include "engine/scripts.h"
#include "game/common.h"

#include "fallout2-ce/animation.h"

#include <cstring>

#include "utils/log.h"
static constexpr logging::Context logger{"ck_critter.cc"};

namespace ck::stats {
    // ck_stats.cc
	int critter_adjust_hp(fallout::Object* critter, int target_hp);
}

namespace fallout {
    extern Object* gDude;

    enum Hand : int { HAND_LEFT, HAND_RIGHT, HAND_COUNT, };
    int inventoryEquipFunc(Object* critter, Object* item, Hand hand, bool animate);

	void _combat_ai(Object* a1, Object* a2);
    Object* _ai_search_inven_weap(Object* critter, bool checkRequiredActionPoints, Object* defender);
	bool _combatai_want_to_join(Object* a1);
    void _combat_turn_run();

    Object* objectFindFirstAtLocation(int elevation, int tile);
    Object* objectFindNextAtLocation();

    WeaponAnimation weaponGetAnimationCode(Object* weapon);
}

namespace ck::critter {
	static fallout::Object* create(int pid, int tile, const CritterLuaSpawnParams& params) {
        // std::string tag = params.tag;
        int map_id = game::common::current_map_id();

        // Check if state json exists for given tag
		proxy::ObjectState state = proxy::get_object_state(map_id, params.tag);

        int rotation = params.rotation;
        if (state.tile != -1) tile = state.tile;
        if (state.rotation != -1) rotation = state.rotation;

		fallout::Object* critter = ck_object_create(pid, tile, fallout::gElevation, true);

		if (critter != nullptr) {
            Proto* proto = ck::proto::registry::get(pid);
            if (proto) critter->scriptIndex = proto->get_sid();

            fallout::Rotation fallout_rotation = static_cast<fallout::Rotation>(rotation);
            if (fallout_rotation != fallout::Rotation::ROTATION_INVALID) critter->rotation = fallout_rotation;

            if (state.hp > 0) ck::stats::critter_adjust_hp(critter, state.hp);

            if (state.injuries != 0) {
                critter->data.critter.combat.results |= static_cast<fallout::Dam>(state.injuries);
            }

            return critter;
        }

		return nullptr;
	}

    static void handle_dead_critter_spawn(int id, int pid, int tile, int elevation = fallout::gElevation) {
        fallout::Object* corpse = ck::object::find_id_at(tile, elevation, id);

        // Mod specifies custom name/description (for look_at/examine).
        // Assign allocated pid to cid to enable custom messages (temp workaround)
        // critter.cc (critterGetName(Object* obj)
        if (corpse != nullptr) {
            logger.debug("Critter {} is dead, corpse found (pid is written to object->`cid`)", pid);

            corpse->cid = pid;
        } else {
            // TODO: remove from state.db (if respawn)
            logger.debug("Removing respawning critter from state.db: {} (dead, corpse not found)", pid);
        }
    }

    void assign_script(fallout::Object* critter, int script_index) {
        // Script index explicitly passed from LUA
        if (script_index != -1) {
            ck::script::assign_script_index_to_object(script_index, critter);
            ck::script::kick_off_map_updates_for_sid(critter->sid);

            logger.info("PID {} uses script_index: {} (passed explicitly)", critter->pid, script_index);
            return;
        }

        // Critter has PROTOTYPE script
        if (critter->scriptIndex != -1) {
            ck::script::assign_proto_script(critter);
            ck::script::kick_off_map_updates_for_sid(critter->sid);

            logger.info("PID {} uses script_index: {} (proto)", critter->pid, critter->scriptIndex);
            return;
        }

        // Otherwise assign custom script
        int custom_script_index = ck::ids::next_script_index(ck::mods::current_mod_id(), ck::ids::object_type(critter->pid));
        if (custom_script_index == -1) {
            return;
        } else {
            ck::script::assign_script_index_to_object(custom_script_index, critter);
            logger.info("PID {} uses script_index: {} (custom)", critter->pid, critter->scriptIndex);
        }
    }

    fallout::Object* spawn(int pid, int tile, const CritterLuaSpawnParams& params) {
        fallout::Object* critter = create(pid, tile, params);
        if (critter == nullptr) return nullptr;

        int critter_id = registry::created::add(critter, params.tag, mods::current_mod_id());
        if (critter_id == -1) return nullptr;

        ck::critter::assign_script(critter, params.script_index);

        if (params.team != -1) {
            critter->data.critter.combat.team = params.team;
            logger.debug("Assigned team ID: {} to critter {}", params.team, params.tag);
        }

        return critter;
	}

	bool kill(fallout::Object* object) {
		const auto* registry_object = ck::registry::get(object);
		if (!registry_object || !registry_object->object) return false;

        const Proto* proto = ck::proto::registry::get(ck::ids::clean_pid(object->pid));

        // let fallout2-ce handle the corpse
		object->flags &= ~fallout::ObjectFlags::OBJECT_NO_SAVE;

        if (proto) {
            logger.debug("Killed critter {} identified as custom prototype", proto->pid);
            // store pid for proto messages
            object->cid = proto->packed_pid();
            // reset pid for savegames
            object->pid = ck::ids::make_packed_pid(proto->source_pid, proto->object_type);

            logger.debug("OBJECT_NO_SAVE removed, PID set to: {}, CUSTOM pid saved to `cid`: {}",
                         object->pid, object->cid);
        }

		return true;
	}
}

fallout::Object* ck_critter_spawn(int pid, int tile, CritterLuaSpawnParams* params) {
    if (!params) return nullptr;

	return ck::critter::spawn(pid, tile, *params);
}

int ck_anim_begin(void* ptr, int request_options) {
	return fallout::reg_anim_begin(static_cast<fallout::AnimationRequestOptions>(request_options));
}

int ck_take_out_weapon(fallout::Object* critter) {
    CK_ENSURE_VALID_OBJECT(critter);

    fallout::Object* weapon = fallout::_ai_search_inven_weap(critter, false, nullptr);
    if (!weapon) return -1;

    fallout::WeaponAnimation weapon_anim_code = fallout::weaponGetAnimationCode(weapon);
    return fallout::inventoryEquipFunc(critter, weapon, fallout::Hand::HAND_RIGHT, false);
}

int ck_critter_anim_move_to(fallout::Object* critter, int tile, int elevation, int delay) {
    CK_ENSURE_VALID_OBJECT(critter);
	return fallout::animationRegisterMoveToTile(critter, tile, ck::utils::types::map_elevation(elevation), -1, delay);
}

int ck_critter_anim_run_to(fallout::Object* critter, int tile, int elevation, int delay) {
    CK_ENSURE_VALID_OBJECT(critter);
    return fallout::animationRegisterRunToTile(critter, tile, ck::utils::types::map_elevation(elevation), -1, delay);
}

int ck_critter_anim_face_to(fallout::Object* critter, int tile) {
    CK_ENSURE_VALID_OBJECT(critter);
    return fallout::animationRegisterRotateToTile(critter, tile);
}

int ck_critter_anim_play(fallout::Object* critter, int anim_id, int delay) {
    CK_ENSURE_VALID_OBJECT(critter);
	return fallout::animationRegisterAnimate(critter, static_cast<fallout::AnimationType>(anim_id), delay);
}

int ck_critter_anim_clear(fallout::Object* critter) {
    CK_ENSURE_VALID_OBJECT(critter);
	return fallout::reg_anim_clear(critter);
}

int ck_anim_end() {
	return fallout::reg_anim_end();
}

bool ck_critter_is_busy(fallout::Object* critter) {
    CK_ENSURE_VALID_OBJECT(critter);
	return fallout::animationIsBusy(critter) == -1;
}

bool ck_critter_process_turn(fallout::Object* critter) {
    CK_ENSURE_VALID_OBJECT(critter);

	if (critter->data.critter.combat.ap <= 0) {
		fallout::_combat_turn_run();
		return true;
	}

	if (fallout::_combatai_want_to_join(critter)) {
		fallout::_combat_ai(critter, nullptr);
	} else {
		critter->data.critter.combat.ap = 0;
		fallout::_combat_turn_run();
	}

	return true;
}

bool ck_critter_kill(fallout::Object* object) {
    if (object == nullptr) return false;
	return ck::critter::kill(object);
}

void ck_critter_handle_dead_critter_spawn(int id, int pid, int tile) {
    ck::critter::handle_dead_critter_spawn(id, pid, tile);
}
