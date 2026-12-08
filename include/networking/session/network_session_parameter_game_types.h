#ifndef NETWORKING_SESSION_NETWORK_SESSION_PARAMETER_GAME_TYPES_H
#define NETWORKING_SESSION_NETWORK_SESSION_PARAMETER_GAME_TYPES_H

#include "game/game_types.h"
#include "networking/session/network_session_parameter_game_start_status_types.h"
#include <stddef.h>

// The hub return state an ODST flashback carries back to Mombasa Streets: the hub player's armaments, the insertion
// point to return to and whether there is anything to return to. Retail main_game (ODST 0x82307938) restores it into a
// new game's options (game_options + 0x248 / + 0x2c0 / + 0x2c4) and then clears it.
struct s_network_session_parameter_map_hub_return
{
    char campaign_players[120];                             // s_campaign_armaments, the same codec as the map's own
    long insertion_point;                                   // 4 bits on the wire
    bool valid;
    char pad[3];
};
static_assert(sizeof(s_network_session_parameter_map_hub_return) == 0x80, "map parameter hub return state");

// Map payload read by begin_load_map and the map parameter codecs. ODST (atlas) doubled it from Halo 3's 0x100 to
// 0x200 bytes: network_session_parameter_types_register (ODST 0x82213070) registers "map" with 0x200 for both update
// and change request, network_squad_session_set_coop_game_options (ODST 0x821deb80) memsets 0x200 and fills +0x100
// and +0x180 from two new 0x80-byte arguments, and life_cycle_in_game_initialize_options_from_session (ODST
// 0x8222e3c8..0x8222e3e4) copies them to game_options + 0x1c0 and + 0x248.
struct s_network_session_parameter_map
{
    e_campaign_id campaign_id;
    e_map_id map_id;
    char scenario_path[128];
    char campaign_players[120];
    unsigned char campaign_progression[0x80];               // ODST: the gpdt variables (game_globals campaign_progression)
    s_network_session_parameter_map_hub_return hub_return;  // ODST
};
static_assert(sizeof(s_network_session_parameter_map) == 0x200, "map parameter (ODST 0x200)");
static_assert(offsetof(s_network_session_parameter_map, scenario_path) == 8, "map parameter scenario path");
static_assert(offsetof(s_network_session_parameter_map, campaign_players) == 0x88, "map parameter campaign players");
static_assert(offsetof(s_network_session_parameter_map, campaign_progression) == 0x100, "map parameter progression");
static_assert(offsetof(s_network_session_parameter_map, hub_return) == 0x180, "map parameter hub return");
static_assert(offsetof(s_network_session_parameter_map, hub_return.insertion_point) == 0x1f8, "map parameter return point");
static_assert(offsetof(s_network_session_parameter_map, hub_return.valid) == 0x1fc, "map parameter return valid");

#endif
