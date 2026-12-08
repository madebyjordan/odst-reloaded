#ifndef INCLUDE_NETWORKING_MESSAGES_NETWORK_MESSAGES_SYNCHRONOUS_RESULTS_H
#define INCLUDE_NETWORKING_MESSAGES_NETWORK_MESSAGES_SYNCHRONOUS_RESULTS_H

#include "game/game_results_incremental_update.h"

class c_bitstream;

struct s_network_message_distributed_game_results
{
    long establishment_identifier;
    long update_number;
    s_game_results_incremental_update update;
};

extern "C" void network_message_synchronous_encode_game_results(c_bitstream *stream, long message_storage_size, const void *message_storage);

#endif // INCLUDE_NETWORKING_MESSAGES_NETWORK_MESSAGES_SYNCHRONOUS_RESULTS_H
