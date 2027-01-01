local ffi = require('ffi')

-- logger.error("SIZES: rotation: {}, ObjectFlags: {}, ObjectData: {}, OutlineType: {}", sizeof(fallout::Rotation),
--         sizeof(fallout::ObjectFlags), sizeof(fallout::ObjectData), sizeof(fallout::OutlineType)
--         );

-- logger.error("OFFSETS: id: {}, elevation: {}, data: {}, pid: {}, owner: {}",
--     offsetof(fallout::Object, id),
--     offsetof(fallout::Object, elevation),
--     offsetof(fallout::Object, data),
--     offsetof(fallout::Object, pid),
--     offsetof(fallout::Object, owner)
-- );

-- fallout2-ce types
-- local header = io.open("../ck/system/ffi/types/object.h", "r"):read("*a")
local headers = { 'object.h', 'script.h' }
for _, header in ipairs(headers) do
  local _header = io.open("../ck/system/ffi/types/" .. header, "r"):read("*a")

  ffi.cdef(_header)
end

ffi.cdef[[
  // pseudo types
  // proto.cc (utils/fallout/types/proto)
  typedef struct ck_CritterProto ck_CritterProto;
  typedef struct fallout_Script fallout_Script;
  typedef unsigned int fallout_CombatState;

  // -- Common
  size_t strlen(const char* string);

  // -- Language
  const char* system_language();
  void system_register_translation(const char* key, const char* value);

  // --- Encoding ---
  size_t system_cp1251_to_utf8(const char* in_cp1251, char* out_utf8, size_t max_size);

  // --- System & Bootstrap ---
  bool system_add_mod(const char* mod_id);
  bool system_drop_mod(const char* mod_id);
  bool system_set_mod_context(const char* mod_id);
  const char* system_current_mod_id();
  bool system_reloading_mods();
  void system_clear_resources_for_mod(const char* mod_id);

  const char* system_mod_id();
  void system_log(int level, int source, int style, const char* context, const char* message); // logger
  void system_load_game_slot(int slot);

  // --- Rendering ---
  void system_rendering_clear();
  void system_rendering_refresh();

  // --- Tests ---
  const char* testing_get_current_suite();
  void testing_set_current_suite(const char* name);

  // --- Time ---
  int game_time_year();
  int game_time_day();
  int game_time_month();
  int game_time_hour();
  int game_time();

  // --- Dialogs ---
  bool game_dialogs_init_ui();
  void game_dialogs_set_reply(const char* text);
  void game_dialogs_add_option(const char* text, int reaction);
  int  game_dialogs_go();
  void game_dialogs_exit();
  void game_dialogs_close_ui();

  // --- Common ---
  bool game_float_message(fallout_Object* object, const char* text, int msg_type);
  void game_print_message(const char* message);
  void game_play_sfx(const char* name);

  bool game_in_combat();
  fallout_CombatState game_combat_state();

  bool game_is_loading();
  int game_loading_map_id();
  int game_map_id();
  int game_elevation();

  // --- Exit Grids ---
  typedef struct {
    int target_map;
    int target_tile;
    int target_elevation;
    int target_rotation;
  } ExitGridParams;

  int game_exit_grid_pid_first();
  int game_exit_grid_pid_last();

  void game_destroy_exit_grid_in_rect(int left, int top, int right, int bottom);
  void game_create_exit_grid_at_tile(int tile, int pid, const ExitGridParams* data);

  // --- Custom Tiles/Scenery ---
  typedef struct {
    int tile;
    int fid;
    int roof_block_id;
  } ck_map_edit_Tile;

  typedef struct {
    int tile;
    int fid;
  } ck_map_edit_Scenery;

  void game_batch_tiles(const ck_map_edit_Tile* tiles, int count);
  void game_batch_roof_tiles(const ck_map_edit_Tile* tiles, int count);
  void game_batch_blockers(const int* tiles, int count);
  void game_batch_clear(const int* tiles, int count);
  void game_batch_scenery(const ck_map_edit_Scenery* scenery, int count);

  void game_set_map_borders(int map_id, int top, int left, int right, int bottom);

  // Actions
  bool game_actions_open(fallout_Object* object);
  bool game_actions_close(fallout_Object* object);
  bool game_actions_is_open(fallout_Object* object);
  bool game_actions_lock(fallout_Object* object);
  bool game_actions_unlock(fallout_Object* object);
  bool game_actions_is_locked(fallout_Object* object);
  bool game_actions_jam_lock(fallout_Object* object);
  bool game_actions_unjam_lock(fallout_Object* object);

  bool ck_ids_is_ck_script_index(int script_index);
  int ck_ids_object_type_by_pid(int pid);

  // --- Proto ---
  typedef struct {
    int pid;
    int fid;
    int type;
    int sid;

    const char* name;
    const char* filename;
    const char* description;
  } CkProtoInfoFFI;

  bool ck_proto_get_by_pid(int pid, CkProtoInfoFFI* out_info);
  bool ck_proto_get_by_name(const char* name, int type, CkProtoInfoFFI* out_info);
  int ck_proto_get_by_type(int type, CkProtoInfoFFI* out_array, int max_count);

  // --- Script ---
  void ck_script_disable_map_updates_for_object(fallout_Object* object);
  void ck_script_enable_proc_for_object(fallout_Object*, int proc);
  void ck_script_disable_proc_for_object(fallout_Object* object, int proc);
  void ck_script_enable_proc_for_script_index(int script_index, int proc);

  // --- State ---
  // bool ck_state_load(const char* path);
  // void ck_state_save(const char* path);


  // Registry
  void ck_registry_clear();

  // modified
  bool ck_registry_modify_object(fallout_Object* object);
  bool ck_registry_object_is_modified(fallout_Object* object);
  bool ck_registry_restore_modified_object(fallout_Object* object);

  // created
  bool ck_registry_use_lua_script(fallout_Object* object);
  bool ck_registry_object_is_created(fallout_Object* object);

  int ck_object_find_at_tile(int tile, fallout_Object** buffer, int max_count);
  int ck_object_find_by_pid(int pid, fallout_Object** buffer, int max_count);

  // --- Critter Animations ---
  int ck_anim_begin(void* ptr, int weapon_ready);
  int ck_critter_anim_move_to(fallout_Object* critter, int tile, int elevation, int delay);
  int ck_critter_anim_run_to(fallout_Object* critter, int tile, int elevation, int delay);
  int ck_critter_anim_face_to(fallout_Object* critter, int tile);
  int ck_critter_anim_play(fallout_Object* critter, int anim_id, int delay);
  int ck_critter_anim_clear(fallout_Object* critter);
  int ck_anim_end();

  int  ck_take_out_weapon(fallout_Object* critter);
  bool ck_critter_is_busy(fallout_Object* critter);

  // --- Critter ---
  typedef struct {
    const char* tag;
    int elevation;
    int script_index;
    int team;
    int rotation;
    int damage_flags;
  } CritterLuaSpawnParams;

  typedef struct {
    const char* lua_tag;
    const char* name;
    const char* description;
    const char* ai_packet;
    int team;

    uint8_t allowed_procs[28];
  } CritterProtoFFI;

  fallout_Object* ck_critter_spawn(int pid, int tile, CritterLuaSpawnParams* spawn_params);

  int ck_critter_allocate_prototype(int source_pid, const CritterProtoFFI* params);
  ck_CritterProto* ck_critter_get_proto_by_pid(int pid);

  int  ck_critter_proto_get_base_stat(ck_CritterProto* proto, int stat_id);
  void ck_critter_proto_set_base_stat(ck_CritterProto* proto, int stat_id, int value);
  int  ck_critter_proto_get_skill(ck_CritterProto* proto, int skill_id);
  void ck_critter_proto_set_skill(ck_CritterProto* proto, int skill_id, int value);

  // --- Critter Events
  bool ck_critter_kill(fallout_Object* critter);
  void ck_critter_handle_dead_critter_spawn(int id, int pid, int tile);

  // --- Critter HP ---
  int ck_critter_get_hp(fallout_Object* critter);
  int ck_critter_get_max_hp(fallout_Object* critter);
  int ck_critter_set_current_hp(fallout_Object* critter, int target_hp);
  int ck_critter_set_full_hp(fallout_Object* critter);

  // --- Object Base ---
  char* ck_object_get_name(fallout_Object* object);
  char* ck_object_get_description(fallout_Object* object);
  int ck_object_get_type(fallout_Object* object);
  bool ck_object_has_custom_prototype(fallout_Object* object);

  const char* ck_registry_object_get_mod_id(fallout_Object* object);
  const char* ck_registry_object_get_lua_tag(fallout_Object* object);

  // --- Stats ---
  void ck_get_stats_metadata(void (*callback)(const char* lua_name, int value));
  void ck_get_pc_stats_metadata(void (*callback)(const char* lua_name, int value));

  int ck_critter_get_stat(fallout_Object* critter, int stat_id);
  int ck_critter_get_base_stat(fallout_Object* critter, int stat_id);
  bool ck_critter_set_base_stat(fallout_Object* critter, int stat, int value);
  int ck_critter_get_bonus_stat(fallout_Object* critter, int stat);
  bool ck_critter_set_bonus_stat(fallout_Object* critter, int stat, int value);
  int ck_critter_get_gender(fallout_Object* critter);

  int player_stat(int stat);
  int player_pc_stat(int stat);
  int player_set_base_stat(int stat, int value);
  int player_set_bonus_stat(int stat, int value);
  int player_give_experience(int xp);
  int player_get_pid();
  fallout_Object* player_get_ptr();

  // --- Skills  ---
  void ck_get_skills_metadata(void (*callback)(const char* name, int value));

  int ck_critter_get_skill(fallout_Object* critter, int skill);
  int ck_critter_get_skill_base(fallout_Object* critter, int skill);
  int ck_critter_set_skill(fallout_Object* critter, int skill, int value);

  int player_skill(int skill);
  int player_get_skill_base(int skill);
  int player_add_skill(int skill, int value);
  int player_set_skill(int skill, int value);

  // --- Perks ---
  void ck_get_perks_metadata(void (*callback)(const char* name, int value));
  int player_perk(int perk_id);
  int player_perk_add_rank(int perk_id);

  // --- Items ---
  fallout_Object* ck_inventory_add(fallout_Object* container, int item_pid, int count);
  int  ck_inventory_count(void* container_ptr, int item_pid);
  int ck_item_get_type(fallout_Object* item);
  bool ck_inventory_add_loaded_weapon(fallout_Object* owner, int weapon_pid, int ammo_pid, int ammo_qty);
  int  ck_total_inventory_count(fallout_Object* object);
  bool ck_inventory_equip(fallout_Object* critter, fallout_Object* item, int hand);
  bool ck_get_inventory_item(fallout_Object* object, int index, int* out_pid, int* out_qty);

  // --- Assets ---
  int ck_assets_register_path(const char* path);
  int ck_ids_art_id_from_fid(int fid);
  int ck_ids_make_ck_fid(int custom_frm_id, int art_type);



  // --- Locations ---

  typedef struct {
    const char* map_file;
    const char* name;
    const char* sub_name;
    const char* music;
    const char* sfx;
  } CkAreaMapFFI;

  int ck_area_register_map(const CkAreaMapFFI* data);
  int ck_area_register_location(const char* name, int world_x, int world_y, const char* size);
  int ck_area_expand_location(int area_id, const char* custom_map_lookup_name, int townmap_x, int townmap_y);

  bool ck_config_is_map_savable(int index);

  // --- Map ---
  int  map_get_mvar(int index);
  void map_set_mvar(int index, int value);

  // --- remove object ---
  void ck_object_remove_at(int tile);
  bool ck_tile_is_blocked(int tile, int elevation);

  // --- add object/render
  void ck_map_add_scenery_fid(int fid, int tile);
  void ck_map_add_tile_fid(int fid, int tile);
  void ck_map_create_blocker_at(int tile);
  void ck_map_create_object(int fid, int tile);
  void ck_map_create_object_fid(int fid, int tile);
  int  ck_map_register_object(int artId, int tile);

  void ck_map_add_roof_tile_fid(int fid, int tile, int roof_block_id);
  void ck_map_add_roof_scenery_fid(int fid, int tile, int offset_y);

  // --- Proto Registry ---
  typedef struct {
    const char *lua_tag;
    const char *name;
    const char *description;

    int weight;
    int price;

    int inv_fid;
    int ground_fid;

    uint8_t allowed_procs[28];
  } ItemProtoFFI;

  // used in state.lua when sending/receiving active proto list
  typedef struct { int pid; const char* lua_tag; const char* mod_id; } ItemProtoLuaView;

  int ck_item_proto_register(int source_pid, const ItemProtoFFI* ffi_data);
  void proto_clear_item_translations();
  void proto_register_item_translation(int saved_pid, int current_pid);

  int ck_proto_get_pid_by_tag(const char* lua_tag);
  int ck_proto_get_sid_by_pid(int pid);
  int ck_proto_bind(int pid);

  // --- Knowledge ---
  typedef struct {
    int id;
    const char* name;
    const char* description;
    int frm_id;
  } CkKnowledgeFFI;

  void ck_knowledge_clear_cache();
  void ck_knowledge_push_cache(const CkKnowledgeFFI* data);
]]

-- fallout2-ce meta
local object_meta = require('ck.system.ffi.meta.object')

ffi.metatype("CritterProtoFFI", {
  __tostring = function(p)
    local name = p.name ~= nil and string.format("'%s'", ffi.string(p.name)) or "NULL"
    local desc = p.description ~= nil and string.format("'%s'", ffi.string(p.description)) or "NULL"
    local ai   = p.ai_packet ~= nil and string.format("'%s'", ffi.string(p.ai_packet)) or "NULL"

    return string.format("CritterProtoFFI{ name: %s, description: %s, ai_packet: %s, team: %d }", name, desc, ai, p.team)
  end
})

ffi.metatype("CritterLuaSpawnParams", {
  __tostring = function(p)
    local tag = p.tag ~= nil and string.format("'%s'", ffi.string(p.tag)) or "NULL"

    return string.format("CritterLuaSpawnParams{ tag: %s, elevation: %s, script_index: %s, team: %d }",
      tag, p.elevation, p.script_index, p.team
    )
  end
})

return ffi
