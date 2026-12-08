#ifndef GAME_PLAYER_MAPPING_TYPES_H
#define GAME_PLAYER_MAPPING_TYPES_H

#include "game/player_masks_types.h"

#include <stddef.h>

// ODST players_reset_mapping_globals (0x823423b0).
struct s_user_globals
{
    short player_user_count;
    short player_controller_count;
    long player_user_mapping[4];
    long player_controller_mapping[4];
    long user_controller_mapping[4];
    long player_input_controller_mapping[k_odst_maximum_players];
    long player_input_user_mapping[k_odst_maximum_players];
    short local_player_count;
    long player_indices[4];
    long unit_indices[4];
    s_player_masks player_masks;
};

static_assert(sizeof(s_user_globals) == 0x7c, "ODST player mapping allocation");
static_assert(offsetof(s_user_globals, player_user_count) == 0, "player_user_count");
static_assert(offsetof(s_user_globals, player_controller_count) == 2, "player_controller_count");
static_assert(offsetof(s_user_globals, player_user_mapping) == 0x04, "player_user_mapping");
static_assert(offsetof(s_user_globals, player_controller_mapping) == 0x14, "player_controller_mapping");
static_assert(offsetof(s_user_globals, user_controller_mapping) == 0x24, "user_controller_mapping");
static_assert(offsetof(s_user_globals, player_input_controller_mapping) == 0x34, "player_input_controller_mapping");
static_assert(offsetof(s_user_globals, player_input_user_mapping) == 0x44, "player_input_user_mapping");
static_assert(offsetof(s_user_globals, local_player_count) == 0x54, "local_player_count");
static_assert(offsetof(s_user_globals, player_indices) == 0x58, "player_indices");
static_assert(offsetof(s_user_globals, unit_indices) == 0x68, "unit_indices");
static_assert(offsetof(s_user_globals, player_masks) == 0x78, "player_masks");

#endif // GAME_PLAYER_MAPPING_TYPES_H
