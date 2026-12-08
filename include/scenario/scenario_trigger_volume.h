#ifndef SCENARIO_SCENARIO_TRIGGER_VOLUME_H
#define SCENARIO_SCENARIO_TRIGGER_VOLUME_H

#include <stddef.h>
#include "math/real_math_types.h"
#include "tag_files/tag_types.h"

// scnr trigger_volumes element. ODST grew it from Halo 3's 0x44 bytes to 0x7c and added sector volumes:
// retail 0x820bae68 (scenario_trigger_volume_test_point) walks the block with a 0x7c stride, branches on the type
// at +0xc, reads extents at +0x34, the runtime triangle block at +0x50 and the sector bounds at +0x5c;
// 0x820bb0d8 (trigger_volume_get_matrix) reads forward/up/position at +0x10/+0x1c/+0x28 and 0x823e4060
// (scenario_trigger_volume_return_objects_by_type) reads the radius at +0x74.
enum e_scenario_trigger_volume_type
{
    _scenario_trigger_volume_type_bounding_box = 0,
    _scenario_trigger_volume_type_sector = 1,
};

// trigger_volumes[].runtime_triangles element (0x50): a vertical prism cut from the sector polygon. plane0/plane1
// are its bottom and top planes; the triangle's 2D vertices are in the volume's local (identity) space.
struct scenario_trigger_volume_runtime_triangle
{
    real_plane3d plane0;
    real_plane3d plane1;
    real_point2d vertex0;
    real_point2d vertex1;
    real_point2d vertex2;
    real_rectangle3d bounds;
};

struct scenario_trigger_volume
{
    long name;
    unsigned short object_slot;
    short runtime_node_index;
    long node_name;
    short type; // e_scenario_trigger_volume_type (ODST)
    short pad0e;
    real_vector3d forward;
    real_vector3d up;
    real_point3d position;
    real_point3d extents;
    float z_sink;                 // ODST: sector volumes only
    s_tag_block sector_points;     // ODST: 0x14-byte points
    s_tag_block runtime_triangles; // ODST: scenario_trigger_volume_runtime_triangle
    real_rectangle3d runtime_sector_bounds; // ODST: sector volumes only
    float radius;
    short kill_trigger_volume_index;
    short editor_folder_index;
};

static_assert(sizeof(scenario_trigger_volume_runtime_triangle) == 0x50, "ODST TriggerVolume.RuntimeTriangle is 0x50 bytes");
static_assert(offsetof(scenario_trigger_volume_runtime_triangle, vertex0) == 0x20, "runtime triangle vertices (0x820bae68)");
static_assert(sizeof(scenario_trigger_volume) == 0x7c, "ODST TriggerVolume is 0x7c bytes (0x820bae68 mulli 0x7c)");
static_assert(offsetof(scenario_trigger_volume, object_slot) == 0x4, "trigger volume object name");
static_assert(offsetof(scenario_trigger_volume, node_name) == 0x8, "trigger volume node name");
static_assert(offsetof(scenario_trigger_volume, type) == 0xc, "trigger volume type (0x820bae98)");
static_assert(offsetof(scenario_trigger_volume, forward) == 0x10, "trigger volume forward (0x820bb218)");
static_assert(offsetof(scenario_trigger_volume, up) == 0x1c, "trigger volume up (0x820bb214)");
static_assert(offsetof(scenario_trigger_volume, position) == 0x28, "trigger volume position (0x820bb21c)");
static_assert(offsetof(scenario_trigger_volume, extents) == 0x34, "trigger volume extents (0x820bb0a4)");
static_assert(offsetof(scenario_trigger_volume, runtime_triangles) == 0x50, "trigger volume runtime triangles (0x820baedc)");
static_assert(offsetof(scenario_trigger_volume, runtime_sector_bounds) == 0x5c, "trigger volume sector bounds (0x820baec4)");
static_assert(offsetof(scenario_trigger_volume, radius) == 0x74, "trigger volume radius (0x823e4114)");
static_assert(offsetof(scenario_trigger_volume, kill_trigger_volume_index) == 0x78, "trigger volume kill volume");

#endif // SCENARIO_SCENARIO_TRIGGER_VOLUME_H
