#ifndef CK_STATS_H
#define CK_STATS_H

#include "ck_api.h"

namespace fallout {
	struct Object;
}

namespace ck::stats {
	int critter_base_stat(fallout::Object* critter, int stat);
	int critter_set_base_stat(fallout::Object* critter, int stat, int value);
	int critter_bonus_stat(fallout::Object* critter, int stat);
	int critter_set_bonus_stat(fallout::Object* critter, int stat, int value);
	int critter_pc_stat(int stat);

	int critter_get_hp(fallout::Object* critter);
	int critter_get_max_hp(fallout::Object* critter);

	int critter_adjust_hp(fallout::Object* critter, int target_hp);
	int critter_set_full_hp(fallout::Object* critter);
}

CK_API void ck_get_stats_metadata(void (*callback)(const char* lua_name, int value));
CK_API void ck_get_pc_stats_metadata(void (*callback)(const char* lua_name, int value));

CK_API int ck_critter_get_stat(fallout::Object* critter, int stat_id);
CK_API int ck_critter_get_base_stat(fallout::Object* critter, int stat_id);
CK_API bool ck_critter_set_base_stat(fallout::Object* critter, int stat, int value);
CK_API int ck_critter_get_bonus_stat(fallout::Object* critter, int stat);
CK_API bool ck_critter_set_bonus_stat(fallout::Object* critter, int stat, int value);

CK_API int ck_critter_get_gender(fallout::Object* critter);

CK_API int player_stat(int stat);
CK_API int player_pc_stat(int stat);
CK_API int player_set_base_stat(int stat, int value);
CK_API int player_set_bonus_stat(int stat, int value);
CK_API int player_give_experience(int xp);

CK_API int ck_critter_get_hp(fallout::Object* critter);
CK_API int ck_critter_get_max_hp(fallout::Object* critter);
CK_API int ck_critter_set_current_hp(fallout::Object* critter, int target_hp);
CK_API int ck_critter_set_full_hp(fallout::Object* critter);

#endif
