#include "ck_ids.h"
#include "system/encoding.h"

#include "fallout2-ce/game_dialog.h"
#include "fallout2-ce/scripts.h"

#include "script/ck_script.h"

#include "log.h"
static constexpr logging::Context logger{"ck_script.cc"};

namespace fallout {
    int objectSetScriptFromProto(Object* object, int* sidPtr);
}

namespace ck::script {
    // PROCS
    static_assert(static_cast<int>(Proc::NO_PROC) == fallout::SCRIPT_PROC_NO_PROC);
    static_assert(static_cast<int>(Proc::START) == fallout::SCRIPT_PROC_START);
    static_assert(static_cast<int>(Proc::SPATIAL) == fallout::SCRIPT_PROC_SPATIAL);
    static_assert(static_cast<int>(Proc::DESCRIPTION) == fallout::SCRIPT_PROC_DESCRIPTION);
    static_assert(static_cast<int>(Proc::PICKUP) == fallout::SCRIPT_PROC_PICKUP);
    static_assert(static_cast<int>(Proc::DROP) == fallout::SCRIPT_PROC_DROP);
    static_assert(static_cast<int>(Proc::USE) == fallout::SCRIPT_PROC_USE);
    static_assert(static_cast<int>(Proc::USE_OBJ_ON) == fallout::SCRIPT_PROC_USE_OBJ_ON);
    static_assert(static_cast<int>(Proc::USE_SKILL_ON) == fallout::SCRIPT_PROC_USE_SKILL_ON);
    static_assert(static_cast<int>(Proc::TALK) == fallout::SCRIPT_PROC_TALK);
    static_assert(static_cast<int>(Proc::CRITTER) == fallout::SCRIPT_PROC_CRITTER);
    static_assert(static_cast<int>(Proc::COMBAT) == fallout::SCRIPT_PROC_COMBAT);
    static_assert(static_cast<int>(Proc::DAMAGE) == fallout::SCRIPT_PROC_DAMAGE);
    static_assert(static_cast<int>(Proc::MAP_ENTER) == fallout::SCRIPT_PROC_MAP_ENTER);
    static_assert(static_cast<int>(Proc::MAP_EXIT) == fallout::SCRIPT_PROC_MAP_EXIT);
    static_assert(static_cast<int>(Proc::CREATE) == fallout::SCRIPT_PROC_CREATE);
    static_assert(static_cast<int>(Proc::DESTROY) == fallout::SCRIPT_PROC_DESTROY);
    static_assert(static_cast<int>(Proc::LOOK_AT) == fallout::SCRIPT_PROC_LOOK_AT);
    static_assert(static_cast<int>(Proc::TIMED) == fallout::SCRIPT_PROC_TIMED);
    static_assert(static_cast<int>(Proc::MAP_UPDATE) == fallout::SCRIPT_PROC_MAP_UPDATE);
    static_assert(static_cast<int>(Proc::PUSH) == fallout::SCRIPT_PROC_PUSH);
    static_assert(static_cast<int>(Proc::IS_DROPPING) == fallout::SCRIPT_PROC_IS_DROPPING);
    static_assert(static_cast<int>(Proc::COMBAT_IS_STARTING) == fallout::SCRIPT_PROC_COMBAT_IS_STARTING);
    static_assert(static_cast<int>(Proc::COMBAT_IS_OVER) == fallout::SCRIPT_PROC_COMBAT_IS_OVER);
    static_assert(static_cast<int>(Proc::COUNT) == fallout::SCRIPT_PROC_COUNT, "Proc count mismatch!");

	static int last_dialog_choice = -1;

	static fallout::Program gDummyProgram;
    fallout::Program* program_get_dummy() {
		return &gDummyProgram;
	}

    void set_last_dialog_choice(int option_index) {
        last_dialog_choice = option_index;
    }

    bool proc_enabled(fallout::Script* script, int proc) {
        if (script->procs[proc] == fallout::SCRIPT_PROC_NO_PROC) {
            logger.debug("PROC DISABLED: {} for index: {}", proc, script->index);
        }

        return script->procs[proc] != fallout::SCRIPT_PROC_NO_PROC;
    }

    void disable_proc(fallout::Script* script, int proc) {
        script->procs[proc] = fallout::SCRIPT_PROC_NO_PROC;
    }

    void enable_proc(fallout::Script* script, int proc) {
        script->procs[proc] = proc;
    }

    void enable_proc_for_object(fallout::Object* object, int proc) {
        fallout::Script* script;
        fallout::scriptGetScript(object->sid, &script);

        if (script) enable_proc(script, proc);
    }

    void disable_proc_for_object(fallout::Object* object, int proc) {
        fallout::Script* script;
        fallout::scriptGetScript(object->sid, &script);

        if (script) disable_proc(script, proc);
    }

    void enable_proc_for_script_index(int script_index, int proc) {
    }

    void reset_vars(fallout::Script* script) {
        if (script) script->localVarsCount = 0;
    }

    void set_no_save(int sid) {
        fallout::Script* script;
        fallout::scriptGetScript(sid, &script);

        if (script != nullptr) script->flags |= fallout::SCRIPT_FLAG_NO_SAVE;
    }

    int index(fallout::Script* script) { return script->index; }
    int param(fallout::Script* script) { return script->fixedParam; }
    fallout::Object* owner(fallout::Script* script) { return script->owner; }
    fallout::Object* source(fallout::Script* script) { return script->source; }
    int owner_id(fallout::Script* script) { return script->owner ? script->owner->id : -1; }

    void overrides(fallout::Script* script, int value) {
        script->scriptOverrides = value;
    }

    void kick_off_map_updates_for_sid(int sid) {
        if (sid == -1) return;

        fallout::scriptExecProc(sid, fallout::SCRIPT_PROC_START);
        fallout::scriptExecProc(sid, fallout::SCRIPT_PROC_MAP_ENTER);
    }

    void disable_map_updates_for_object(fallout::Object* object) {
        fallout::Script* script;
        fallout::scriptGetScript(object->sid, &script);

        if (script != nullptr) {
            disable_proc(script, fallout::SCRIPT_PROC_TIMED);
            disable_proc(script, fallout::SCRIPT_PROC_CRITTER);
            disable_proc(script, fallout::SCRIPT_PROC_MAP_UPDATE);

            logger.debug("Disabled PROC_CRITTER, PROC_MAP_UPDATE, PROC_TIMED for pid: {}", object->pid);
        }
    }

    void enable_map_updates_for_object(fallout::Object* object) {
        fallout::Script* script;
        fallout::scriptGetScript(object->sid, &script);

        if (script != nullptr) {
            enable_proc(script, fallout::SCRIPT_PROC_TIMED);
            enable_proc(script, fallout::SCRIPT_PROC_CRITTER);
            enable_proc(script, fallout::SCRIPT_PROC_MAP_UPDATE);

            logger.debug("enabling map_update for SID: {}", script->sid);
        }
    }

    // Removes both current script and scriptIndex
    void remove_object_script(fallout::Object* object) {
        if (object->sid != -1) fallout::scriptRemove(object->sid);
        object->scriptIndex = -1;
    }

    void assign_proto_script(fallout::Object* object) {
        ck::script::remove_object_script(object);

        fallout::objectSetScriptFromProto(object, &object->sid);
        ck::script::set_no_save(object->sid);
    }

    void assign_script_index_to_object(int script_index, fallout::Object* object) {
        ck::script::remove_object_script(object);

        fallout::scriptAdd(&object->sid, static_cast<fallout::ScriptType>(ck::ids::script_type_for_object(object)));

        fallout::Script* script;
        fallout::scriptGetScript(object->sid, &script);

        if (script != nullptr) {
            object->scriptIndex = script_index;
            script->ownerId = object->id;
            script->owner = object;

            script->index = script_index;
            script->flags |= fallout::SCRIPT_FLAG_NO_SAVE;
        }
    }

	int dialog_init_ui() {
		return fallout::_gdialogInitFromScript(fallout::HeadFrmId(), fallout::HeadFidget(0));
	}

	void dialog_set_reply(const char* text) {
		std::string converted = utf8_to_cp1251(std::string_view(text));
		fallout::gameDialogSetTextReply(program_get_dummy(), -4, converted.c_str());
	}

	void dialog_add_option(const char* text, int reaction) {
		std::string converted = utf8_to_cp1251(std::string_view(text));
		// proc=0 — no int procedures
		fallout::gameDialogAddTextOptionWithProc(-4, converted.c_str(), 0, reaction);
	}

	int dialog_go() {
		fallout::_gdialogGo();
		return last_dialog_choice;
	}

	void dialog_exit() { fallout::gameDialogExit(); }
	void dialog_close_ui() { fallout::_gdialogExitFromScript(); }
} // namespace ck

// ffi
bool ck_dialog_init_ui() { return ck::script::dialog_init_ui() != -1; }
void ck_dialog_set_reply(const char* text) { ck::script::dialog_set_reply(text); }
void ck_dialog_add_option(const char* text, int reaction) { ck::script::dialog_add_option(text, reaction); }
int ck_dialog_go() { return ck::script::dialog_go(); }
void ck_dialog_exit() { ck::script::dialog_exit(); }
void ck_dialog_close_ui() { ck::script::dialog_close_ui(); }

void ck_script_enable_proc_for_object(fallout::Object* object, int proc) {
    CK_ENSURE_VALID_OBJECT(object);
    ck::script::enable_proc_for_object(object, proc);
}

void ck_script_disable_proc_for_object(fallout::Object* object, int proc) {
    CK_ENSURE_VALID_OBJECT(object);
    ck::script::disable_proc_for_object(object, proc);
}

void ck_script_enable_proc_for_script_index(int script_index, int proc) {
    ck::script::enable_proc_for_script_index(script_index, proc);
}

void ck_script_disable_map_updates_for_object(fallout::Object* object) {
    CK_ENSURE_VALID_OBJECT(object);
    ck::script::disable_map_updates_for_object(object);
}
