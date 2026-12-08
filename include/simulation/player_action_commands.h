#ifndef SIMULATION_PLAYER_ACTION_COMMANDS_H
#define SIMULATION_PLAYER_ACTION_COMMANDS_H

#include "math/real_math_types.h"

struct s_player_action_command
{
    long type;
    unsigned short reserved;
    unsigned short target;
    union
    {
        float scalar;
        short short_value;
        long integer;
        bool enabled;
        real_vector3d direction;
        real_point3d position;
        struct
        {
            long value;
            union { long argument; float amount; };
            float second;
            float third;
            float fourth;
        } parameters;
    };
};

struct s_player_action_commands
{
    enum { k_capacity = 15 };
    long count;
    unsigned long occupied_mask;
    s_player_action_command records[k_capacity];
};

static_assert(sizeof(s_player_action_command) == 0x1c, "ODST action command");
static_assert(sizeof(s_player_action_commands) == 0x1ac, "ODST action command buffer");

#endif
