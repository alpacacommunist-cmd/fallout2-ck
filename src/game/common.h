#pragma once

namespace fallout {
  struct Object;

  enum CombatState : unsigned int {
    COMBAT_STATE_OUT_COMBAT = 0x00,
    COMBAT_STATE_IN_COMBAT = 0x01,
    COMBAT_STATE_PLAYER_TURN = 0x02,
    COMBAT_STATE_EXIT_REQUESTED = 0x08,
  };

  extern CombatState gCombatState;
  extern int gElevation;
}

// Common functions
namespace ck::game::common {
    fallout::CombatState combat_state();
    bool in_combat();

    int current_elevation();
    int current_map_id();

    int square(int elevation, int square_tile);
    bool hex_grid_tile_is_valid(int tile);
    bool square_grid_tile_is_valid(int tile);

    bool game_is_loading();
    int loading_map_id();

    void play_sfx(const char *name);
    void print_monitor_message(const char* message);
    bool object_float_msg(fallout::Object* object, const char* text, int msg_type);
}
