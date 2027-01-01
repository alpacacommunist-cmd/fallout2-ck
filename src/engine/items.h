// src/object/ck_item.h
#ifndef CK_ITEM_H
#define CK_ITEM_H

#include "ck_api.h"
#include "engine/objects.h"

namespace ck::items {
	void clear_inventory(fallout::Object* object);
  fallout::Object* inventory_add(fallout::Object* container, int item_pid, int count);
}

CK_API fallout::Object* ck_inventory_add(fallout::Object* container, int item_pid, int count);
CK_API int ck_inventory_count(fallout::Object* container, int item_pid);
CK_API int ck_item_get_type(fallout::Object* item);
CK_API bool ck_inventory_add_loaded_weapon(fallout::Object* owner, int weapon_pid, int ammo_pid, int ammo_qty);
CK_API int ck_total_inventory_count(fallout::Object* object);
CK_API bool ck_inventory_equip(fallout::Object* critter, fallout::Object* item, int hand);
CK_API bool ck_get_inventory_item(fallout::Object* object, int index, int* out_pid, int* out_qty);
#endif
