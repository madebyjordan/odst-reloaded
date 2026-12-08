#ifndef AI_PATHFINDING_RESOURCE_H
#define AI_PATHFINDING_RESOURCE_H

#include "ai/pathfinding_data.h"
#include "cache/cache_file_tag_resource_runtime.h"
#include "structures/structure_bsp_seam_types.h"
#include "structures/structure_bsp_tag.h"
#include "tag_files/tag_resource_types.h"

// ODST moved a BSP's pathfinding out of the sbsp tag (its +0xf4 block is empty in retail maps) into the
// pathfinding tag resource named by the handle at sbsp +0x388. pathfinding_data_get (0x820ad8e0),
// c_sector_ref::valid (0x820c2490) and c_hint_ref::valid (0x82506400) all inline this lookup: resolve the
// handle, then take s_structure_bsp_cache_file_tag_resources::pathfinding_data (+0x24) when it is non-empty.
// Retail indexes the resource table directly; tag_resource_available adds the unloaded-handle check.
static __forceinline pathfinding_data *structure_bsp_pathfinding_data_get(const structure_bsp *bsp)
{
    pathfinding_data *result = 0;
    const s_tag_resource handle = {bsp->resource.pathfinding_resource_handle};
    const s_structure_bsp_cache_file_tag_resources *resources =
        static_cast<const s_structure_bsp_cache_file_tag_resources *>(tag_resource_available(&handle));
    if (resources && resources->pathfinding_data.count > 0 && resources->pathfinding_data.address)
        result = (pathfinding_data *)resources->pathfinding_data.address;
    return result;
}

#endif // AI_PATHFINDING_RESOURCE_H
