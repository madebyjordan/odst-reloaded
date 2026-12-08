#ifndef AI_OBJECTIVE_DEFINITIONS_H
#define AI_OBJECTIVE_DEFINITIONS_H

#include "tag_files/tag_types.h"
#include <stddef.h>

struct squads_area_zone_set_entry {
    short type;
    unsigned char flags;
    unsigned char firing_positions;
    short zone_index;
    short area_index;
    float yaw;
    unsigned long connectivity;
};

static_assert(sizeof(squads_area_zone_set_entry) == 0x10, "ODST objective area");
static_assert(offsetof(squads_area_zone_set_entry, zone_index) == 4, "zone index");
static_assert(offsetof(squads_area_zone_set_entry, area_index) == 6, "area index");

// Scenario objective/tag task layouts shared by objectives.cpp and actors.cpp.
// ODST keeps Halo 3's inhibit_difficulty at +4 and inserts two Firefight bounds after it. The
// bounds are inclusive {min, max} pairs, and {0, 0} means unbounded. objective_task_test_activation
// (0x820b92d8) passes them to 0x824d15f0 when the game is a Firefight game. 0x824d15f0 tests +6
// against g_survival_mode_globals->round and +0xa against g_survival_mode_globals->set.
struct s_task
{
    union { unsigned short flags; short signed_flags; };
    short vehicle_inhibit_flags;
    short inhibit_difficulty;
    short survival_round_bounds[2];
    short survival_set_bounds[2];
    short movement;
    union { unsigned short type; short follow_mode; short signed_type; };
    short follow_area_index;
    float distance;
    float follow_z_clamp;
    float player_front_radius;
    float maximum_duration;
    float exhaustion_delay;
    char entry_script[32];
    char command_script[32];
    char exhaustion_script[32];
    short script_index;
    short command_script_index;
    short exhaust_script_index;
    short group_squad_index;        // the squad group a squad must descend from (test_filter, +0x8e)
    short dialogue;
    unsigned short runtime_flags;
    s_tag_block pureform_distributions;
    short kung_fu_count;
    short odst_setting;
    long name;
    short priority;
    short first_child_index;
    short next_sibling_index;
    short parent_index;
    s_tag_block activation_script;
    short activation_script_index;
    short maximum_body_count;
    short filter_flags;
    short filter;
    short minimum_squad_count;
    short capacity;
    short maximum_squad_count;
    short style_index;
    float minimum_strength;
    s_tag_block areas;
    // ODST: a block of 0xc-byte direction entries, each a block of 0x10-byte points (Halo 3: 0x20 entries
    // holding two inline points). No retail ODST function reads it.
    s_tag_block directions;
};

struct s_objective
{
    long name;
    s_tag_block opposing_objectives;
    unsigned short flags;
    short zone_index;
    short first_task_index;
    short editor_folder_index;
    s_tag_block tasks;
};

// ODST objectives_initialize_for_new_map (0x820b88c8) and task_record_new (0x824e4020).
static_assert(sizeof(s_objective) == 0x24, "scenario objective stride");
static_assert(offsetof(s_objective, zone_index) == 0x12, "objective zone");
static_assert(offsetof(s_objective, tasks) == 0x18, "objective task block");
static_assert(sizeof(s_task) == 0xe8, "scenario task stride");
static_assert(offsetof(s_task, inhibit_difficulty) == 0x4, "inhibit difficulty (0x820b93c4)");
static_assert(offsetof(s_task, survival_round_bounds) == 0x6, "Firefight round bounds (0x820b93f8)");
static_assert(offsetof(s_task, survival_set_bounds) == 0xa, "Firefight set bounds (0x820b93f4)");
static_assert(offsetof(s_task, movement) == 0xe, "movement");
static_assert(offsetof(s_task, follow_area_index) == 0x12, "follow index");
static_assert(offsetof(s_task, maximum_duration) == 0x20, "maximum duration (0x820b9514)");
static_assert(offsetof(s_task, exhaustion_delay) == 0x24, "exhaustion delay (0x820b9694)");
static_assert(offsetof(s_task, group_squad_index) == 0x8e, "group squad (0x824e644c)");
static_assert(offsetof(s_task, maximum_body_count) == 0xbe && offsetof(s_task, filter) == 0xc2 &&
    offsetof(s_task, maximum_squad_count) == 0xc8 && offsetof(s_task, minimum_strength) == 0xcc,
    "activation limits (0x820b9598, 0x824e648c, 0x820b9424, 0x820b9458)");
static_assert(offsetof(s_task, entry_script) == 0x28, "entry script");
static_assert(offsetof(s_task, command_script) == 0x48, "command script");
static_assert(offsetof(s_task, exhaustion_script) == 0x68, "exhaustion script");
static_assert(offsetof(s_task, command_script_index) == 0x8a, "command index");
static_assert(offsetof(s_task, dialogue) == 0x90, "task dialogue (0x824e9b28)");
static_assert(offsetof(s_task, runtime_flags) == 0x92, "runtime flags");
static_assert(offsetof(s_task, pureform_distributions) == 0x94, "pureform distributions");
static_assert(offsetof(s_task, kung_fu_count) == 0xa0, "Kung Fu actor limit (0x824e863c)");
static_assert(offsetof(s_task, activation_script) == 0xb0, "activation script");
static_assert(offsetof(s_task, areas) == 0xd0, "task areas");
static_assert(offsetof(s_task, directions) == 0xdc, "task directions");

#endif // AI_OBJECTIVE_DEFINITIONS_H
