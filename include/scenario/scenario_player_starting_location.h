#ifndef SCENARIO_PLAYER_STARTING_LOCATION_H
#define SCENARIO_PLAYER_STARTING_LOCATION_H

#include "math/real_math_types.h"
#include <stddef.h>

// A scenario player starting location (scnr +0x294 in ODST). ODST grew the element from Halo 3's 0x18 bytes to
// 0x1c: retail 0x82329ca0 (player_find_best_spawn_location's ODST location picker) walks the block with a 0x1c
// stride and reads +0x14 and +0x16. sc100's 22 locations carry (insertion 0, flags 0, folder -1) for the campaign
// start and (insertion 4, flags 1, folder -1) for the Firefight arena's 18 spawns.
struct s_scenario_player_starting_location
{
    real_point3d position;
    float facing;
    float pitch;
    short insertion_point_index; // matched against game_options.campaign_insertion_point in Firefight
    short flags;                 // bit 0: a Firefight (survival) start
    short editor_folder_index;
    short pad1a;
};

static_assert(sizeof(s_scenario_player_starting_location) == 0x1c, "ODST PlayerStartingLocation is 0x1c bytes (0x82329ca0)");
static_assert(offsetof(s_scenario_player_starting_location, facing) == 12, "starting location facing");
static_assert(offsetof(s_scenario_player_starting_location, pitch) == 16, "starting location pitch");
static_assert(offsetof(s_scenario_player_starting_location, insertion_point_index) == 0x14, "starting location insertion");
static_assert(offsetof(s_scenario_player_starting_location, flags) == 0x16, "starting location flags");

#endif // SCENARIO_PLAYER_STARTING_LOCATION_H
