#ifndef STRUCTURES_STRUCTURE_SEAM_TYPES_H
#define STRUCTURES_STRUCTURE_SEAM_TYPES_H

#if defined(HALO3_64BIT)
#include <stddef.h>
#endif
#include "math/real_math_types.h"
#include "memory/static_arrays.h"

#if defined(HALO3_64BIT)
enum { k_maximum_structure_seams = 128 };
#else
enum { k_maximum_structure_seams = 64 };
#endif

typedef c_static_flags<k_maximum_structure_seams> c_structure_seam_flags;

struct s_seam_cluster_mapping
{
    union
    {
        long geometry[3];
        real_point3d position;
    };
#if defined(HALO3_64BIT)
    short cluster_indices[2];
    short cluster_mapping_indices[2];
#else
    signed char cluster_indices[2];
    signed char cluster_mapping_indices[2];
#endif
};

struct s_seam_mapping
{
    signed char structure_indices[2];
    short cluster_count;
    s_seam_cluster_mapping clusters[32];
};

struct s_structure_seam_globals
{
    c_static_flags<512> bsp_seam_flags[16];
    s_seam_mapping mappings[k_maximum_structure_seams];
    c_structure_seam_flags active_seam_flags;
    long connected_structure_bsp_mask;
};

#if defined(HALO3_64BIT)
static_assert(sizeof(s_seam_cluster_mapping) == 0x14 &&
    offsetof(s_seam_cluster_mapping, cluster_indices) == 0xc &&
    offsetof(s_seam_cluster_mapping, cluster_mapping_indices) == 0x10, "ODST seam cluster mapping layout");
static_assert(sizeof(s_seam_mapping) == 0x284, "ODST seam mapping size");
static_assert(offsetof(s_structure_seam_globals, mappings) == 0x400, "ODST seam mappings offset");
static_assert(offsetof(s_structure_seam_globals, active_seam_flags) == 0x14600, "ODST active seam flags offset");
static_assert(offsetof(s_structure_seam_globals, connected_structure_bsp_mask) == 0x14610, "ODST connected BSP mask offset");
static_assert(sizeof(s_structure_seam_globals) == 0x14614, "ODST structure seam globals allocation size");
#endif

#endif // STRUCTURES_STRUCTURE_SEAM_TYPES_H
