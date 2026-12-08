#ifndef CACHE_RENDER_MODEL_REGION_TYPES_H
#define CACHE_RENDER_MODEL_REGION_TYPES_H

#include <stddef.h>
#include "tag_files/tag_types.h"

struct s_render_model_permutation;

struct s_render_model_region {
    long name;
    long permutation_count;
    TAG_POINTER(s_render_model_permutation) permutations;
    TAG_POINTER(void) permutations_definition;
};

// ODST (TagTool RenderModel.Region.Permutation, Halo3ODST 0x18): the instance mask grows from two words to four
// (128 instance placements). Halo 3 was 0x10; with that stride, every permutation past the first reads the wrong mesh
// (unhelmeted ODST heads, Marine heads).
struct s_render_model_permutation
{
    long name;
    short start_index;
    unsigned short count;
    unsigned long instance_mask[4];
};

static_assert(sizeof(s_render_model_region) == 0x10, "ODST 0x8235bf60: render model region stride 0x10 (lwz 0x10(r8) then +0x10 per region)");
static_assert(offsetof(s_render_model_region, permutations) == 8, "ODST 0x823d4e20: lwz 8(region) is the permutations address");
static_assert(sizeof(s_render_model_permutation) == 0x18,
    "ODST render model permutation stride 0x18 (H3 0x10): 0x8235c020/0x8235c02c (i*3)<<3 in geometry_in_cache, "
    "0x8214bdd8/0x8214bdec in main_render_predict_geometry_resources, 0x82404118/0x82404128 in "
    "predicted_resources_iterate_model_permutation, 0x822bd51c/0x822bd534 in muffin_create, 0x823d4e00/0x823d4e1c");
static_assert(offsetof(s_render_model_permutation, start_index) == 4, "ODST 0x8235c034: lhz 4(permutation)");
static_assert(offsetof(s_render_model_permutation, count) == 6, "TagTool RenderModel.Region.Permutation MeshCount");
static_assert(offsetof(s_render_model_permutation, instance_mask) == 8,
    "ODST 0x823d4e28..0x823d4e4c: lwz 8/0xc/0x10/0x14(permutation) OR'd into the four-word instance bitfield");
#endif // CACHE_RENDER_MODEL_REGION_TYPES_H
