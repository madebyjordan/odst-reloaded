#ifndef AI_SQUAD_DEFINITIONS_H
#define AI_SQUAD_DEFINITIONS_H
#include <stddef.h>
#include "ai/activities.h"
#include "ai/ai_point3d.h"
#include "tag_files/tag_types.h"
// Scenario squad_groups element. Same 0x28 size as Halo 3, but ODST dropped the pad after parent_index and appended the
// editor folder index (TagTool Scenario.SquadGroup): Halo 3 read the objective at +0x24 (0x8254ac18), ODST reads it at
// +0x22 (ai_handle_squad_placement 0x824d2438 lhz 0x22, parent 0x824d2454 lhz 0x20, stride 0x28).
struct squads_group_definition {
    char name[32];
    short parent_index;
    short objective;
    short pad24;
    short editor_folder_index;
};

static_assert(sizeof(squads_group_definition) == 0x28, "ODST 0x824d2428: index * 0x28");
static_assert(offsetof(squads_group_definition, parent_index) == 0x20, "ODST 0x824d2454: lhz 0x20");
static_assert(offsetof(squads_group_definition, objective) == 0x22, "ODST 0x824d2438: lhz 0x22");

// ODST scenario records used to construct squads (0x824d1968, 0x824d1a90).
struct s_odst_spawn_conditions {
    short difficulty_mask;
    short padding;
    short round_range[2];
    short set_range[2];
};

// The facing angles immediately follow the AI reference-frame point (0x824d3da8).
struct s_odst_spawn_pose {
    c_ai_point3d position;
    real_euler_angles2d facing;
    float roll;
};

struct s_odst_spawn_point {
    s_odst_spawn_conditions conditions;
    long name;
    short fireteam_index;
    short padding;
    s_odst_spawn_pose pose;
    unsigned short flags;
    short character, primary_weapon, secondary_weapon, equipment, vehicle;
    short seat, grenades, swarm_count, pad42;
    long actor_variant, vehicle_variant;
    float movement_distance;
    short movement_mode, emitter, giant, biped;
    char script_name[32];
    short script_index, pad7a;
    long activity;
    short point_set, patrol_mode;
    s_tag_block patrol_points;
};

struct s_odst_spawn_formation {
    s_odst_spawn_conditions conditions;
    long name;
    s_odst_spawn_pose pose;
    long formation_type;
    float movement_distance;
    short movement_mode, script_index;
    char script_name[32];
    long activity;
    short point_set, patrol_mode;
    s_tag_block patrol_points;
};

static_assert(sizeof(s_odst_spawn_conditions) == 0xc, "0x824d1ce8");
static_assert(sizeof(s_odst_spawn_pose) == 0x1c, "0x824d3da8");
static_assert(sizeof(s_odst_spawn_point) == 0x90, "0x824d2764");
static_assert(offsetof(s_odst_spawn_point, fireteam_index) == 0x10, "point ownership");
static_assert(offsetof(s_odst_spawn_point, pose) == 0x14, "point position and facing");
static_assert(offsetof(s_odst_spawn_point, flags) == 0x30, "placement flags");
static_assert(offsetof(s_odst_spawn_point, character) == 0x32, "point character override");
static_assert(offsetof(s_odst_spawn_point, vehicle) == 0x3a, "vehicle palette");
static_assert(offsetof(s_odst_spawn_point, seat) == 0x3c, "seat preference");
static_assert(offsetof(s_odst_spawn_point, emitter) == 0x52, "emitter palette");
static_assert(offsetof(s_odst_spawn_point, script_index) == 0x78, "point command script");
static_assert(sizeof(s_odst_spawn_formation) == 0x6c, "0x824d2c78");
static_assert(offsetof(s_odst_spawn_formation, pose) == 0x10, "formation origin");
static_assert(offsetof(s_odst_spawn_formation, formation_type) == 0x2c, "formation tag name");
static_assert(offsetof(s_odst_spawn_formation, movement_distance) == 0x30, "initial movement");
static_assert(offsetof(s_odst_spawn_formation, script_index) == 0x36, "formation command script");

struct s_odst_fireteam_choice {
    s_odst_spawn_conditions conditions;
    short palette_index;
    short chance;
};

struct s_odst_designer_fireteam {
    long name;
    s_odst_spawn_conditions conditions;
    short spawn_count;
    short major_upgrade;
    c_typed_tag_block<s_odst_fireteam_choice> characters;
    c_typed_tag_block<s_odst_fireteam_choice> primary_weapons;
    c_typed_tag_block<s_odst_fireteam_choice> secondary_weapons;
    c_typed_tag_block<s_odst_fireteam_choice> equipment;
    short grenade_type;
    short vehicle_type;
    long vehicle_variant;
    char command_script_name[32];
    short command_script_index;
    short padding;
    long activity_name;
    short point_set_index;
    short patrol_mode;
    s_tag_block patrol_points;
};

struct s_odst_squad_definition {
    char name[32];
    unsigned long flags;
    short team;
    short parent_index;
    short zone_index;
    short objective;
    short task;
    short editor_folder_index;
    c_typed_tag_block<s_odst_spawn_formation> spawn_formations;
    c_typed_tag_block<s_odst_spawn_point> spawn_points;
    long module_id;
    long squad_template;
    c_typed_tag_block<s_odst_designer_fireteam> designer_fireteams;
    c_typed_tag_block<s_odst_designer_fireteam> templated_fireteams;
};

static_assert(sizeof(s_odst_squad_definition) == 0x68, "ODST scenario squad stride");
static_assert(offsetof(s_odst_squad_definition, flags) == 0x20, "squad flags");
static_assert(offsetof(s_odst_squad_definition, team) == 0x24, "squad team");
static_assert(offsetof(s_odst_squad_definition, parent_index) == 0x26, "squad group");
static_assert(offsetof(s_odst_squad_definition, spawn_formations) == 0x30, "formation block");
static_assert(offsetof(s_odst_squad_definition, spawn_points) == 0x3c, "squad-wide point block");
static_assert(offsetof(s_odst_squad_definition, designer_fireteams) == 0x50, "designer fireteams");
static_assert(sizeof(s_odst_designer_fireteam) == 0x84, "ODST designer fireteam stride");
static_assert(offsetof(s_odst_designer_fireteam, characters) == 0x14, "fireteam characters");
static_assert(offsetof(s_odst_designer_fireteam, spawn_count) == 0x10 &&
    offsetof(s_odst_designer_fireteam, major_upgrade) == 0x12, "0x824d2fac, 0x824d38f0");
static_assert(offsetof(s_odst_designer_fireteam, primary_weapons) == 0x20 &&
    offsetof(s_odst_designer_fireteam, secondary_weapons) == 0x2c &&
    offsetof(s_odst_designer_fireteam, equipment) == 0x38, "0x824d36e0 weighted item choices");
static_assert(offsetof(s_odst_designer_fireteam, grenade_type) == 0x44 &&
    offsetof(s_odst_designer_fireteam, vehicle_type) == 0x46 &&
    offsetof(s_odst_designer_fireteam, vehicle_variant) == 0x48, "0x824d38fc fireteam equipment");
static_assert(offsetof(s_odst_designer_fireteam, command_script_index) == 0x6c &&
    offsetof(s_odst_designer_fireteam, activity_name) == 0x70 &&
    offsetof(s_odst_designer_fireteam, point_set_index) == 0x74, "0x824d38e4 fireteam behavior");
static_assert(offsetof(s_odst_designer_fireteam, patrol_points) == 0x78 &&
    offsetof(s_odst_spawn_point, patrol_points) == 0x84 &&
    offsetof(s_odst_spawn_formation, patrol_points) == 0x60, "0x8249cef8 patrol block offsets");
static_assert(sizeof(s_odst_fireteam_choice) == 0x10, "ODST character choice stride");
static_assert(offsetof(s_odst_fireteam_choice, palette_index) == 0xc, "character palette index");

struct actor_starting_location_definition;
struct fire_team_definition {
    short difficulty_mask;
    short spare_after_difficulty_mask;
    short initial_count;
    short upgrade;
    union { short character; short character_index; };
    short primary_weapon;
    short secondary_weapon;
    short grenade;
    short equipment;
    short vehicle_type;
    long vehicle_variant;
    char script_name[32];
    short script_index;
    long activity;
    short activity_type;
    short activity_variant;
    short patrol_point_count;
    s_tag_block patrol_block;
    union {
        s_tag_block starting_locations;
        struct {
            union { long location_count; long count; };
            TAG_POINTER(actor_starting_location_definition) locations;
            long location_definition;
        };
    };
};
typedef fire_team_definition s_new_location;
struct squad_definition {
    char name[32];
    unsigned long flags;
    short team;
    short parent_index;
    short zone_index;
    short trigger_index;
    short objective;
    short task;
    union {
        s_tag_block fire_team_block;
        struct {
            union { long locations_count; long count; };
            union
            {
                TAG_POINTER(s_new_location) locations;
                TAG_POINTER(fire_team_definition) fire_teams;
                TAG_POINTER(fire_team_definition) squads;
            };
            long locations_definition;
        };
    };
    short editor_folder_index;
};
struct actor_starting_location_definition
{
    union { long name; short flags; };
    long starting_location_name;
    union { c_ai_point3d position; c_ai_point3d point; };
    real_euler_angles2d facing;
    float roll;
    long initial_movement_mode;
    short character;
    short primary_weapon;
    short secondary_weapon;
    char spare_after_secondary_weapon[0x30 - 0x2e];
    short vehicle_type;
    union { short seat_type; short priority; };
    short grenade_type;
    short initial_state;
    long actor_variant;
    long vehicle_variant;
    float initial_movement_distance;
    union { short emitter_palette_index; unsigned short emitter_index; };
    short giant_index;
    short biped_index;
    short movement_mode;
    char script_name[32];
    short script_index;
    short equipment_palette_index;
    long activity_name;
    e_activity_patrol_source activity_patrol_source;
    short activity_variant_index;
    short activity_variant;
    short patrol_point_count;
    s_tag_block patrol_block;
};
typedef char starting_location_priority_offset[(offsetof(actor_starting_location_definition, priority) == 0x32) ? 1 : -1];
typedef char squad_definition_editor_folder_offset
    [(offsetof(squad_definition, editor_folder_index) == 0x3c) ? 1 : -1];
typedef char squad_definition_header_size[(sizeof(squad_definition) == 64) ? 1 : -1];
typedef char fire_team_definition_header_size[(sizeof(fire_team_definition) == 96) ? 1 : -1];
typedef char starting_location_definition_header_size[(sizeof(actor_starting_location_definition) == 136) ? 1 : -1];
typedef char fire_team_patrol_count_offset[(offsetof(fire_team_definition, patrol_point_count) == 68) ? 1 : -1];
typedef char fire_team_patrol_block_offset[(offsetof(fire_team_definition, patrol_block) == 72) ? 1 : -1];
typedef char starting_location_patrol_count_offset[(offsetof(actor_starting_location_definition, patrol_point_count) == 122) ? 1 : -1];
typedef char starting_location_patrol_block_offset[(offsetof(actor_starting_location_definition, patrol_block) == 124) ? 1 : -1];
typedef char actor_starting_location_definition_initial_movement_mode_offset
    [(offsetof(actor_starting_location_definition, initial_movement_mode) == 0x24) ? 1 : -1];
typedef char actor_starting_location_definition_initial_state_offset[(offsetof(actor_starting_location_definition, initial_state) == 0x36) ? 1 : -1];
typedef char actor_starting_location_definition_equipment_palette_index_offset
    [(offsetof(actor_starting_location_definition, equipment_palette_index) == 0x6e) ? 1 : -1];
typedef char actor_starting_location_definition_activity_name_offset[(offsetof(actor_starting_location_definition, activity_name) == 0x70) ? 1 : -1];
typedef char fire_team_definition_activity_offset[(offsetof(fire_team_definition, activity) == 0x3c) ? 1 : -1];
typedef char starting_location_starting_location_name_offset[(offsetof(actor_starting_location_definition, starting_location_name) == 0x4) ? 1 : -1];
typedef char starting_location_primary_weapon_offset[(offsetof(actor_starting_location_definition, primary_weapon) == 0x2a) ? 1 : -1];
typedef char starting_location_secondary_weapon_offset[(offsetof(actor_starting_location_definition, secondary_weapon) == 0x2c) ? 1 : -1];
typedef char starting_location_vehicle_type_offset[(offsetof(actor_starting_location_definition, vehicle_type) == 0x30) ? 1 : -1];
typedef char starting_location_seat_type_offset[(offsetof(actor_starting_location_definition, seat_type) == 0x32) ? 1 : -1];
typedef char starting_location_grenade_type_offset[(offsetof(actor_starting_location_definition, grenade_type) == 0x34) ? 1 : -1];
typedef char starting_location_actor_variant_offset[(offsetof(actor_starting_location_definition, actor_variant) == 0x38) ? 1 : -1];
typedef char starting_location_vehicle_variant_offset[(offsetof(actor_starting_location_definition, vehicle_variant) == 0x3c) ? 1 : -1];
typedef char starting_location_initial_movement_distance_offset[(offsetof(actor_starting_location_definition, initial_movement_distance) == 0x40) ? 1 : -1];
typedef char starting_location_emitter_palette_index_offset[(offsetof(actor_starting_location_definition, emitter_palette_index) == 0x44) ? 1 : -1];
typedef char starting_location_giant_index_offset[(offsetof(actor_starting_location_definition, giant_index) == 0x46) ? 1 : -1];
typedef char starting_location_biped_index_offset[(offsetof(actor_starting_location_definition, biped_index) == 0x48) ? 1 : -1];
typedef char starting_location_movement_mode_offset[(offsetof(actor_starting_location_definition, movement_mode) == 0x4a) ? 1 : -1];

typedef char fire_team_activity_type_offset
    [(offsetof(fire_team_definition, activity_type) == 0x40) ? 1 : -1];
typedef char squad_trigger_index_offset
    [(offsetof(squad_definition, trigger_index) == 0x2a) ? 1 : -1];
typedef char starting_location_activity_patrol_source_offset
    [(offsetof(actor_starting_location_definition, activity_patrol_source) == 0x74) ? 1 : -1];
typedef char starting_location_activity_variant_index_offset
    [(offsetof(actor_starting_location_definition, activity_variant_index) == 0x76) ? 1 : -1];

#endif
