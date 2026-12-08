// blamlibxbox/scenario_lightmap_definitions.obj: from the records 0x141348
// @compiler xdk6130
// @flags /TP /O2 /Oc
// @address 0x141348 ?scenario_lightmap_find_bsp@@YAPAUs_scenario_lightmap_bsp_data@@JJ@Z

/* Written from the binary's machine code */
#include "scenario/scenario_lightmap_definitions.h"
#include "tag_files/tag_types.h"
#include "tag_files/tag_groups.h"
#include "scenario/scenario_lightmap_types.h"
#include "scenario/scenario.h"
#include "scenario/scenario_tag.h"
// ODST (0x823547d0 / 0x823548a8): the scenario lightmap lists 'Lbsp' tags, per pixel (kind 0) or per vertex (kind 1);
// the one whose identifier is the BSP index is that BSP's lightmap data.
static __forceinline const s_tag_block *scenario_lightmap_references(const s_scenario_lightmap_definition *definition, long kind)
{
    return kind == 1 ? &definition->per_vertex_lightmap_data_references : &definition->per_pixel_lightmap_data_references;
}

static __forceinline s_scenario_lightmap_bsp_data *scenario_lightmap_reference_get(const s_tag_block *references, long index)
{
    long tag_index = TAG_BLOCK_GET_ELEMENT(references, index, s_tag_reference)->index;
    return tag_index == -1 ? 0 : (s_scenario_lightmap_bsp_data *)tag_get('Lbsp', tag_index);
}

s_scenario_lightmap_bsp_data *scenario_lightmap_find_bsp(long handle, long identifier, long kind)
{
    if (handle == -1)
        return 0;
    const s_scenario_lightmap_definition *definition = TAG_GET('sLdT', s_scenario_lightmap_definition, handle);
    if (!definition)
        return 0;
    const s_tag_block *references = scenario_lightmap_references(definition, kind);
    for (long i = 0; i < references->count; i++) {
        s_scenario_lightmap_bsp_data *bsp = scenario_lightmap_reference_get(references, i);
        if (bsp && bsp->identifier == identifier)
            return bsp;
    }
    return 0;
}

// ODST 0x82354970 prefers the per-pixel lightmap for this BSP.
const s_scenario_lightmap_bsp_data *scenario_lightmap_get_bsp_data(long bsp_index)
{
    if (!global_scenario || bsp_index < 0 || bsp_index >= global_scenario->structure_bsps.count)
        return 0;
    long handle = global_scenario->lightmap.index;
    const s_scenario_lightmap_bsp_data *bsp = scenario_lightmap_find_bsp(handle, bsp_index, 0);
    return bsp ? bsp : scenario_lightmap_find_bsp(handle, bsp_index, 1);
}
