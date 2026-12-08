#ifndef STRUCTURES_STRUCTURE_RUNTIME_RESOURCES_H
#define STRUCTURES_STRUCTURE_RUNTIME_RESOURCES_H

#include "physics/collision_bsp_types.h"
#include "math/real_math_types.h"

struct s_structure_bsp_resources
{
    c_typed_tag_block<struct collision_bsp> compact_collision_bsps;
    c_typed_tag_block<struct collision_bsp> large_collision_bsps;
    s_tag_block instanced_geometry_definitions;
    s_tag_block havok_data;          // ODST
    s_collision_bsp_pointers get_collision_bsp_pointers() const
    {
        s_collision_bsp_pointers result = {};
        if (compact_collision_bsps.count() == 1)
            result.compact = compact_collision_bsps.begin();
        else if (large_collision_bsps.count())
            result.large = large_collision_bsps.begin();
        return result;
    }

    collision_bsp_reference get_collision_bsp() const { return get_collision_bsp_pointers().get(); }

};

static_assert(sizeof(s_structure_bsp_resources) == 0x30, "ODST structure collision resource");
static_assert(offsetof(s_structure_bsp_resources, compact_collision_bsps) == 0, "compact BSP block");
static_assert(offsetof(s_structure_bsp_resources, large_collision_bsps) == 0xc, "large BSP block");
static_assert(offsetof(s_structure_bsp_resources, instanced_geometry_definitions) == 0x18, "instanced geometry");
static_assert(offsetof(s_structure_bsp_resources, havok_data) == 0x24, "Havok data");

class c_structure_bsp_resource_interface
{
    unsigned int m_datum_index;
public:
    s_structure_bsp_resources *get_resources() const;
    unsigned int get_datum_index() const { return m_datum_index; }
};

#endif
