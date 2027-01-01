#include "utils/utils.h"
#include "object/critter/ck_stats.h"

#include "fallout2-ce/stat_defs.h"

#include "utils/log.h"
static constexpr logging::Context logger{"ck_stats.cc"};

namespace fallout {
    // proto_types.h
    enum Gender : int { GENDER_MALE, GENDER_FEMALE, GENDER_COUNT };

	extern Object* gDude;

	enum Stat : int;
	enum PcStat : int;

	int critterGetStat(Object* critter, Stat stat);
  int critterGetBaseStat(Object* critter, Stat stat);
  // Use raw stat write (StatWrite::Temporary) to avoid engine's persistentCritterStats
  // side effects—specifically mutating `critter->id` via scriptsSetUniqueObjectId,
  // which would desync Lua object/dialog registries.
  int critterSetRawStat(Object* critter, Stat stat, int value, bool bonus);
	int pcGetStat(PcStat pcStat);

	int critterGetHitPoints(Object* critter);
  int critterAdjustHitPoints(Object* critter, int64_t hp);

	int critterGetBonusStat(Object* critter, Stat stat);
  int pcAddExperience(int xp, int* xpGained = nullptr);
}

static const char* g_pc_stat_names[] = {
    "unspent_skills", "level", "experience", "reputation", "karma"
};

static_assert(sizeof(g_pc_stat_names) / sizeof(g_pc_stat_names[0]) == fallout::PC_STAT_COUNT,
              "pc stat names / stat_defs.h mismatch!");

static const char* g_stat_names[] = {
    "strength", "perception", "endurance", "charisma", "intelligence", "agility", "luck",
    "max_hp", "max_ap", "armor_class", "unarmed_damage", "melee_damage", "carry_weight",
    "sequence", "healing_rate", "critical_chance", "better_criticals",
    "dt_normal", "dt_laser", "dt_fire", "dt_plasma", "dt_electrical", "dt_emp", "dt_explosion",
    "dr_normal", "dr_laser", "dr_fire", "dr_plasma", "dr_electrical", "dr_emp", "dr_explosion",
    "radiation_resistance", "poison_resistance", "age", "gender",
    "hp", "current_poison_level", "current_radiation_level"
};

static_assert(sizeof(g_stat_names) / sizeof(g_stat_names[0]) == fallout::STAT_COUNT,
              "stat names / stat_defs.h mismatch!");


namespace ck::stats {
  int critter_stat(fallout::Object* critter, int stat) {
		return fallout::critterGetStat(critter, static_cast<fallout::Stat>(stat));
  }

	int critter_base_stat(fallout::Object* critter, int stat) {
		return fallout::critterGetBaseStat(critter, static_cast<fallout::Stat>(stat));
	}

	int critter_set_base_stat(fallout::Object* critter, int stat, int value) {
		return fallout::critterSetRawStat(critter, static_cast<fallout::Stat>(stat), value, false);
	}

	int critter_bonus_stat(fallout::Object* critter, int stat) {
		return fallout::critterGetBonusStat(critter, static_cast<fallout::Stat>(stat));
	}

	int critter_set_bonus_stat(fallout::Object* critter, int stat, int value) {
		return fallout::critterSetRawStat(critter, static_cast<fallout::Stat>(stat), value, true);
	}

	int critter_pc_stat(int stat) { return fallout::pcGetStat(static_cast<fallout::PcStat>(stat)); }
	int critter_get_hp(fallout::Object* critter) { return fallout::critterGetHitPoints(critter); }

	int critter_get_max_hp(fallout::Object* critter) {
		return fallout::critterGetStat(critter, static_cast<fallout::Stat>(fallout::STAT_MAXIMUM_HIT_POINTS));
	}

	int critter_adjust_hp(fallout::Object* critter, int target_hp) {
		int current_hp = critter_get_hp(critter);
		int delta      = target_hp - current_hp;

		return fallout::critterAdjustHitPoints(critter, delta);
	}

	int critter_set_full_hp(fallout::Object* critter) {
		return ck::stats::critter_adjust_hp(critter, critter_get_max_hp(critter));
	}
}

void ck_get_stats_metadata(void (*callback)(const char* lua_name, int value)) {
    for (int i = 0; i < fallout::STAT_COUNT; ++i) callback(g_stat_names[i], i);
}

void ck_get_pc_stats_metadata(void (*callback)(const char* lua_name, int value)) {
    for (int i = 0; i < fallout::PC_STAT_COUNT; ++i) callback(g_pc_stat_names[i], i);
}

int ck_critter_get_stat(fallout::Object* critter, int stat_id) {
  CK_ENSURE_VALID_OBJECT(critter);
  return ck::stats::critter_stat(critter, stat_id);
}

int ck_critter_get_base_stat(fallout::Object* critter, int stat_id) {
    CK_ENSURE_VALID_OBJECT(critter);
    return ck::stats::critter_base_stat(critter, stat_id);
}

bool ck_critter_set_base_stat(fallout::Object* critter, int stat, int value) {
    CK_ENSURE_VALID_OBJECT(critter);
    return ck::stats::critter_set_base_stat(critter, stat, value) == 0;
}

int ck_critter_get_bonus_stat(fallout::Object* critter, int stat_id) {
    CK_ENSURE_VALID_OBJECT(critter);
    return ck::stats::critter_bonus_stat(critter, stat_id);
}

bool ck_critter_set_bonus_stat(fallout::Object* critter, int stat, int value) {
    CK_ENSURE_VALID_OBJECT(critter);
    return ck::stats::critter_set_bonus_stat(critter, stat, value) == 0;
}

int ck_critter_get_gender(fallout::Object* critter) {
    CK_ENSURE_VALID_OBJECT(critter);

    fallout::Gender gender = static_cast<fallout::Gender>(fallout::critterGetStat(critter, fallout::STAT_GENDER));
    return static_cast<int>(gender);
}

int player_stat(int stat)    { return ck::stats::critter_stat(fallout::gDude, stat); }
int player_pc_stat(int stat) { return ck::stats::critter_pc_stat(stat); }
int player_set_base_stat(int stat, int value) { return ck_critter_set_base_stat(fallout::gDude, stat, value); }
int player_set_bonus_stat(int stat, int value) { return ck_critter_set_bonus_stat(fallout::gDude, stat, value); }

int player_give_experience(int xp) {
  return fallout::pcAddExperience(xp);
}

int ck_critter_get_hp(fallout::Object* critter) {
    CK_ENSURE_VALID_OBJECT(critter);
    return ck::stats::critter_get_hp(critter);
}

int ck_critter_get_max_hp(fallout::Object* critter) {
    CK_ENSURE_VALID_OBJECT(critter);
    return fallout::critterGetStat(critter, fallout::STAT_MAXIMUM_HIT_POINTS);
}

int ck_critter_set_current_hp(fallout::Object* critter, int target_hp) {
    CK_ENSURE_VALID_OBJECT(critter);
    return ck::stats::critter_adjust_hp(critter, target_hp);
}

int ck_critter_set_full_hp(fallout::Object* critter) {
    CK_ENSURE_VALID_OBJECT(critter);
    return ck::stats::critter_set_full_hp(critter);
}

