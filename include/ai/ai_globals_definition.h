#ifndef AI_AI_GLOBALS_DEFINITION_H
#define AI_AI_GLOBALS_DEFINITION_H

#include <stddef.h>
#include "math/real_math_types.h"
#include "tag_files/tag_types.h"

struct s_ai_globals_gravemind_definition
{
    float minimum_retreat_time;
    float ideal_retreat_time;
    float maximum_retreat_time;
};

// Firing position evaluation pathfinding radius by actor kind (ODST actor_setup_evaluation_context 0x82127428).
struct s_ai_globals_pathfinding_search_ranges
{
    float infantry;
    float flying;
    float vehicle;
    float giant;
};

// How far squad members throttle to stay with their clump (ODST actor_ground_throttle_control 0x82509870).
struct s_ai_globals_clump_throttling
{
    float stop_distance;
    float resume_distance;
    real_bounds distance_bounds;
    float minimum_scale;
};

// Squad patrol tuning (ODST 0x824f0af0, 0x824f0cd8, 0x824f0ef8, 0x824cfbd8).
struct s_ai_globals_squad_patrolling
{
    float passthrough_chance;
    float search_phase_skip_chance;
    float patrol_transition_timeout;
    float patrol_maneuver_timeout;
    real_bounds patrol_search_firing_point_time;
    float patrol_isolation_distance;
    float patrol_isolation_time;
};

// Element 0 of the ODST 'aigl' tag (TagTool Ai.AiGlobalsDatum, 0x144). Halo 3 kept this as a 0x1b0 block in matg
// (+0xc8); ODST leaves that block empty and references 'aigl' at matg +0xd4. ODST dropped the Halo 3 padding, inserted
// the pathfinding search ranges and appended formations, squad templates, clump throttling, squad patrolling and the
// kung fu delay. Read it with game_globals_get_ai_globals() (game/game_globals.h); every offset below is a retail ODST
// read of that element.
struct s_ai_globals_definition
{
    float infantry_scale;                         // ai_adjust_damage 0x82102758
    float vehicle_scale;                          // 0x82102774
    float occupied_vehicle_scale;                 // 0x8210276c
    float danger_broadly_facing;                  // 0x82496e18 (dialogue danger lookup)
    float danger_shooting_near;
    float danger_shooting_at;                     // behavior_activity_next 0x824ce34c
    float danger_extremely_close;
    float danger_shield_damage;                   // actor_update_emotion 0x820bebb0 .. 0x820beb64
    float danger_extended_shield_damage;
    float danger_body_damage;
    float danger_extended_body_damage;
    union
    {
        s_tag_reference global_dialogue;
        struct
        {
            unsigned long dialogue_globals_group_tag;
            TAG_POINTER(const char) dialogue_globals_name;
            long dialogue_globals_name_length;
            long dialogue_globals;                // ai_dialogue_globals_get 0x820bc51c
        };
    };
    long mission_dialogue_playback_label;         // mission_dialogue_play_line 0x825153d4
    float jump_velocities[6];                     // by hint jump type, 0x824ad994 ((type + 0x10) * 4)
    float max_jump_down_heights[6];               // by hint jump type, 0x824ada1c ((type + 0x16) * 4)
    real_bounds hoist_heights[3];                 // step, crouch, stand, 0x824adab0 ((i + 0xe) * 8)
    real_bounds vault_heights[2];                 // step, crouch, ai_hint_vault_range_valid 0x824adca0 ((i + 0x11) * 8)
    s_ai_globals_pathfinding_search_ranges pathfinding_search_ranges;  // 0x82127504 .. 0x821274d0
    c_typed_tag_block<s_ai_globals_gravemind_definition> gravemind_properties;
    float scariness_threshold;                    // actor_is_majorly_scary 0x824fefe0
    float weapon_scariness_threshold;             // unit_has_scary_weapon 0x824ff0ac
    float player_scariness;                       // actor_get_inherent_scariness 0x820bd1d8
    float berserk_scariness;                      // 0x820bd2c8
    float ability_scariness;                      // 0x820bd2e8
    float equipment_scariness;                    // 0x820bd364
    float morph_delays[3];                        // actor_handle_morph 0x820def00 ((form + 0x33) * 4)
    float delay;                                  // ai_can_resurrect_unit 0x820b8278 .. 0x820b8284
    float pill_radius;
    float clump_radius;
    float combat_radius;
    c_typed_tag_block<s_tag_reference> styles;    // squad_update_style 0x824d4b68 (count), 0x824d4b74 (address)
    c_typed_tag_block<s_tag_reference> formations;    // 'form', squad formation placement 0x824d2d20
    c_typed_tag_block<s_tag_reference> squad_templates;  // 'sqtm'
    s_ai_globals_clump_throttling clump_throttling;   // 0x82509958 .. 0x82509998
    s_ai_globals_squad_patrolling squad_patrolling;   // 0x824f0bb0, 0x824f14ac, 0x824cfef0, 0x824f0dc8
    float kung_fu_deactivation_delay;             // 0x824e8960
};

static_assert(sizeof(s_ai_globals_gravemind_definition) == 0xc, "TagTool GravemindPropertyBlock");
static_assert(sizeof(s_ai_globals_pathfinding_search_ranges) == 0x10, "TagTool PathfindingSearchRangeStruct");
static_assert(sizeof(s_ai_globals_clump_throttling) == 0x14, "TagTool ClumpThrottlingStruct");
static_assert(sizeof(s_ai_globals_squad_patrolling) == 0x20, "TagTool SquadPatrollingStruct");
static_assert(offsetof(s_ai_globals_squad_patrolling, patrol_search_firing_point_time) == 0x10 &&
    offsetof(s_ai_globals_squad_patrolling, patrol_isolation_distance) == 0x18, "ODST 0x824cfef0, 0x824f0dc8");

static_assert(sizeof(s_ai_globals_definition) == 0x144, "TagTool Ai.AiGlobalsDatum (ODST)");
static_assert(offsetof(s_ai_globals_definition, infantry_scale) == 0 && offsetof(s_ai_globals_definition, vehicle_scale) == 4 &&
    offsetof(s_ai_globals_definition, occupied_vehicle_scale) == 8, "ODST 0x82102758, 0x82102774, 0x8210276c");
static_assert(offsetof(s_ai_globals_definition, danger_broadly_facing) == 0xc &&
    offsetof(s_ai_globals_definition, danger_shooting_at) == 0x14 &&
    offsetof(s_ai_globals_definition, danger_shield_damage) == 0x1c &&
    offsetof(s_ai_globals_definition, danger_extended_body_damage) == 0x28, "ODST 0x82496e18 .. 0x82496e50");
static_assert(offsetof(s_ai_globals_definition, global_dialogue) == 0x2c &&
    offsetof(s_ai_globals_definition, dialogue_globals) == 0x38, "ODST 0x820bc51c: lwz 0x38");
static_assert(offsetof(s_ai_globals_definition, mission_dialogue_playback_label) == 0x3c, "ODST 0x825153d4: lwz 0x3c");
static_assert(offsetof(s_ai_globals_definition, jump_velocities) == 0x40, "ODST 0x824ad994");
static_assert(offsetof(s_ai_globals_definition, max_jump_down_heights) == 0x58, "ODST 0x824ada1c");
static_assert(offsetof(s_ai_globals_definition, hoist_heights) == 0x70, "ODST 0x824adab0");
static_assert(offsetof(s_ai_globals_definition, vault_heights) == 0x88, "ODST 0x824adca0");
static_assert(offsetof(s_ai_globals_definition, pathfinding_search_ranges) == 0x98, "ODST 0x82127504: lfs 0x98");
static_assert(offsetof(s_ai_globals_definition, gravemind_properties) == 0xa8, "TagTool GravemindProperties");
static_assert(offsetof(s_ai_globals_definition, scariness_threshold) == 0xb4 &&
    offsetof(s_ai_globals_definition, weapon_scariness_threshold) == 0xb8 &&
    offsetof(s_ai_globals_definition, player_scariness) == 0xbc &&
    offsetof(s_ai_globals_definition, equipment_scariness) == 0xc8, "ODST 0x824fefe0, 0x824ff0ac, 0x820bd1d8, 0x820bd364");
static_assert(offsetof(s_ai_globals_definition, morph_delays) == 0xcc, "ODST 0x820deeec: (form + 0x33) * 4");
static_assert(offsetof(s_ai_globals_definition, delay) == 0xd8 && offsetof(s_ai_globals_definition, combat_radius) == 0xe4,
    "ODST 0x820b8278, 0x820b8284");
static_assert(offsetof(s_ai_globals_definition, styles) == 0xe8, "ODST 0x824d4b68: lwz 0xe8");
static_assert(offsetof(s_ai_globals_definition, formations) == 0xf4, "ODST 0x824d2d20: lwz 0xf4");
static_assert(offsetof(s_ai_globals_definition, squad_templates) == 0x100, "TagTool SquadTemplates");
static_assert(offsetof(s_ai_globals_definition, clump_throttling) == 0x10c, "ODST 0x82509958: lfs 0x10c");
static_assert(offsetof(s_ai_globals_definition, squad_patrolling) == 0x120, "ODST 0x824f0bb0: lfs 0x120");
static_assert(offsetof(s_ai_globals_definition, kung_fu_deactivation_delay) == 0x140, "ODST 0x824e8960: lfs 0x140");

#endif // AI_AI_GLOBALS_DEFINITION_H
