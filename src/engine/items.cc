#include "utils/utils.h"
#include "engine/items.h"

#include "fallout2-ce/item.h"

#include "utils/log.h"
static constexpr logging::Context logger{"ck_item.cc"};

namespace fallout {
    bool critterFlagCheck(const ProtoId& protoId, CritterFlags flag);
    int protoGetProto(const ProtoId &protoId, Proto **protoPtr);

    // object.cc
    int objectDestroy(Object* object, Rect* rect);
    int objectCreateWithProtoId(Object** objectPtr, const ProtoId& protoId);
    int objectSetLocation(Object* obj, int tile, MapElevation elevation, Rect* rect);
    int _obj_disconnect(Object* obj, Rect* rect);
    // inventory.cc
    int objectGetCarriedQuantityByProtoId(Object* obj, const ProtoId& protoId);
    int inventoryEquipFunc(Object* critter, Object* item, Hand handIndex, bool animate);
}

namespace ck::items {
    void clear_inventory(fallout::Object* object) {
        fallout::Inventory* inventory = &(object->data.inventory);

        if (inventory && inventory->items) {
            for (int i = inventory->length - 1; i >= 0; i--) {
                fallout::Object *item = inventory->items[i].item;
                int qty = inventory->items[i].quantity;

                if (item) {
                    fallout::itemRemove(object, item, qty);
                    fallout::objectDestroy(item, nullptr);
                }
            }
        }
    }

    fallout::Object* inventory_add(fallout::Object* container, int item_pid, int count) {
      if (!container || count < 1) return nullptr;

      fallout::Proto* proto = nullptr;
      fallout::ProtoId item_proto_id(item_pid);

      if (fallout::protoGetProto(item_proto_id, &proto) == -1 || !proto) {
        return nullptr;
      }

      fallout::Object* new_item = nullptr;
      if (fallout::objectCreateWithProtoId(&new_item, item_proto_id) == -1 || !new_item) {
        return nullptr;
      }

      fallout::objectSetLocation(new_item, 0, ck::map::elevation(fallout::gElevation), nullptr);

      if (fallout::itemAdd(container, new_item, count) != 0) {
        fallout::objectDestroy(new_item, nullptr);
        return nullptr;
      }

      fallout::_obj_disconnect(new_item, nullptr);

      if (fallout::critterFlagCheck(fallout::ProtoId(container->pid),
                                    fallout::CritterFlags(fallout::CRITTER_NO_STEAL))) {
        logger.info("DROPPING ITEMS ON THE GROUND");
        fallout::itemDropAll(container, container->tile);
        return nullptr;
      }

      return new_item;
    }
}

int ck_inventory_count(fallout::Object* container, int item_pid) {
	if (!container) return 0;

	return fallout::objectGetCarriedQuantityByProtoId(container, fallout::ProtoId(item_pid));
}

fallout::Object* ck_inventory_add(fallout::Object* container, int item_pid, int count) {
	return ck::items::inventory_add(container, item_pid, count);
}

int ck_total_inventory_count(fallout::Object *object) {
    CK_ENSURE_VALID_OBJECT(object);
    return object->data.inventory.length;
}

int ck_item_get_type(fallout::Object* item) {
    if (item == nullptr) return -1;
    return static_cast<int>(fallout::itemGetType(item));
}

bool ck_inventory_add_loaded_weapon(fallout::Object* owner, int weapon_pid, int ammo_pid, int ammo_qty) {
    if (owner == nullptr) return false;

    fallout::Object* weapon = nullptr;
    if (fallout::objectCreateWithProtoId(&weapon, fallout::ProtoId(weapon_pid)) == 0) {
        return false;
    }

    weapon->data.item.weapon.ammoTypePid = ammo_pid;
    weapon->data.item.weapon.ammoQuantity = ammo_qty;

    if (fallout::itemAdd(owner, weapon, 1) != 0) {
        fallout::objectDestroy(weapon, nullptr);
        return false;
    }

    return true;
}

bool ck_inventory_equip(fallout::Object* critter, fallout::Object* item, int hand) {
    if (critter == nullptr || item == nullptr) return false;

    return fallout::inventoryEquipFunc(critter, item, static_cast<fallout::Hand>(hand), false) == 0;
}

bool ck_get_inventory_item(fallout::Object *object, int index, int *out_pid, int *out_qty) {
    CK_ENSURE_VALID_OBJECT(object);
    fallout::Inventory *inv = &(object->data.inventory);
    if (!inv || !inv->items || index < 0 || index >= inv->length) return false;

    fallout::Object *item = inv->items[index].item;
    if (!item) return false;

    *out_pid = item->pid;
    *out_qty = inv->items[index].quantity;
    return true;
}
