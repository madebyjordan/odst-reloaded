#ifndef PHYSICS_COLLISION_BSP_QUERY_TYPES_H
#define PHYSICS_COLLISION_BSP_QUERY_TYPES_H

#include <stddef.h>
#include "math/real_math_types.h"

struct collision_bsp_test_vector_result
{
    float fraction;
    const real_plane3d *plane;
    long leaf_index;
    long surface_index;
    long plane_index;
    bool plane_negated;
    unsigned char flags;
    unsigned char breakable_surface_bit;
    unsigned short material;
    long leaf_count;
    long leaf_indices[256];
    unsigned char breakable_surface;
};

struct collision_bsp_test_sphere_result
{
    long surface_count;
    long surface_indices[256];
    long surface_leaf_indices[256];
    long edge_count;
    long edge_indices[256];
    long edge_leaf_indices[256];
    long vertex_count;
    long vertex_indices[256];
    long vertex_leaf_indices[256];
    long leaf_count;
    long leaf_indices[256];
};

// Retail 0x823da688..0x823da714. Native PC pointers add padding after fraction.
static_assert(sizeof(collision_bsp_test_vector_result) == (sizeof(void *) == 4 ? 0x424 : 0x430), "vector result");
static_assert(offsetof(collision_bsp_test_vector_result, plane_negated) == offsetof(collision_bsp_test_vector_result, plane_index) + 4, "plane orientation");
static_assert(offsetof(collision_bsp_test_vector_result, flags) == offsetof(collision_bsp_test_vector_result, plane_negated) + 1, "surface flags");
static_assert(offsetof(collision_bsp_test_vector_result, leaf_count) == (sizeof(void *) == 4 ? 0x1c : 0x24), "leaf count");
static_assert(offsetof(collision_bsp_test_vector_result, breakable_surface) == (sizeof(void *) == 4 ? 0x420 : 0x428), "breakable surface");
typedef char collision_sphere_result_size[(sizeof(collision_bsp_test_sphere_result) == 0x1c10) ? 1 : -1];
typedef char collision_sphere_result_edges_offset[(offsetof(collision_bsp_test_sphere_result, edge_count) == 0x804) ? 1 : -1];
typedef char collision_sphere_result_vertices_offset[(offsetof(collision_bsp_test_sphere_result, vertex_count) == 0x1008) ? 1 : -1];
typedef char collision_sphere_result_leaves_offset[(offsetof(collision_bsp_test_sphere_result, leaf_count) == 0x180c) ? 1 : -1];

#endif // PHYSICS_COLLISION_BSP_QUERY_TYPES_H
