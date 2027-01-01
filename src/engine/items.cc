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

int ck_item_get_type(fallout::Object* item) {
    if (item == nullptr) return -1;
    return static_cast<int>(fallout::itemGetType(item));
}

bool ck_item_equip(fallout::Object* critter, fallout::Object* item, int hand) {
    if (critter == nullptr || item == nullptr) return false;

    return fallout::inventoryEquipFunc(critter, item, static_cast<fallout::Hand>(hand), false) == 0;
}

