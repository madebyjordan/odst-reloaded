#ifndef GAME_PLAYER_INFORMATION_DEFINITION_H
#define GAME_PLAYER_INFORMATION_DEFINITION_H

#include <stddef.h>
#include "tag_files/tag_types.h"
#include "math/real_math_types.h"

// Element of the globals tag's player information block. Field names follow the tag layout
// (https://github.com/TheGuardians/TagTool/blob/master/TagTool/Tags/Definitions/Globals.cs).
// ODST grew it from Halo 3's 0xc0 bytes to 0xc4 with a float after the first person idle skip fraction; retail
// 0x8232b090 (player_effect_start) reads the default damage response index at +0xc0.
struct s_player_information_definition
{
    float walking_speed;
    float run_forward;
    float run_backward;
    float run_sideways;
    float run_acceleration;
    float sneak_forward;
    float sneak_backward;
    float sneak_sideways;
    float sneak_acceleration;
    float airborne_acceleration;
    real_point3d grenade_origin;
    float stun_movement_penalty;
    float stun_turning_penalty;
    float stun_jumping_penalty;
    float stun_penalty_minimum_time;
    float stun_penalty_maximum_time;
    real_bounds first_person_idle_time;
    float first_person_idle_skip_fraction;
    float unknown54; // ODST
    s_tag_reference respawn_countdown_sound;
    s_tag_reference respawn_final_sound;
    s_tag_reference respawn_effect;
    long zoom_level_count;
    float zoom_magnification_min;
    float zoom_magnification_max;
    s_tag_reference active_camouflage_sounds[2];
    s_tag_reference damage_response;
};

static_assert(offsetof(s_player_information_definition, run_forward) == 4, "player information run forward");
static_assert(offsetof(s_player_information_definition, grenade_origin) == 0x28, "player information grenade origin");
static_assert(offsetof(s_player_information_definition, stun_movement_penalty) == 0x34, "player information stun movement");
static_assert(offsetof(s_player_information_definition, stun_turning_penalty) == 0x38, "player information stun turning");
static_assert(offsetof(s_player_information_definition, stun_penalty_minimum_time) == 0x40, "player information stun minimum");
static_assert(offsetof(s_player_information_definition, stun_penalty_maximum_time) == 0x44, "player information stun maximum");
static_assert(offsetof(s_player_information_definition, respawn_countdown_sound) == 0x58, "ODST player information countdown sound");
static_assert(offsetof(s_player_information_definition, respawn_final_sound) == 0x68, "ODST player information final sound");
static_assert(offsetof(s_player_information_definition, respawn_effect) == 0x78, "ODST player information respawn effect");
static_assert(offsetof(s_player_information_definition, zoom_level_count) == 0x88, "ODST player information zoom");
static_assert(offsetof(s_player_information_definition, active_camouflage_sounds) == 0x94, "ODST player information flashlight sounds");
static_assert(offsetof(s_player_information_definition, damage_response) + offsetof(s_tag_reference, index) == 0xc0,
    "ODST player information damage response (0x8232b124)");
static_assert(sizeof(s_player_information_definition) == 0xc4, "ODST PlayerInformationBlock is 0xc4 bytes");

#endif // GAME_PLAYER_INFORMATION_DEFINITION_H
