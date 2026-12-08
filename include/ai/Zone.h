#ifndef AI_ZONE_H
#define AI_ZONE_H

#include <stddef.h>

#include "ai/ai_point3d.h"
#include "tag_files/tag_types.h"

// A reference to one area of one zone (ai\Zone.cpp; ZONE_AREA_REF_NONE lives there in the March 2007
// debug build). Copied and compared by value as one word.
#pragma pack(push, 2)
struct zone_area_ref
{
    union
    {
        struct { short zone_index; short area_index; };
        long value;
    };
};
#pragma pack(pop)

typedef char zone_area_ref_size[(sizeof(zone_area_ref) == 4) ? 1 : -1];

extern zone_area_ref ZONE_AREA_REF_NONE;

// ODST scenario zone area (TagTool Scenario.Zone.Area, 0xa8 bytes; Halo 3 0x6c). ODST moved the manual
// reference frame and BSP index ahead of the cluster bits and appended generated-point data
// (zone_get_area 0x820da3e0 strides 0xa8; area_get_available_firing_positions 0x824efa48 reads the BSP at +0x3e;
// ai_update_activation 0x824d4238 reads the cluster bits at +0x40).
struct area_definition
{
    char name[32];
    long flags;
    c_ai_point3d point;
    float radius;                              // squads: adoption and dynamic-area falloff
    short first_firing_position;
    short firing_position_count;
    short manual_reference_frame;
    short structure_bsp_index;
    unsigned long cluster_bits[8];             // ai_update_activation intersects these with the BSP PVS.
    s_tag_block flight_hints;
    s_tag_block points;                        // ODST: area generation points
    short generation_preset;
    short : 16;
    long generation_flags;
    float generation_parameters[10];
};

// ODST scenario zone (TagTool Scenario.Zone, 0x3c bytes; Halo 3 0x40). ODST dropped Halo 3's 32-bit flags
// and manual BSP index: flags are 16-bit (bit 0 giants zone) and bsp_flags is the mask of BSPs the zone's
// areas use (zone_get_area 0x820da3e0 strides 0x3c and reads areas at +0x30; ai_update_activation tests
// bsp_flags at +0x22 against the active BSP mask).
struct zone_definition
{
    char name[32];
    unsigned short flags;
    unsigned short bsp_flags;
    s_tag_block firing_positions;
    s_tag_block areas;
};

static_assert(offsetof(area_definition, flags) == 0x20, "area flags");
static_assert(offsetof(area_definition, point) == 0x24, "area point");
static_assert(offsetof(area_definition, radius) == 0x34, "area radius");
static_assert(offsetof(area_definition, first_firing_position) == 0x38, "area firing positions");
static_assert(offsetof(area_definition, manual_reference_frame) == 0x3c, "ODST area reference frame");
static_assert(offsetof(area_definition, structure_bsp_index) == 0x3e, "ODST area BSP (0x824efad8)");
static_assert(offsetof(area_definition, cluster_bits) == 0x40, "ODST area cluster bits (0x824d4518)");
static_assert(offsetof(area_definition, flight_hints) == 0x60, "area flight hints");
static_assert(offsetof(area_definition, points) == 0x6c, "ODST area points");
static_assert(sizeof(area_definition) == 0xa8, "ODST area stride (0x820da434)");
static_assert(offsetof(zone_definition, flags) == 0x20, "zone flags");
static_assert(offsetof(zone_definition, bsp_flags) == 0x22, "ODST zone BSP mask (0x824d4484)");
static_assert(offsetof(zone_definition, firing_positions) == 0x24, "ODST zone firing positions");
static_assert(offsetof(zone_definition, areas) == 0x30, "ODST zone areas (0x820da424)");
static_assert(sizeof(zone_definition) == 0x3c, "ODST zone stride (0x820da414)");

// Functions defined in src/ailibxbox/Zone.cpp that other units call.

area_definition *zone_get_area(short zone_index, short area_index);

#endif // AI_ZONE_H
