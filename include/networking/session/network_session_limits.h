#ifndef NETWORKING_SESSION_NETWORK_SESSION_LIMITS_H
#define NETWORKING_SESSION_NETWORK_SESSION_LIMITS_H

// ODST (atlas) sessions hold at most 4 peers and 4 players. Retail sets both in
// c_network_session::set_default_session_parameters (ODST 0x821fa2d0: li 4 / li 4, Halo 3 16 / 16), falls back to 4
// in network_session_get_maximum_player_count (ODST 0x821fe3d8), c_network_session::session_is_full (ODST
// 0x821fc218) and network_squad_session_get_maximum_player_count (ODST 0x821de700), and its session membership itself
// has 4 peer and 4 player slots (find_or_add_player ODST 0x821d8650 searches 4). The port keeps Halo 3's 16-slot
// membership and wire format, so these limits are what keeps a fifth peer or player out of the game's four-slot
// players array (players_initialize: data_new("players", k_odst_maximum_players, ...)).
enum
{
    k_network_session_maximum_peers = 4,
    k_network_session_maximum_players = 4,
};

#endif
