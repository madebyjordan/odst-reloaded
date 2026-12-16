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
#include "networking/session/network_game_simulation_protocol_types.h"
extern "C" int __cdecl port_config_firefight_predicted(void); // port/sdk/runtime/port_config.c

enum { k_firefight_predicted_peer_status_bit = 15 };

const char *firefight_netcode_status_hint();

// The host knows its own capabilities before its first membership update.
template<typename Membership>
static inline unsigned long firefight_missing_support(const Membership *membership)
{
    unsigned long missing = 0;
    for (long i = membership->get_first_peer(); i != -1; i = membership->get_next_peer(i)) {
        if (i != membership->local_peer_index() &&
            !(membership->get_peer(i)->properties.status_flags.get_unsafe() & (1UL << k_firefight_predicted_peer_status_bit)))
            missing |= 1UL << i;
    }
    return missing;
}

static inline bool firefight_wait_for_support(bool requested, unsigned long missing, unsigned long elapsed_ms)
{
    // One normal peer-properties update (1 s) plus transit time.
    return requested && missing && elapsed_ms < 1500UL;
}

static inline e_network_game_simulation_protocol firefight_protocol(bool requested, unsigned long missing)
{
    return requested && !missing ? _network_game_simulation_protocol_distributed : _network_game_simulation_protocol_synchronous;
}

static inline bool firefight_netcode_setting_predicted(void)
{
    return port_config_firefight_predicted() != 0;
}

// main_game.cpp: whether the map memory is set up for a campaign game on the distributed simulation.
bool main_game_map_memory_distributed_campaign();
#endif

#endif // NETWORKING_FIREFIGHT_NETCODE_SETTING_H
