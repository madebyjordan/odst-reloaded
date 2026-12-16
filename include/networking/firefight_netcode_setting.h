#ifndef NETWORKING_FIREFIGHT_NETCODE_SETTING_H
#define NETWORKING_FIREFIGHT_NETCODE_SETTING_H

// PC: the Firefight Netcode setting ([network] firefight_predicted, ODST_FIREFIGHT_PREDICTED; live: Start Menu >
// Settings > Audio & Network). Retail Firefight runs on the synchronous (lockstep) simulation: no machine but the host
// moves its player until the host has every machine's input for the tick. Predicted runs it on the distributed
// simulation of Halo 3's multiplayer games: each machine moves its own player at once and the host's objects are
// replicated to it.
//
// - Firefight peers advertise support regardless of their own host preference. Keep this scoped to survival:
//   matchmaking post-match uses the same bit for squad leadership (life_cycle_handler_post_match.cpp).
// - A host with the setting on starts a Firefight game with the session's simulation protocol distributed when every
//   remote peer has the bit, life_cycle_handler_start_game.cpp; each machine then takes the distributed simulation as retail
//   does for a multiplayer game (life_cycle_handler_in_game.cpp). Any other game keeps the protocol it had.
// - What a distributed campaign game needs that a multiplayer one does not: main_game.cpp / network_memory.cpp (the
//   distributed world's memory), hs_runtime.cpp (scripts wait for the players), players.cpp (no multiplayer variant),
//   simulation_survival_state.cpp (Firefight's own state and announcements).

#if !defined(_XBOX) || defined(__clang__)
extern "C" int __cdecl port_config_firefight_predicted(void); // port/sdk/runtime/port_config.c

enum { k_firefight_predicted_peer_status_bit = 15 };

static inline bool firefight_netcode_setting_predicted(void)
{
    return port_config_firefight_predicted() != 0;
}

// main_game.cpp: whether the map memory is set up for a campaign game on the distributed simulation.
bool main_game_map_memory_distributed_campaign();
#endif

#endif // NETWORKING_FIREFIGHT_NETCODE_SETTING_H
