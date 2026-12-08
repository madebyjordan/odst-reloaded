#ifndef INCLUDE_NETWORKING_MESSAGES_NETWORK_MESSAGE_HANDLER_TYPES_H
#define INCLUDE_NETWORKING_MESSAGES_NETWORK_MESSAGE_HANDLER_TYPES_H

#include "simulation/player_action.h"

struct s_network_message_synchronous_gamestate {
    unsigned char chunk_type;
    long chunk_offset;
    long chunk_size;
};
struct s_network_message_synchronous_actions {
    long action_number;
    long update_number;
    unsigned long action_mask;
    player_action actions[4];
};
static_assert(sizeof(s_network_message_synchronous_actions) == 0x89c, "ODST synchronous actions");

struct s_network_message_synchronous_update_ack_message {
    unsigned long mode;
    long received_time;
    long update_number;
};
#endif
