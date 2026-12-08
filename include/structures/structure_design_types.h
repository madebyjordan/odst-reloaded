#ifndef STRUCTURES_STRUCTURE_DESIGN_TYPES_H
#define STRUCTURES_STRUCTURE_DESIGN_TYPES_H

#include <stddef.h>
#include "tag_files/tag_types.h"

struct s_structure_design
{
    long version;
    s_tag_block soft_ceiling_mopp_codes;
    s_tag_block soft_ceilings;
    s_tag_block water_mopp_codes;
    s_tag_block water_groups;
    s_tag_block water_instances;
    float pda_z_plane_minimum; // ODST (TagTool PdaZPlaneMin)
};
static_assert(sizeof(s_structure_design) == 0x44, "ODST StructureDesign is 0x44 bytes");
static_assert(offsetof(s_structure_design, soft_ceiling_mopp_codes) == 4, "sddt soft ceiling mopp codes");
static_assert(offsetof(s_structure_design, water_mopp_codes) == 0x1c, "sddt water mopp codes");

#endif
