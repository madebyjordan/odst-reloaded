// blamlibxbox/bsp3d.obj: from the records 0x9bc18
// @flags /TP /O2
// @address 0x9bc18 ?bsp3d_test_point@@YAJPBUbsp3d@@JPBTreal_point3d@@@Z
#include <ppcintrinsics.h>

#include "math/real_math.h"
#include "physics/bsp3d.h"
#include "physics/collision_bsp_types.h"
#include "tag_files/tag_types.h"
// Retail 0x823e45f0. Negative children are leaves. All bits set denotes the exterior.
long bsp3d_test_point(collision_bsp_reference ref, const real_point3d *point)
{
    const collision_bsp *bsp = ref.bsp;
    if (!bsp || !bsp->bsp3d_nodes.count)
        return -1;
    const real_plane3d *planes = (const real_plane3d *)bsp->planes.address;
    long child = 0;
    if (ref.large) {
        const bsp3d_node_large *nodes = (const bsp3d_node_large *)bsp->bsp3d_nodes.address;
        do {
            const bsp3d_node_large &node = nodes[child];
            child = plane3d_distance_to_point(&planes[node.plane], point) < 0.0f ? node.back_child : node.front_child;
        } while (child >= 0);
        return child == -1 ? -1 : (child & 0x7fffffff);
    }
    const bsp3d_node *nodes = (const bsp3d_node *)bsp->bsp3d_nodes.address;
    do {
        const bsp3d_node &node = nodes[child];
        child = plane3d_distance_to_point(&planes[node.plane], point) < 0.0f ? node.back_child : node.front_child;
    } while (child >= 0);
    return child == -1 ? -1 : (child & 0x7fffff);
}

long bsp3d_test_point(const bsp3d *compact, long, const real_point3d *point)
{
    return bsp3d_test_point((const collision_bsp *)compact, point);
}

real_plane3d *collision_bsp_reference::oriented_plane(long designator, real_plane3d *result) const
{
    const real_plane3d &source = plane(designator & 0x7fffffff);
    if (designator < 0)
        plane3d_negate(&source, result);
    else
        *result = source;
    return result;
}
