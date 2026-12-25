#include "utils/utils.h"
#include "utils/ck_ids.h"

#include "engine/messages.h"
#include "engine/scripts.h"
#include "runtime/proto_registry/registry.h"

#include <unordered_map>

#include "fallout2-ce/obj_types.h"

#include "utils/log.h"
static constexpr logging::Context logger{"ck_item_proto.cc"};

namespace fallout {
    Object* objectFindFirstAtElevation(MapElevation elevation);
    Object* objectFindNextAtElevation();
    int objectSetScriptFromProto(Object* object, int* sidPtr);
}

namespace ck::proto::registry::item {
    namespace {
      // Maps saved custom PIDs to runtime PIDs of the current session.
      // Populated by Lua during save load (via `proto_register_item_translation`)
      // because runtime PIDs may shift if mod load order changes.
      std::unordered_map<int, int> id_translation_table;
    }

    void clear_translations() {
      id_translation_table.clear();
    }

    void register_translation(int saved_pid, int current_pid) {
      id_translation_table[saved_pid] = current_pid;
    }

    // Temporarily reverts a custom item to its vanilla `source_pid` before saving
    // so the vanilla `.sav` file stays valid and loadable even if the mod is removed.
    // The custom runtime PID is stashed in `object->id` for restoration.
    static void prepare_item_for_save(fallout::Object* object) {
        Proto* proto = ck::proto::registry::get(object->pid);
        if (!proto || !ck::ids::is_item(object)) return;

        object->id  = object->pid;
        object->pid = proto->source_pid;
        object->sid = -1;
        object->scriptIndex = proto->source_sid;

        if (proto->source_fid != proto->get_fid()) object->fid = proto->source_fid;
    }

    // Restores a custom item's runtime PID, script, and artwork after loading a save,
    // translating the stashed PID from `object->id` via `id_translation_table`.
    static void restore_object_after_save(fallout::Object* object) {
        auto it = id_translation_table.find(object->id);
        if (it != id_translation_table.end()) {
            Proto* proto = ck::proto::registry::get(it->second);
            if (!proto || !ck::ids::is_item(object)) return;

            object->pid = proto->pid;
            object->scriptIndex = proto->get_sid();
            object->id = 0;

            fallout::objectSetScriptFromProto(object, &object->sid);
            logger.debug("restored sid: {}, index: {}", object->sid, object->scriptIndex);

            if (proto->source_fid != proto->get_fid()) object->fid = proto->get_fid();
        }
    }

    // Sanitize custom items before saving (Prepare) or restore them back to runtime
    // custom prototypes after loading a save or entering a map (Restore).
    void sync_custom_items_on_map(registry::SyncMode mode) {
        for (int elevation = 0; elevation < 3; elevation++) {
            fallout::Object* object = fallout::objectFindFirstAtElevation(fallout::MapElevation(elevation));

            while (object != nullptr) {
                if (mode == registry::SyncMode::Prepare) {
                    if (ck::ids::is_ck_pid(object->pid)) {
                        prepare_item_for_save(object);
                    }
                } else { // SyncMode::Restore
                    if (ck::ids::is_ck_pid(object->id)) {
                        restore_object_after_save(object);
                    }
                }

                fallout::Inventory* inventory = &(object->data.inventory);
                if (inventory && inventory->items) {
                    for (int i = 0; i < inventory->length; i++) {
                        fallout::Object* item = inventory->items[i].item;
                        if (!item) continue;

                        if (mode == registry::SyncMode::Prepare) {
                            if (ck::ids::is_ck_pid(item->pid)) {
                                prepare_item_for_save(item);
                            }
                        } else { // SyncMode::Restore
                            if (ck::ids::is_ck_pid(item->id)) {
                                restore_object_after_save(item);
                            }
                        }
                    }
                }

                object = fallout::objectFindNextAtElevation();
            }
        }
    }

    int allocate(int source_pid, const ItemProtoFFI &ffi_data) {
        Proto *proto = registry::build_generic_prototype(source_pid, ffi_data.lua_tag);
        if (!proto) return -1;

        proto->set_allowed_procs(ffi_data.allowed_procs);
        if (proto->has_custom_procs) {
            registry::bind_prototype_script(proto);
        }

        auto item = proto->as_item();

        if (ffi_data.weight != -1) item.set_weight(ffi_data.weight);
        if (ffi_data.price != -1) item.set_price(ffi_data.price);

        if (ffi_data.inv_fid && ck::ids::is_ck_frm(ffi_data.inv_fid)) {
            item.set_inventory_fid(ffi_data.inv_fid);
        }

        if (ffi_data.ground_fid && ck::ids::is_ck_frm(ffi_data.ground_fid)) {
            proto->set_fid(ffi_data.ground_fid);
        }

        if (proto->is_proc_allowed(static_cast<int>(ck::script::Proc::USE))) {
            item.set_can_use(proto->is_proc_allowed(static_cast<int>(ck::script::Proc::USE)));
        }

        int msg_name_id = proto->get_msg_id();
        if (!utils::is_blank(ffi_data.name)) {
            ck::messages::add_string("pro_item.msg", msg_name_id, ffi_data.name);
        }

        if (!utils::is_blank(ffi_data.description)) {
            ck::messages::add_string("pro_item.msg", msg_name_id + 1, ffi_data.description);
        }

        return proto->packed_pid();
    }
}

// FFI
int ck_item_proto_register(int source_pid, const ItemProtoFFI* ffi_data) {
    if (!ffi_data || ck::utils::is_blank(ffi_data->lua_tag)) return -1;

    return ck::proto::registry::item::allocate(source_pid, *ffi_data);
}

void proto_clear_item_translations() {
    ck::proto::registry::item::clear_translations();
}

void proto_register_item_translation(int saved_pid, int current_pid) {
    ck::proto::registry::item::register_translation(saved_pid, current_pid);
}
