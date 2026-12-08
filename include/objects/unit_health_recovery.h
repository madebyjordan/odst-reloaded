#ifndef OBJECTS_UNIT_HEALTH_RECOVERY_H
#define OBJECTS_UNIT_HEALTH_RECOVERY_H

#include <stddef.h>
#include <string.h>
#include "units/unit_types.h"

struct s_equipment_health_pack_definition
{
    float health_given;
    float stamina_given;
};
static_assert(sizeof(s_equipment_health_pack_definition) == 8, "ODST health pack");
static_assert(offsetof(s_equipment_health_pack_definition, stamina_given) == 4, "ODST stamina grant");

// ODST 0x82287e68 stores these three floats consecutively at unit +0x378.
// The retained H3 unit has live damage records there. Its unused debug-input
// storage travels with the unit through checkpoints and preserves derived sizes.
struct s_unit_health_recovery
{
    float end_tick;
    float health_per_second;
    float stamina_per_second;
};
static_assert(sizeof(s_unit_health_recovery) == 0xc, "ODST unit recovery size");
static_assert(offsetof(s_unit_health_recovery, health_per_second) == 4, "ODST unit +0x37c");
static_assert(offsetof(s_unit_health_recovery, stamina_per_second) == 8, "ODST unit +0x380");
static_assert(sizeof(((_unit_datum *)0)->debug_unit_input) >= sizeof(s_unit_health_recovery), "PC unit recovery storage");

inline void unit_queue_health_recovery(_unit_datum &unit, long now, long duration_ticks, float duration,
    float health, float stamina)
{
    s_unit_health_recovery recovery;
    memcpy(&recovery, unit.debug_unit_input, sizeof(recovery));
    float remaining = recovery.end_tick - (float)now;
    float span = (float)duration_ticks;
    float scale;
    if (remaining > 0.0f) {
        // Retail merges pending grants in ticks before computing the new rates.
        health += recovery.health_per_second * remaining;
        stamina += recovery.stamina_per_second * remaining;
        if (remaining > span)
            span = remaining;
        scale = 1.0f / span;
    } else {
        scale = 1.0f / duration;
    }
    recovery.end_tick = (float)now + span + 1.0f;
    recovery.health_per_second = health * scale;
    recovery.stamina_per_second = stamina * scale;
    memcpy(unit.debug_unit_input, &recovery, sizeof(recovery));
}

inline void unit_update_health_recovery(object_datum &object, const _unit_datum &unit, long now, float tick_length)
{
    s_unit_health_recovery recovery;
    memcpy(&recovery, unit.debug_unit_input, sizeof(recovery));
    if (object.m_damage_flags.test(_object_damage_body_depleted_bit) || (float)now >= recovery.end_tick)
        return;
    float health = object.body_vitality + recovery.health_per_second * tick_length;
    float stamina = object.shield_vitality + recovery.stamina_per_second * tick_length;
    object.body_vitality = health < 1.0f ? health : 1.0f;
    object.shield_vitality = stamina < 1.0f ? stamina : 1.0f;
}

bool unit_can_consume_health_pack(const unit_datum &unit, long item_definition);

#endif
