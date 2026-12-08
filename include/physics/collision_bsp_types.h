#ifndef PHYSICS_COLLISION_BSP_TYPES_H
#define PHYSICS_COLLISION_BSP_TYPES_H

#include <stddef.h>
#include "tag_files/tag_types.h"
#include "math/real_math_types.h"

struct collision_bsp
{
    s_tag_block bsp3d_nodes;
    s_tag_block planes;
    s_tag_block leaves;
    s_tag_block bsp2d_references;
    s_tag_block bsp2d_nodes;
    s_tag_block surfaces;
    s_tag_block edges;
    s_tag_block vertices;
};

struct collision_surface
{
    short plane;
    unsigned short first_edge;
    short material;
    short breakable_surface_bit;
    short breakable_surface;
    unsigned char flags;
    unsigned char best_plane_calculation_vertex_index;
};

struct collision_edge
{
    unsigned short vertices[2];
    unsigned short edges[2];
    short surfaces[2];
};

struct collision_vertex
{
    real_point3d point;
    unsigned short first_edge;
    unsigned short sink;
};

// ODST's large BSP shares the tag-block directory with the compact BSP.
// The records below are indexed by 0x823da3a8, 0x823dabc8 and 0x823dafd0.
struct collision_surface_large
{
    long plane;
    long first_edge;
    short material;
    short breakable_surface_bit;
    short breakable_surface;
    unsigned char flags;
    unsigned char best_plane_calculation_vertex_index;
};

struct collision_edge_large
{
    long vertices[2];
    long edges[2];
    long surfaces[2];
};

struct collision_vertex_large
{
    real_point3d point;
    long first_edge;
    long sink;
};

struct collision_reference_large
{
    long plane_index;
    long node_index;
};

struct bsp2d_node_large
{
    real_plane2d plane;
    long children[2];
};

static_assert(sizeof(collision_bsp) == 0x60, "ODST collision block directory");
static_assert(offsetof(collision_bsp, planes) == 0x0c, "planes");
static_assert(offsetof(collision_bsp, leaves) == 0x18, "leaves");
static_assert(offsetof(collision_bsp, bsp2d_references) == 0x24, "leaf references");
static_assert(offsetof(collision_bsp, bsp2d_nodes) == 0x30, "2D nodes");
static_assert(offsetof(collision_bsp, surfaces) == 0x3c, "surfaces");
static_assert(offsetof(collision_bsp, edges) == 0x48, "edges");
static_assert(offsetof(collision_bsp, vertices) == 0x54, "vertices");
static_assert(sizeof(collision_reference_large) == 8 && offsetof(collision_reference_large, node_index) == 4, "large BSP reference");
static_assert(sizeof(bsp2d_node_large) == 0x14 && offsetof(bsp2d_node_large, children) == 0xc, "large 2D node");
static_assert(sizeof(collision_surface_large) == 0x10, "large collision surface");
static_assert(offsetof(collision_surface_large, first_edge) == 4, "first edge");
static_assert(offsetof(collision_surface_large, material) == 8, "material");
static_assert(offsetof(collision_surface_large, breakable_surface_bit) == 0xa, "breakable bit");
static_assert(offsetof(collision_surface_large, breakable_surface) == 0xc, "breakable set");
static_assert(offsetof(collision_surface_large, flags) == 0xe, "surface flags");
static_assert(sizeof(collision_edge_large) == 0x18 && offsetof(collision_edge_large, edges) == 8 &&
              offsetof(collision_edge_large, surfaces) == 0x10, "large collision edge");
static_assert(sizeof(collision_vertex_large) == 0x14 && offsetof(collision_vertex_large, first_edge) == 0xc &&
              offsetof(collision_vertex_large, sink) == 0x10, "large collision vertex");

// Keep the orientation or terminal flag in bit 31 when widening a compact
// designator. Sign extension alone would set unrelated index bits.
inline long collision_widen_designator(long value, long index_mask)
{
    return value < 0 ? (long)(0x80000000UL | (value & index_mask)) : value;
}

struct collision_bsp_reference
{
    const collision_bsp *bsp;
    bool large;

    collision_bsp_reference(const collision_bsp *data = 0, bool is_large = false) : bsp(data), large(is_large) {}

    collision_surface_large surface(long index) const
    {
        if (large)
            return ((const collision_surface_large *)bsp->surfaces.address)[index];
        const collision_surface &s = ((const collision_surface *)bsp->surfaces.address)[index];
        collision_surface_large result = {collision_widen_designator(s.plane, 0x7fff), s.first_edge, s.material,
            s.breakable_surface_bit, s.breakable_surface, s.flags, s.best_plane_calculation_vertex_index};
        return result;
    }

    collision_edge_large edge(long index) const
    {
        if (large)
            return ((const collision_edge_large *)bsp->edges.address)[index];
        const collision_edge &e = ((const collision_edge *)bsp->edges.address)[index];
        collision_edge_large result = {{e.vertices[0], e.vertices[1]}, {e.edges[0], e.edges[1]}, {e.surfaces[0], e.surfaces[1]}};
        return result;
    }

    const real_point3d &vertex(long index) const
    {
        return large ? ((const collision_vertex_large *)bsp->vertices.address)[index].point
                     : ((const collision_vertex *)bsp->vertices.address)[index].point;
    }

    long vertex_first_edge(long index) const
    {
        return large ? ((const collision_vertex_large *)bsp->vertices.address)[index].first_edge
                     : ((const collision_vertex *)bsp->vertices.address)[index].first_edge;
    }

    short vertex_sink(long index) const
    {
        // The resource loader swaps the large vertex's final word as a unit.
        // The retail shape reads the signed halfword at its big-endian start.
        return large ? (short)((unsigned long)((const collision_vertex_large *)bsp->vertices.address)[index].sink >> 16)
                     : (short)((const collision_vertex *)bsp->vertices.address)[index].sink;
    }

    real_plane3d *oriented_plane(long designator, real_plane3d *result) const;

    const real_plane3d &plane(long index) const { return ((const real_plane3d *)bsp->planes.address)[index]; }
};

struct s_collision_bsp_pointers {
    TAG_POINTER(const collision_bsp) compact;
    TAG_POINTER(const collision_bsp) large;

    collision_bsp_reference get() const
    {
        if (compact)
            return collision_bsp_reference((const collision_bsp *)compact);
        return collision_bsp_reference(large, true);
    }
};

typedef char collision_surface_size[(sizeof(collision_surface) == 12) ? 1 : -1];
typedef char collision_surface_breakable_bit_offset[(offsetof(collision_surface, breakable_surface_bit) == 6) ? 1 : -1];
typedef char collision_surface_breakable_offset[(offsetof(collision_surface, breakable_surface) == 8) ? 1 : -1];
typedef char collision_surface_flags_offset[(offsetof(collision_surface, flags) == 10) ? 1 : -1];
typedef char collision_surface_best_vertex_offset[(offsetof(collision_surface, best_plane_calculation_vertex_index) == 11) ? 1 : -1];
typedef char collision_edge_size[(sizeof(collision_edge) == 12) ? 1 : -1];
typedef char collision_vertex_size[(sizeof(collision_vertex) == 16) ? 1 : -1];

#endif // PHYSICS_COLLISION_BSP_TYPES_H
