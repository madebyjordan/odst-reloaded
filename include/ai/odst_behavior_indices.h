#ifndef AI_ODST_BEHAVIOR_INDICES_H
#define AI_ODST_BEHAVIOR_INDICES_H

// Keep the shared behavior IDs used by the native callbacks. These additional slots
// map to authored ODST style bits in style_flags_odst.h.
enum
{
    k_behavior_squad_patrol = 197,
    k_behavior_engineer_control,
    k_behavior_engineer_slave,
    k_behavior_engineer_free,
    k_behavior_engineer_equipment,
    k_behavior_engineer_explode,
    k_behavior_engineer_broken_detonation,
    k_behavior_boost_allies,
    k_behavior_fight_positioning,
    k_behavior_kungfu_cover,
    k_behavior_inspect,
    k_behavior_count
};

#endif
