#ifndef PHYSICS_COLLISION_BSP_CACHE_TYPES_H
#define PHYSICS_COLLISION_BSP_CACHE_TYPES_H

#include <stddef.h>
#include "tag_files/tag_types.h"
#include "structures/structure_instanced_geometry_definition.h"
#include "math/real_math_types.h"

// ODST 0x820ab144 selects one of sixteen pairs per thread.
struct s_collision_bsp_cache_user {
    s_collision_bsp_pointers collision_bsps[16];
    c_typed_tag_block<structure_instanced_geometry_definition> instanced_geometry_definitions[16];
};

struct s_collision_bsp_cache {
    s_collision_bsp_cache_user thread_users[9];
};

static_assert(sizeof(s_collision_bsp_pointers) == 8, "ODST cached BSP pair");
static_assert(offsetof(s_collision_bsp_pointers, large) == 4, "large BSP pointer");
static_assert(offsetof(s_collision_bsp_cache_user, instanced_geometry_definitions) == 0x80, "instance cache");
static_assert(sizeof(s_collision_bsp_cache_user) == 0x140, "ODST BSP cache thread stride");

#endif
