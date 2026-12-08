#ifndef SCENARIO_SCENARIO_LIGHTMAP_DEFINITIONS_H
#define SCENARIO_SCENARIO_LIGHTMAP_DEFINITIONS_H

// Functions defined in src/blamlibxbox/scenario_lightmap_definitions.cpp that other units call.

struct s_scenario_lightmap_bsp_data;

// ODST 0x823548a8: kind 0 searches the per-pixel 'Lbsp' references, kind 1 the per-vertex ones.
s_scenario_lightmap_bsp_data *scenario_lightmap_find_bsp(long handle, long identifier, long kind = 0);
const s_scenario_lightmap_bsp_data *scenario_lightmap_get_bsp_data(long bsp_index);

// ODST object lighting stores the BSP in the high byte of each probe index.
enum { k_lightmap_probe_index_mask = 0x00ffffff, k_lightmap_probe_all = 0xfffa };

inline long scenario_lightmap_pack_probe_index(long bsp_index, long probe_index)
{
    return (bsp_index << 24) | (probe_index & k_lightmap_probe_index_mask);
}

#endif // SCENARIO_SCENARIO_LIGHTMAP_DEFINITIONS_H
