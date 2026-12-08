#ifndef AI_PATHFINDING_DATA_H
#define AI_PATHFINDING_DATA_H

#include <stddef.h>

#include "tag_files/tag_types.h"
#include "math/real_math_types.h"

// Element of pathfinding_data::instanced_geometry_refs: the runtime instance
// slot an instanced-geometry instance maps to, plus an unread trailing word.
struct s_pathfinding_instanced_geometry_ref
{
    unsigned short index;
    unsigned short : 16;
};

typedef char pathfinding_instanced_geometry_ref_size[(sizeof(s_pathfinding_instanced_geometry_ref) == 4) ? 1 : -1];

// ODST pathfinding data (TagTool ResourcePathfinding, 0x94 bytes): the element of
// s_structure_bsp_cache_file_tag_resources::pathfinding_data in the BSP's pathfinding tag resource.
// Halo 3 kept a 0xa0-byte copy in the sbsp tag with a 0xc-byte block at +0x64; ODST's
// resource form drops it, so every block from bsp2d_roots on sits 0xc lower
// (giant_sector_from_point 0x824a7118 reads +0x64, pathfinding_find_seam_link 0x824ad218 +0x70,
// pathfinding_find_jump_seam 0x824ad3a8 +0x7c; H3 +0x70/+0x7c/+0x88). Only observed fields are named.
struct pathfinding_data
{
    s_tag_block sectors;
    s_tag_block links;
    s_tag_block refs;
    s_tag_block bsp2d_nodes;
    c_typed_tag_block<real_point3d> vertices;
    s_tag_block object_refs;
    s_tag_block hints;
    s_tag_block instanced_geometry_refs;
    // March pathfinding_data_valid (82e98028) compares this word against
    // structure_bsp->import_info_checksum: the import stamp this pathfinding was generated from.
    long import_info_checksum;
    s_tag_block bsp2d_roots;
    // pathfinding_find_seam_link indexes a block of link-index tag blocks here.
    s_tag_block seam_link_indices;
    s_tag_block seams;
    s_tag_block doors;
};

static_assert(offsetof(pathfinding_data, links) == 0xc, "pathfinding links");
static_assert(offsetof(pathfinding_data, bsp2d_nodes) == 0x24, "pathfinding bsp2d nodes");
static_assert(offsetof(pathfinding_data, vertices) == 0x30, "pathfinding vertices");
static_assert(offsetof(pathfinding_data, hints) == 0x48, "pathfinding hints (ODST c_hint_ref::valid 0x82506400)");
static_assert(offsetof(pathfinding_data, instanced_geometry_refs) == 0x54, "pathfinding instance refs");
static_assert(offsetof(pathfinding_data, bsp2d_roots) == 0x64, "ODST giant_sector_from_point 0x824a7118");
static_assert(offsetof(pathfinding_data, seam_link_indices) == 0x70, "ODST pathfinding_find_seam_link 0x824ad218");
static_assert(offsetof(pathfinding_data, seams) == 0x7c, "ODST pathfinding_find_jump_seam 0x824ad3a8");
static_assert(sizeof(pathfinding_data) == 0x94, "ODST ResourcePathfinding");

#endif // AI_PATHFINDING_DATA_H
