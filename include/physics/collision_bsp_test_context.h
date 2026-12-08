#ifndef PHYSICS_COLLISION_BSP_TEST_CONTEXT_H
#define PHYSICS_COLLISION_BSP_TEST_CONTEXT_H

#include "physics/collision_bsp_types.h"

struct structure_bsp;
struct s_structure_bsp_resources;
struct pathfinding_data;

struct s_collision_bsp_test_context
{
    long structure_bsp_index;
    structure_bsp *structure_bsp;
    s_structure_bsp_resources *resources;
    s_collision_bsp_pointers collision_geometry;
    pathfinding_data *runtime;
};

void collision_bsp_test_context_initialize(long structure_bsp_index, s_collision_bsp_test_context *context);

#if !defined(_WIN64) && !defined(__LP64__)
// ODST 0x8212f1f8 stores the BSP pointer pair before pathfinding.
static_assert(offsetof(s_collision_bsp_test_context, collision_geometry) == 0xc, "collision geometry");
static_assert(offsetof(s_collision_bsp_test_context, runtime) == 0x14, "pathfinding");
static_assert(sizeof(s_collision_bsp_test_context) == 0x18, "collision query context");
#endif

#endif // PHYSICS_COLLISION_BSP_TEST_CONTEXT_H
