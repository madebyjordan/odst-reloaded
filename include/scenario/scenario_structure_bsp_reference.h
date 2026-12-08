#ifndef SCENARIO_SCENARIO_STRUCTURE_BSP_REFERENCE_H
#define SCENARIO_SCENARIO_STRUCTURE_BSP_REFERENCE_H

#include <stddef.h>

#include "tag_files/tag_types.h"

struct scenario_structure_bsp_reference
{
    s_tag_reference structure_bsp;
    s_tag_reference structure_design;
    char spare_before_flags[0x40 - 32];
    unsigned short flags;                        // TagTool StructureBspFlags; bit 10 no_ai_attachment (ODST pathfinding_data_get)
    short default_sky_index;
    short fade_start;
    short fade_end;
    s_tag_reference decorator_model;
    s_tag_reference wind;
    char spare_after_wind[108 - 0x68];
};

enum { _structure_bsp_reference_no_ai_attachment_bit = 10 };
static_assert(offsetof(scenario_structure_bsp_reference, flags) == 0x40, "ODST pathfinding_data_get 0x820ad93c");
static_assert(offsetof(scenario_structure_bsp_reference, default_sky_index) == 0x42, "default sky index");
typedef char scenario_structure_fade_start_offset[(offsetof(scenario_structure_bsp_reference, fade_start) == 0x44) ? 1 : -1];
typedef char scenario_structure_fade_end_offset[(offsetof(scenario_structure_bsp_reference, fade_end) == 0x46) ? 1 : -1];

typedef char scenario_structure_bsp_reference_size[(sizeof(scenario_structure_bsp_reference) == 108) ? 1 : -1];
typedef char scenario_structure_bsp_reference_decorator_offset[(offsetof(scenario_structure_bsp_reference, decorator_model.index) == 0x54) ? 1 : -1];
typedef char scenario_structure_bsp_reference_wind_offset[(offsetof(scenario_structure_bsp_reference, wind.index) == 0x64) ? 1 : -1];
typedef char scenario_structure_bsp_reference_tag_index_offset[(offsetof(scenario_structure_bsp_reference, structure_bsp.index) == 12) ? 1 : -1];
// Water physics reads the structure design index and
// passes that index to tag_get('sddt', index).
typedef char scenario_structure_bsp_reference_design_index_offset[(offsetof(scenario_structure_bsp_reference, structure_design.index) == 28) ? 1 : -1];

#endif // SCENARIO_SCENARIO_STRUCTURE_BSP_REFERENCE_H
