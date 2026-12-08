#ifndef OBJECTS_OBJECT_PLACEMENT_GLOBALS_H
#define OBJECTS_OBJECT_PLACEMENT_GLOBALS_H

#include "cseries/cseries.h"
#include "objects/object_type_enums.h"

struct s_data_array;

// Retail 0x8229ab58 reserves 0x320 bytes. The bitset begins at +4.
struct s_object_placement_globals {
    unsigned long placed_structure_bsp_mask;
    c_static_flags_no_init<k_maximum_scenario_object_placements> suppressed;
};
static_assert(offsetof(s_object_placement_globals, suppressed) == 4 && sizeof(s_object_placement_globals) == 0x320,
    "ODST object placement globals");

extern "C" {
extern __declspec(thread) s_object_placement_globals *g_object_placement_globals_address;
extern __declspec(thread) s_data_array *g_object_activation_regions;
}

extern c_static_array<long, k_odst_object_type_count> g_scenario_object_offsets;

#endif // OBJECTS_OBJECT_PLACEMENT_GLOBALS_H
