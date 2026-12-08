#ifndef SIMULATION_SIMULATION_UPDATE_TYPES_H
#define SIMULATION_SIMULATION_UPDATE_TYPES_H

#include <stddef.h>
#include "simulation/player_action.h"
#include "units/unit_control.h"
#include "networking/replication/replication_prediction.h"
#include "simulation/simulation_machine_update_types.h"
#include "simulation/simulation_machine_update_entry_types.h"
#include "simulation/simulation_queue.h"
#include "saved_games/saved_film_globals.h"

// Complete update shared by world construction and wire encoding.
struct simulation_update
{
    long update_number;
    short flags;
    unsigned long player_valid_mask;
    player_action actions[4];
    unsigned long actor_valid_mask;
    long actor_unit_indices[16];
    unit_control_data actor_controls[16];
    bool machine_update_exists;
    simulation_machine_update machine_update;
    unsigned long prediction_mask;
    s_player_prediction predictions[4];
    long verify_game_time;
    long verify_random;
    unsigned long camera_valid_mask;
    union { s_simulation_camera_update camera; s_film_replay_metadata film_replay_metadata; };
    c_simulation_queue bookkeeping;
    c_simulation_queue simulation;
    unsigned long action_test_flags;

    // March 824a8240: the c_flags member constructor clears the update flags.
    simulation_update() { flags = 0; }
};

static_assert(offsetof(simulation_update, actions) == 0xc, "ODST update actions");
static_assert(offsetof(simulation_update, actor_controls) == 0x8e0, "ODST update actor controls");
static_assert(sizeof(void *) != 4 || sizeof(simulation_update) == 0x1298, "simulation update");

#endif
