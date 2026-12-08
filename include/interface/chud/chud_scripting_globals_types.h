#ifndef INTERFACE_CHUD_CHUD_SCRIPTING_GLOBALS_TYPES_H
#define INTERFACE_CHUD_CHUD_SCRIPTING_GLOBALS_TYPES_H

#include <stddef.h>
#include "items/equipment.h"
#include "game/game_engine_scoring_globals.h"

struct s_chud_scripting_category
{
    bool visible[4];

    // The script commands broadcast a category change to every local user.
    void operator=(bool show)
    {
        for (long user = 0; user < NUMBEROF(visible); ++user)
            visible[user] = show;
    }
};

struct chud_script_flags
{
    bool show;
    bool enabled; // Written by the existing terminal open and close paths.
    bool user_visible[4];
    s_chud_scripting_category show_default;
    s_chud_scripting_category show_weapon_stats;
    s_chud_scripting_category show_crosshair;
    s_chud_scripting_category show_shield;
    s_chud_scripting_category show_grenades;
    s_chud_scripting_category show_messages;
    s_chud_scripting_category show_motion_sensor;
    s_chud_scripting_category show_spike_grenades;
    s_chud_scripting_category show_fire_grenades;

    const s_chud_scripting_category &category(short index) const
    {
        const s_chud_scripting_category chud_script_flags::* const categories[] = {
            &chud_script_flags::show_default, &chud_script_flags::show_weapon_stats,
            &chud_script_flags::show_crosshair, &chud_script_flags::show_shield,
            &chud_script_flags::show_grenades, &chud_script_flags::show_messages,
            &chud_script_flags::show_motion_sensor, &chud_script_flags::show_spike_grenades,
            &chud_script_flags::show_fire_grenades,
        };
        return this->*categories[index];
    }
};

struct s_chud_widget_fade
{
    float opacity;
    float target;
    long ticks_remaining;
};

struct chud_scripting_globals_tls
{
    s_equipment_slot equipment_slots[8];
    long user_index;
    unsigned char legacy_scripting_padding[0xc];
    union
    {
        bool show_consumables;
        s_game_engine_player_waypoint waypoints[16];
        s_game_engine_fade_entry player_waypoints[16];
    };
    chud_script_flags scripting;
    s_chud_scripting_category show_compass;
    s_chud_widget_fade widget_fades[4][10];
};

static_assert(offsetof(chud_scripting_globals_tls, waypoints) == 0x150, "CHUD waypoint storage");

#endif // INTERFACE_CHUD_CHUD_SCRIPTING_GLOBALS_TYPES_H
