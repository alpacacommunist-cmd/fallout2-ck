#include <cstddef>
#include "fallout2-ce/obj_types.h"
#include "fallout2-ce/animation_defs.h"
#include "fallout2-ce/combat_defs.h"
#include "scripts.h"

void validate_combat_enums() {
    using namespace fallout;

    static_assert(COMBAT_STATE_OUT_COMBAT == 0x00, "🚨 COMBAT_STATE_OUT_COMBAT mismatch!");
    static_assert(COMBAT_STATE_IN_COMBAT == 0x01, "🚨 COMBAT_STATE_IN_COMBAT mismatch!");
    static_assert(COMBAT_STATE_PLAYER_TURN == 0x02, "🚨 COMBAT_STATE_PLAYER_TURN mismatch!");
    static_assert(COMBAT_STATE_EXIT_REQUESTED == 0x08, "🚨 COMBAT_STATE_EXIT_REQUESTED mismatch!");
}

void validate_dam_enum() {
    using namespace fallout;

    static_assert(sizeof(Dam) == 4, "🚨 Dam size mismatch!");
    static_assert(offsetof(CritterCombatData, results) == 8, "🚨 CritterCombatData.results offset mismatch!");

    static_assert(DAM_NONE == 0x00, "🚨 DAM_NONE mismatch!");
    static_assert(DAM_KNOCKED_OUT == 0x01, "🚨 DAM_KNOCKED_OUT mismatch!");
    static_assert(DAM_KNOCKED_DOWN == 0x02, "🚨 DAM_KNOCKED_DOWN mismatch!");
    static_assert(DAM_CRIP_LEG_LEFT == 0x04, "🚨 DAM_CRIP_LEG_LEFT mismatch!");
    static_assert(DAM_CRIP_LEG_RIGHT == 0x08, "🚨 DAM_CRIP_LEG_RIGHT mismatch!");
    static_assert(DAM_CRIP_ARM_LEFT == 0x10, "🚨 DAM_CRIP_ARM_LEFT mismatch!");
    static_assert(DAM_CRIP_ARM_RIGHT == 0x20, "🚨 DAM_CRIP_ARM_RIGHT mismatch!");
    static_assert(DAM_BLIND == 0x40, "🚨 DAM_BLIND mismatch!");
    static_assert(DAM_DEAD == 0x80, "🚨 DAM_DEAD mismatch!");
    static_assert(DAM_KNOCKOUT_WOKEN == 0x40000000, "🚨 DAM_KNOCKOUT_WOKEN mismatch!");
    static_assert(DAM_CRIP == 0x7C, "🚨 DAM_CRIP mismatch!");
}

void validate_object_flags() {
    using namespace fallout;

    // Boundary & high-bit flags
    static_assert(OBJECT_HIDDEN == 0x01, "🚨 OBJECT_HIDDEN mismatch!");
    static_assert(OBJECT_NO_SAVE == 0x04, "🚨 OBJECT_NO_SAVE mismatch!");
    static_assert(OBJECT_NO_BLOCK == 0x10, "🚨 OBJECT_NO_BLOCK mismatch!");
    static_assert(OBJECT_SHOOT_THRU == 0x80000000, "🚨 OBJECT_SHOOT_THRU mismatch!");

    // Equipment & composite masks used by Lua inventory/actions
    static_assert(OBJECT_IN_LEFT_HAND == 0x1000000, "🚨 OBJECT_IN_LEFT_HAND mismatch!");
    static_assert(OBJECT_IN_RIGHT_HAND == 0x2000000, "🚨 OBJECT_IN_RIGHT_HAND mismatch!");
    static_assert(OBJECT_WORN == 0x4000000, "🚨 OBJECT_WORN mismatch!");
    static_assert(OBJECT_EQUIPPED == (OBJECT_IN_LEFT_HAND | OBJECT_IN_RIGHT_HAND | OBJECT_WORN), "🚨 OBJECT_EQUIPPED mismatch!");
    static_assert(OBJECT_OPEN_DOOR == (OBJECT_SHOOT_THRU | OBJECT_LIGHT_THRU | OBJECT_NO_BLOCK), "🚨 OBJECT_OPEN_DOOR mismatch!");
}

void validate_object_data_structure() {
    using namespace fallout;

    static_assert(sizeof(InventoryItem) == 16, "🚨 InventoryItem size mismatch!");
    static_assert(sizeof(Inventory) == 16, "🚨 Inventory size mismatch!");
    static_assert(sizeof(ItemObjectData) == 8, "🚨 ItemObjectData size mismatch!");
    static_assert(sizeof(SceneryObjectData) == 8, "🚨 SceneryObjectData size mismatch!");
    static_assert(sizeof(MiscObjectData) == 16, "🚨 MiscObjectData size mismatch!");
    static_assert(sizeof(CritterCombatData) == 32, "🚨 CritterCombatData size mismatch!");
    static_assert(sizeof(CritterObjectData) == 56, "🚨 CritterObjectData size mismatch!");
    static_assert(sizeof(ObjectData) == 72, "🚨 ObjectData size mismatch!");

    static_assert(offsetof(ObjectData, inventory) == 0, "🚨 ObjectData.inventory offset mismatch!");
    static_assert(offsetof(ObjectData, critter) == 16, "🚨 ObjectData.critter offset mismatch!");
    static_assert(offsetof(ObjectData, flags) == 16, "🚨 ObjectData.flags offset mismatch!");
    static_assert(offsetof(ObjectData, item) == 20, "🚨 ObjectData.item offset mismatch!");
    static_assert(offsetof(ObjectData, scenery) == 20, "🚨 ObjectData.scenery offset mismatch!");
    static_assert(offsetof(ObjectData, misc) == 20, "🚨 ObjectData.misc offset mismatch!");

    static_assert(offsetof(CritterObjectData, combat) == 8, "🚨 CritterObjectData.combat offset mismatch!");
    static_assert(offsetof(CritterObjectData, hp) == 40, "🚨 CritterObjectData.hp offset mismatch!");
    static_assert(offsetof(CritterObjectData, radiation) == 44, "🚨 CritterObjectData.radiation offset mismatch!");
    static_assert(offsetof(CritterObjectData, poison) == 48, "🚨 CritterObjectData.poison offset mismatch!");

    static_assert(sizeof(WeaponObjectData) == 8, "🚨 WeaponObjectData size mismatch!");
    static_assert(sizeof(AmmoItemData) == 4, "🚨 AmmoItemData size mismatch!");
    static_assert(sizeof(MiscItemData) == 4, "🚨 MiscItemData size mismatch!");
    static_assert(sizeof(KeyItemData) == 4, "🚨 KeyItemData size mismatch!");
}

void validate_rotation_enum() {
    using namespace fallout;

    static_assert(sizeof(Rotation) == 4, "🚨 Rotation size mismatch!");
    static_assert(offsetof(Object, rotation) == 28, "🚨 Object.rotation offset mismatch!");

    static_assert(ROTATION_INVALID == -1, "🚨 ROTATION_INVALID mismatch!");
    static_assert(ROTATION_NE == 0, "🚨 ROTATION_NE mismatch!");
    static_assert(ROTATION_E == 1, "🚨 ROTATION_E mismatch!");
    static_assert(ROTATION_SE == 2, "🚨 ROTATION_SE mismatch!");
    static_assert(ROTATION_SW == 3, "🚨 ROTATION_SW mismatch!");
    static_assert(ROTATION_W == 4, "🚨 ROTATION_W mismatch!");
    static_assert(ROTATION_NW == 5, "🚨 ROTATION_NW mismatch!");
    static_assert(ROTATION_COUNT == 6, "🚨 ROTATION_COUNT mismatch!");
}

void validate_object_structure() {
    using namespace fallout;
    static_assert(sizeof(Object) == 160, "🚨 fallout::Object size changed, refresh lua header!");

    static_assert(offsetof(Object, data) == 48, "🚨 fields.data offsets missmatch!");
    static_assert(offsetof(Object, pid) == 120, "🚨 fields.pid offsets missmatch!");
    static_assert(offsetof(Object, owner) == 144, "🚨 fields.owner offsets missmatch!");
}

void validate_animation_enums() {
    using namespace fallout;

    static_assert(ANIMATION_REQUEST_NONE == 0x00, "🚨 ANIMATION_REQUEST_NONE mismatch!");
    static_assert(ANIMATION_REQUEST_UNRESERVED == 0x01, "🚨 ANIMATION_REQUEST_UNRESERVED mismatch!");
    static_assert(ANIMATION_REQUEST_RESERVED == 0x02, "🚨 ANIMATION_REQUEST_RESERVED mismatch!");
    static_assert(ANIMATION_REQUEST_NO_STAND == 0x04, "🚨 ANIMATION_REQUEST_NO_STAND mismatch!");
    static_assert(ANIMATION_REQUEST_PING == 0x100, "🚨 ANIMATION_REQUEST_PING mismatch!");
    static_assert(ANIMATION_REQUEST_INSIGNIFICANT == 0x200, "🚨 ANIMATION_REQUEST_INSIGNIFICANT mismatch!");
}

void validate_script_structure() {
    using namespace fallout;
    static_assert(sizeof(Script) == sizeof(fallout::Script), "Sanity check");
    // Exact byte offsets on 64-bit ABI (pointers = 8 bytes):
    static_assert(offsetof(Script, flags) == 16, "🚨 Script.flags offset mismatch!");
    static_assert(offsetof(Script, program) == 24, "🚨 Script.program offset mismatch!");
    static_assert(offsetof(Script, fixedParam) == 52, "🚨 Script.fixedParam offset mismatch!");
    static_assert(offsetof(Script, owner) == 56, "🚨 Script.owner offset mismatch!");
    static_assert(offsetof(Script, source) == 64, "🚨 Script.source offset mismatch!");
    static_assert(offsetof(Script, target) == 72, "🚨 Script.target offset mismatch!");
    static_assert(offsetof(Script, actionBeingUsed) == 80, "🚨 Script.actionBeingUsed offset mismatch!");
    static_assert(offsetof(Script, procs) == 100, "🚨 Script.procs offset mismatch!");
    static_assert(offsetof(Script, overriddenSelf) == 240, "🚨 Script.overriddenSelf offset mismatch!");
    static_assert(sizeof(Script) == 248, "🚨 fallout::Script size changed, refresh lua header!");
}
