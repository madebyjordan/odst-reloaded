#ifndef CREATURES_CREATURE_DEFINITIONS_H
#define CREATURES_CREATURE_DEFINITIONS_H

#include "tag_files/tag_types.h"
#include "objects/object_definitions.h"
#include "physics/character_physics_definition_types.h"

// The creature tag ('crea'). Only the fields after the shared object definition that cleaned units read are named.
// The character physics definition at 0x110 is what motor_system_creature passes to character_physics_*_initialize.
struct creature_definition : s_object_definition
{
    unsigned long flags;                            // damage.cpp tests bit 1 in area_effect_infection_form_damage
    short default_team;                             // creatures.cpp creatures_creature_definition
    short motion_sensor_blip_size;
    float turning_velocity_maximum;                 // creature_ground_motor_program.cpp creature_update_turning
    float turning_acceleration_maximum;
    float casual_turning_modifier;                  // scales both while the control asks for casual turning
    float autoaim_width;
    s_character_physics_definition physics;
    s_tag_reference attached_damage_effect;
    s_tag_reference attached_shield_damage_effect;
    s_tag_block campaign_metagame;
    float destroy_after_death_time_lower;
    float destroy_after_death_time_upper;
};

#if defined(_M_PPCBE) || defined(_XBOX)
typedef char creature_definition_metagame_offset[(offsetof(creature_definition, campaign_metagame) == 0x1f0) ? 1 : -1];
typedef char creature_definition_blip_size_offset[(offsetof(creature_definition, motion_sensor_blip_size) == 0x10a) ? 1 : -1];
typedef char creature_definition_offset_flags[(offsetof(creature_definition, flags) == 0x104) ? 1 : -1];
typedef char creature_definition_offset_default_team[(offsetof(creature_definition, default_team) == 0x108) ? 1 : -1];
typedef char creature_definition_offset_turning_velocity_maximum[(offsetof(creature_definition, turning_velocity_maximum) == 0x10c) ? 1 : -1];
typedef char creature_definition_offset_physics[(offsetof(creature_definition, physics) == 0x11c) ? 1 : -1];
typedef char creature_definition_offset_attached_damage_effect[(offsetof(creature_definition, attached_damage_effect) == 0x1d0) ? 1 : -1];
typedef char creature_definition_offset_attached_shield_damage_effect[(offsetof(creature_definition, attached_shield_damage_effect) == 0x1e0) ? 1 : -1];
typedef char creature_definition_offset_destroy_after_death_time[(offsetof(creature_definition, destroy_after_death_time_lower) == 0x1fc) ? 1 : -1];
#endif
// ODST layout on every build (the checks above only run on Xbox); Creature grew 0x1f8 -> 0x204.
static_assert(offsetof(creature_definition, campaign_metagame) == 0x1f0, "ODST crea campaign metagame");
static_assert(offsetof(creature_definition, destroy_after_death_time_lower) == 0x1fc, "ODST crea destroy after death");
static_assert(sizeof(creature_definition) == 0x204, "ODST Creature is 0x204 bytes");

#endif // CREATURES_CREATURE_DEFINITIONS_H
