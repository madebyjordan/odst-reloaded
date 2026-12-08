#ifndef OBJECTS_DAMAGE_REPORTING_H
#define OBJECTS_DAMAGE_REPORTING_H

#include "game/game_results.h"
#include "objects/damage_reporting_types.h"

// The postgame implement list still indexes the Halo 3 results layout.
enum { _damage_reporting_type_count = 61 };
extern const long g_damage_reporting_type_string_list[_damage_reporting_type_count];

inline e_game_results_damage_breakdown_type damage_reporting_type_get_category(long type)
{
    if (type < 0 || type >= k_damage_reporting_type_count)
        return _game_results_damage_breakdown_type_none;
    if (type == _damage_reporting_type_shade_turret)
        return _game_results_damage_breakdown_type_weapon;
    // The results category table has the Halo 3 ordering.
    if (type >= _damage_reporting_type_banshee)
        --type;
    return g_game_results_damage_type_descriptions[type].breakdown_type;
}

#endif // OBJECTS_DAMAGE_REPORTING_H
