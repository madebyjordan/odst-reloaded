#ifndef PHYSICS_BSP3D_H
#define PHYSICS_BSP3D_H

// Functions defined in src/blamlibxbox/bsp3d.cpp that other units call, and the node they walk: one 64-bit word with front_child in
// bits 63..40, back_child in 39..16 and plane in 15..0; the console allocates bit-fields from the most significant
// bit, x86 from the least, so the declaration order is reversed for clang.

#include <stddef.h>

struct bsp3d;
struct collision_bsp_reference;
union real_point3d;

struct bsp3d_node {
#if defined(_XBOX) && !defined(__clang__)
    __int64 front_child : 24;
    __int64 back_child : 24;
    __int64 plane : 16;
#else
    __int64 plane : 16;
    __int64 back_child : 24;
    __int64 front_child : 24;
#endif
};

struct bsp3d_node_large {
    long plane;
    long back_child;
    long front_child;
};

static_assert(sizeof(bsp3d_node) == 8, "compact collision node");
static_assert(sizeof(bsp3d_node_large) == 12, "ODST large collision node");
static_assert(offsetof(bsp3d_node_large, plane) == 0, "large BSP node plane");
static_assert(offsetof(bsp3d_node_large, back_child) == 4, "large BSP back child");
static_assert(offsetof(bsp3d_node_large, front_child) == 8, "large BSP front child");

long bsp3d_test_point(collision_bsp_reference bsp, const real_point3d *point);
long bsp3d_test_point(const bsp3d *bsp, long unused, const real_point3d *point);

#endif // PHYSICS_BSP3D_H
