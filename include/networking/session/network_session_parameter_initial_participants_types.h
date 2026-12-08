#ifndef NETWORKING_SESSION_NETWORK_SESSION_PARAMETER_INITIAL_PARTICIPANTS_TYPES_H
#define NETWORKING_SESSION_NETWORK_SESSION_PARAMETER_INITIAL_PARTICIPANTS_TYPES_H

#include "game/game_options.h"
#include <stddef.h>

struct s_network_initial_machine_options
{
    unsigned long valid_machine_mask;
    s_machine_identifier machines[4];
    bool local_machine_exists;
    s_machine_identifier local_machine;
};

struct s_network_initial_player_options : game_player_options
{
    s_player_configuration_profile profile;
};

struct s_network_session_parameter_initial_participants
{
    bool valid;
    s_network_initial_machine_options machine_options;
    s_network_initial_player_options player_options[4];
};
static_assert(sizeof(s_network_initial_machine_options) == 0x24, "ODST initial machine options");
static_assert(sizeof(s_network_initial_player_options) == 0x260, "ODST initial player options");
static_assert(sizeof(s_network_session_parameter_initial_participants) == 0x9a8, "ODST initial participants");
static_assert(offsetof(s_network_session_parameter_initial_participants, player_options) == 0x28, "ODST initial players");

#endif // NETWORKING_SESSION_NETWORK_SESSION_PARAMETER_INITIAL_PARTICIPANTS_TYPES_H
