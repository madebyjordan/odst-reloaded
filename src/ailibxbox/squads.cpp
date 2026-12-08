// ailibxbox/squads.obj: from the records 0xa9858 0xa9a98 0xb4980 0xb57f0 0xcb800 0xcba08 0xcbdb0 0xcc120 0x11ab20 0x11ab80 0x302fc0 0x509868 0x54a078 0x54a0a8 0x54a2f0 0x54a408 0x54a6e8 0x54a780 0x54a8f8 0x54aa10 0x54aae8 0x54ac70 0x54ad28 0x54ada8 0x54ae80 0x54aff0 0x54b578 0x54bc78 0x54bd20 0x54bdd0 0x54c4e0 0x54c5d8 0x54c840 0x54ca40 0x54cf10 0x54d098 0x54d148 0x54d1c8 0x54d328 0x54d410 0x54d6a8 0x54d740 0x54d880 0x54d910 0x54da78 0x54dc60 0x54dcc0 0x54dd40 0x54e000 0x54e4f8 0x54e638 0x54e810 0x54e888 0x54e998 0x54ea08 0x54eaa8 0x54eac8 0x54eb68
// @address 0x11df684 squad_data
// @address 0x11df744 g_ai_squad_group_data
#include "ai/ai_tls_data.h"
// @flags /TP /O2 /Oc
#include "ai/squad_data.h"
#include "objects/object_header.h"
#include "ai/actor_type_flood_types.h"
#include "units/vehicle_datum.h"
#include "ai/swarms.h"
#include "ai/prop_datum.h"
#include "ai/prop_ref_datum.h"
#include "scenario/scenario_access.h"
#include "ai/actor_queries.h"
#include "ai/actor_moving_globals.h"
#include "ai/actor_firing_position_queries.h"
#include "ai/firing_position_definition.h"
#include "ai/firing_position_accessors.h"
#include "units/vehicle_definitions.h"
#include "math/real_math_functions.h"
#include "ai/ai_player_types.h"
#include "ai/ai_player_storage.h"
#include "math/real_constant_pool_access.h"
#include "memory/tls_data_arrays.h"
#include "memory/tls_globals.h"
#include "math/real_math_globals.h"
#include "objects/object_reference_types.h"
#include "objects/object_damage_flags.h"
#include "ai/firing_position_ref.h"
#include "ai/firing_position_ref_inline.h"
#include "ai/squads.h"
#include "ai/squad_patrol.h"
#include "ai/style_flags_odst.h"
#include "cache/cache_files.h"
#include "scenario/scenario.h"
#include "ai/squad_iterator_types.h"
#include "memory/data_types.h"
#include "tag_files/tag_types.h"
#include "math/matrix_math_types.h"
#include "math/real_math_types.h"
#include "math/real_math.h"
#include "math/point_math.h"
#include "game/game_types.h"
#include "objects/object_iterator.h"
#include "units/motor_enums.h"
#include "ai/actor_globals.h"
#include "ai/squad_types.h"
#include "ai/ai_point3d.h"
#include "ai/actor_datum.h"
#include "game/player_types.h"
#include "scenario/scenario_tag.h"
#include "game/game_globals_storage.h"
#include "ai/behavior_info.h"
#include "ai/pureform_types.h"
#include "cache/restricted_memory.h"
#include "cache/restricted_allocation_manager_inline.h"
#include "game/game_globals.h"
#include "game/odst_tls_globals.h"
#include "units/unit_seat_source.h"
#include "units/unit_definitions.h"
// @address 0x54ac70 ?emitter_index_get_runtime_object_index@@YAJF@Z
// @address 0xb57f0 ?squad_get_task@@YAPAUs_task@@PAUsquad_datum@@@Z
// @address 0xcb800 squad_get_leader
// @address 0x11ab80 ?squad_actor_iterator_next@@YAPAUactor_datum@@PAUsquad_actor_iterator@@@Z
// @address 0x54a078 __tls_set_g_squad_data_allocator
// @address 0xcc120 squad_test_area_type
// @address 0x302fc0 ?set_range@?$c_static_flags_no_init@$0CA@@@QAAXJ@Z
// @address 0x54d328 ?squad_consider_major_upgrade@@YA_NFM@Z
// @address 0x54c4e0 ?squad_group_test_activation@@YAXJ@Z
// @address 0x54c5d8 ?squad_group_update_status@@YAXJ@Z
// @address 0x54d6a8 ?squad_force_activate@@YA_NJ@Z
// @address 0x54cf10 major_upgrade_chance
// @address 0x54a0a8 ?squads_build_hierarchy@@YAXXZ
// @address 0x54bc78 ?squad_remove_vehicle@@YAXJJ@Z
// @address 0x54bd20 squad_vehicle_change_squad
// @address 0x54c840 ?squad_update_style@@YA_NJF@Z
// @address 0x54d098 ?squad_get_actor_character_definition_index@@YAXFFFPAJ@Z
// @address 0x54dc60 ?squadless_attach_actor@@YAXJ@Z
// @address 0x54dcc0 squadless_detach_actor
// @address 0x54e888 squad_group_squad_iterator_next
// @address 0x54e998 squad_ancestor_of_squad_group
#include "cseries/crt_xdk.h"
#include <math.h>
#include <stdlib.h>
// @address 0x54eb68 ?deallocate@?$t_restricted_allocation_manager@$00$0A@$0A@$1?__tls_set_g_squad_group_data_allocator@@YAXPAX@Z@@UAAXPAX@Z
#include <string.h>
#include "cseries/cseries_wrapped.h"
#include "memory/static_arrays.h"

#include "ai/actors.h"
#include "ai/actor_types.h"
#include "cache/restricted_memory_regions.h"
#include "game/game.h"
#include "motor/action_system.h"
#include "objects/objects.h"
#include "simulation/game_interface/simulation_game_action.h"
#include "units/units.h"
#include "ai/actor_dynamic_firing_position.h"
#include "ai/ai_script.h"
#include "ai/ai_vehicles.h"
#include "ai/cl_engine.h"
#include "ai/clump.h"
#include "ai/objectives.h"
#include "ai/squads.h"
#include "objects/widgets/leaf_system.h"
#include "ai/Zone.h"
#include "ai/character_definitions.h"
#include "memory/data.h"
#include "ai/ai_player.h"
#include "game/game_allegiance.h"
#include "math/real_math_types.h"
#include "ai/handle_array_types.h"
#include "ai/objective_types.h"
#include "ai/squad_array_types.h"
#include "hs/hs.h"
#include "scenario/scenario_light_types.h"

struct s_task;
struct actor_starting_location_definition;


#include "ai/objective_definitions.h"
#include "ai/objective_storage.h"

#include "ai/ai_globals_definition.h"

#include "ai/squad_definitions.h"
#include "ai/squad_formation_placement.h"
#include "ai/squad_group_datum.h"



#define squad_group_data g_ai_squad_group_data
#define DATUM_GET_ABSOLUTE(array, type, index) ((type *)((char *)(array)->data + ((index) & 0xffff) * sizeof(type)))

extern "C" {
#include "ai/squad_leader.h"
}
#include "ai/squad_hierarchy.h"
#include <float.h>
#include "ai/squad_area_iterator.h"
#include "ai/pureform_types.h"
#include "objects/object_placement.h"
#include "units/vehicle_datum.h"
#include "scenario/scenario_map_variant_types.h"
#include "ai/ai_reference_frame.h"
#include "cache/restricted_memory_layout.h"
#include "cache/restricted_memory_regions_inline.h"
#include "cseries/string_literal_pool.h"
#include "cache/restricted_memory_region_members.h"
#include "units/action_request.h"
#include "scenario/scenario_objects.h"
#include "ai/ai_player_tls.h"
#include "memory/datum_index.h"
#include "game/game_time_inline.h"
#include "ai/objective_access.h"
#include "cseries/long_sort.h"
#include "objects/object_header_access.h"
#include "objects/object_markers_inline.h"
#include "math/random_math_range.h"
#include "tag_files/tag_groups.h"

__declspec(thread) s_data_array *g_ai_squad_group_data;
__declspec(thread) s_data_array *squad_data;
// @address 0x115fc40 style_all
s_style_flags style_all;

const float k_real_max = FLT_MAX;


struct placement_properties { long flags; float low[4]; float normal[4]; float high[4]; };

struct squad_iterator { squad_datum *datum; s_data_iterator iterator; long index; };

struct s_squads_dirty_iterator { squad_datum *datum; s_data_iterator iterator; long index; };



struct s_squads_update_iterator { void *datum; s_data_iterator iterator; long index; };

// March 2007 calls this out of line from squad_update_style; it is static there with no map row.
inline void style_flags_inhibit_behaviors(s_style_flags *flags, short inhibit) {
    flags->set_all();
    for (short i = 0; i < k_behavior_count; ++i)
        if ((short)(global_behavior_info[i].inhibit_flags & inhibit)) flags->set(i, false);
}






/* area iterator view (records 0xcbdb0, 0x54e4f8) */


// @address 0x54a408 ?squad_new@@YAXPAUsquad_definition@@@Z

static __forceinline scenario *squads_rva_area_scenario_get(void)
{
    return (scenario *)global_scenario;
}
static __forceinline zone_definition *squads_rva_area_zone_get(short index)
{
    return &((zone_definition *)squads_rva_area_scenario_get()->zones.address)[(unsigned short)index];
}
static __forceinline squad_datum *squads_rva_area_squad_get(short index)
{
    return &((squad_datum *)squad_data->data)[(unsigned short)index];
}

struct s_task * squad_get_task(struct squad_datum * squad)
{
  if (::squad_valid_task((squad_datum *)(const squad_datum *)squad)) {
    return &((s_task *)((s_objective *)global_scenario->objectives.address)[(short)squad->objective].tasks.address)[(short)squad->task];
  }
  return 0;
}

long squad_get_leader(unsigned long reference_index)
{
    long result = -1;
    squad_datum *reference = &((squad_datum *)((s_data_array *)squad_data)->data)[datum_index_to_absolute_index(reference_index)];
    if (::squad_valid_task((squad_datum *)reference)) {
        short first = ((s_objective_record *)g_objectives_data->data)[(unsigned short)reference->objective].first_task;
        result = g_tasks_records[(short)(first + reference->task)].leader;
    }
    return result;
}

struct area_definition;
// 0xcba08 (dev ?squad_area_iterator_new@@YA_NPAUsquad_area_iterator@@FFF_NW4e_pureform@@@Z)
bool squad_area_iterator_new(squad_area_iterator *iterator, short squad_index, short flags, short area_type, bool enabled_only, e_pureform pureform)
{
    bool result = false;
    iterator->iterator_type = 0;
    iterator->next_index = NONE;
    iterator->zone_set = 0;
    iterator->firing_position = NONE;
    if (squad_index != NONE) {
        unsigned short squad_absolute_index = squad_index;
        squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_absolute_index);
        s_task *task;
        short follow_squad_index = ::squad_valid_task((squad_datum *)(const squad_datum *)squad) &&
                (task = (s_task *)::squad_get_task(squad))->follow_mode == 2
            ? task->follow_area_index
            : NONE;
        iterator->area_index = NONE;
        iterator->area_type = area_type;
        iterator->squad_index = squad_index;
        if (squad->flags & k_squad_dynamic_areas_flag) {
            signed char dynamic_area_count = ((squad_datum *)squad)->num_dynamic_areas;
            if (dynamic_area_count == 0) {
                result = true;
            } else if (dynamic_area_count > 0) {
                result = true;
                iterator->zone_index = NONE;
                iterator->next_index = 0;
                iterator->iterator_type = 1;
                iterator->type_flags = flags | (1 << _squad_dynamic_area_primary);
            }
        } else if (follow_squad_index != NONE) {
            result = squad_area_iterator_new(iterator, follow_squad_index, flags, area_type, enabled_only, pureform);
        } else if ((short)squad->objective != NONE) {
            if (::squad_valid_task((squad_datum *)(const squad_datum *)squad)) {
                scenario *scenario = global_scenario_get();
                s_objective *objective = &((s_objective *)scenario->objectives.address)[(short)squad->objective];
                iterator->zone_set = &((s_task *)objective->tasks.address)[(short)squad->task].areas;
            }
            if (iterator->zone_set != 0 && iterator->zone_set->count > 0) {
                bool test_type = (flags & 4) != 0 && (flags & 1) == 0;
                bool test_enabled = enabled_only;
                bool test_firing = pureform + 1 != 0;
                iterator->zone_index = NONE;
                iterator->next_index = 0;
                iterator->iterator_type = 2;
                iterator->enabled_only = enabled_only;
                iterator->type_flags = flags;
                if (test_type || test_enabled || test_firing) {
                    bool type_found = !test_type;
                    bool enabled_found = !test_enabled;
                    bool firing_found = !test_firing;
                    for (short i = 0; i < iterator->zone_set->count; i++) {
                        squads_area_zone_set_entry *entry = &((squads_area_zone_set_entry *)iterator->zone_set->address)[i];
                        area_definition *area = zone_get_area(entry->zone_index, entry->area_index);
                        if (area) {
                            if (squad_test_area_type(area_type, (area_definition *)area)) {
                                if (test_type && !type_found)
                                    type_found = entry->type - 2 == 0;
                                if (test_enabled && !enabled_found)
                                    enabled_found = entry->flags & 1;
                            }
                            if (!firing_found && (entry->firing_positions & (1 << pureform)) != 0) {
                                firing_found = true;
                                iterator->firing_position = pureform;
                            }
                        }
                        if (type_found && enabled_found && firing_found)
                            break;
                    }
                    if (test_type && !type_found)
                        iterator->type_flags = flags | 1;
                    if (test_enabled && !enabled_found)
                        iterator->enabled_only = false;
                }
                result = true;
            }
        } else {
            scenario *scenario = global_scenario_get();
            s_odst_squad_definition *definition = (s_odst_squad_definition *)tag_block_get_element_with_size(
                &scenario->squads, squad_absolute_index, sizeof(s_odst_squad_definition));
            long zone_index = (unsigned short)definition->zone_index;
            if (zone_index != 0xffff) {
                zone_definition *zone = (zone_definition *)tag_block_get_element_with_size(
                    &scenario->zones, datum_index_to_absolute_index(zone_index), sizeof(zone_definition));
                if (zone->areas.count > 0) {
                    iterator->zone_index = zone_index;
                    iterator->next_index = 0;
                    iterator->iterator_type = 3;
                    result = true;
                }
            }
        }
    }
    return result;
}

short squad_area_iterator_next(squad_area_iterator *iterator)
{
    short result = -1;
    if (iterator->next_index != -1) {
        if (iterator->iterator_type == 1) {
            squad_datum *squad = squads_rva_area_squad_get(iterator->squad_index);
            while (iterator->next_index != -1) {
                short zone_index = squad->dynamic_areas[iterator->next_index].zone_index;
                short area_index = squad->dynamic_areas[iterator->next_index].area_index;
                zone_definition *zone = squads_rva_area_zone_get(zone_index);
                bool usable = (iterator->type_flags & (1 << squad->dynamic_area_types[iterator->next_index])) != 0;
                if (area_index < 0 || area_index >= zone->areas.count) {
                    iterator->next_index = -1;
                    break;
                } else {
                    iterator->next_index++;
                    if (iterator->next_index >= squad->num_dynamic_areas)
                        iterator->next_index = -1;
                    if (iterator->area_type == 1) {
                        area_definition *area = &((area_definition *)zone->areas.address)[area_index];
                        usable = usable && ((unsigned long)area->flags & 1) != 0;
                    } else if (iterator->area_type == 2) {
                        area_definition *area = &((area_definition *)zone->areas.address)[area_index];
                        usable = usable && (((unsigned long)area->flags >> 3) & 1) != 0;
                    }
                }
                if (usable) {
                    iterator->zone_index = zone_index;
                    result = area_index;
                    break;
                }
            }
        } else if (iterator->iterator_type == 2) {
            while (iterator->next_index != -1) {
                squads_area_zone_set_entry *entry = 0;
                iterator->zone_set_index = iterator->next_index;
                iterator->next_index++;
                if (iterator->next_index >= iterator->zone_set->count)
                    iterator->next_index = -1;
                entry = &((squads_area_zone_set_entry *)iterator->zone_set->address)[iterator->zone_set_index];
                if (iterator->type_flags & (1 << entry->type)) {
                    short zone_index = entry->zone_index;
                    short area_index = entry->area_index;
                    area_definition *area = (area_definition *)zone_get_area(zone_index, area_index);
                    if (area && squad_test_area_type(iterator->area_type, (area_definition *)area) &&
                        (iterator->firing_position == -1 || (entry->firing_positions & (1 << iterator->firing_position))) &&
                        (!iterator->enabled_only || (entry->flags & 1))) {
                        iterator->zone_index = zone_index;
                        result = area_index;
                        break;
                    }
                }
            }
        } else {
            while (iterator->next_index != -1) {
                short area_index = iterator->next_index;
                zone_definition *zone = squads_rva_area_zone_get(iterator->zone_index);
                area_definition *area = &((area_definition *)zone->areas.address)[area_index];
                iterator->next_index++;
                if (iterator->next_index >= zone->areas.count)
                    iterator->next_index = -1;
                if (area && squad_test_area_type(iterator->area_type, (area_definition *)area)) {
                    result = area_index;
                    break;
                }
            }
        }
    }
    iterator->area_index = result;
    return result;
}


// 0xcc120
extern "C" bool squad_test_area_type(short area_type, area_definition *area)
{
    bool valid = false;
    if (area_type == 3 ||
        area_type == 1 && (area->flags & 1) ||
        area_type == 2 && (area->flags & 8) ||
        area_type == 0 && !(area->flags & 8) && !(area->flags & 1))
        valid = true;
    return valid;
}

static __forceinline void squad_actor_iterator_new_inline(squad_actor_iterator *iterator, long squad_index, bool active_only)
{
    if (ai_globals->enabled) {
        iterator->squad_index = squad_index;
        iterator->index = NONE;
        iterator->active_only = active_only;
        if (squad_index == NONE) {
            iterator->next_index = ai_globals->first_actor_index;
        } else {
            squad_datum *squad = &((squad_datum *)squad_data->data)[datum_index_to_absolute_index(squad_index)];
            iterator->next_index = squad->first_actor_index;
        }
    }
}

// 0x11ab20
void squad_actor_iterator_new(squad_actor_iterator *iterator, long squad_index, bool active_only)
{
    squad_actor_iterator_new_inline(iterator, squad_index, active_only);
}

struct actor_datum * squad_actor_iterator_next(struct squad_actor_iterator * iterator)
{
    actor_datum *result = 0;
    if (ai_globals->enabled) {
        while (iterator->next_index != -1) {
            result = (actor_datum *)(actor_data->data + (datum_index_to_absolute_index(iterator->next_index)) * sizeof(actor_datum));
            iterator->index = iterator->next_index;
            iterator->next_index = result->next_squad_actor_index;
            if (!iterator->active_only || result->active)
                break;
            iterator->index = -1;
            result = 0;
        }
    }
    return result;
}

// 0x302fc0 (dev ?set_range@?$c_static_flags_no_init@$0CA@@@QAAXJ@Z)
template <long k_bit_count> void c_static_flags_no_init<k_bit_count>::set_range(long count)
{
    if (count != 0) {
        long last = ((count + 31) >> 5) - 1;
        if (last != 0)
            XMemSet(m_storage, -1, last * sizeof(unsigned long));
        m_storage[last] |= (unsigned long)((1i64 << (count - last * 32)) - 1);
    }
}
template void c_static_flags_no_init<32>::set_range(long count);

void __tls_set_g_squad_data_allocator(void *object)
{
    data_set_new_base_address((s_data_array **)&squad_data, (s_data_array *)object);
}

void squads_build_hierarchy(void)
{
    scenario *scenario = global_scenario_get();
    for (short i = 0; i < scenario->squad_groups.count; ++i) {
        squad_group_datum *group = datum_get<squad_group_datum>(g_ai_squad_group_data, (unsigned short)i);
        group->next_sibling_index = -1;
        group->first_squad_index = -1;
        group->first_child_index = -1;
        group->parent_index = ((squads_group_definition *)scenario->squad_groups.address)[(unsigned short)i].parent_index;
    }
    for (short i = 0; i < scenario->squads.count; ++i) {
        // match: 0x54a0a8: datum_get<squad_datum> here schedules the squad_data->data load before the mulli 176, swapping r8/r11 in the second loop.
        squad_datum *squad = &((squad_datum *)squad_data->data)[datum_index_to_absolute_index((unsigned short)i)];
        squad->next_squad_index = -1;
        squad->parent_index = ((s_odst_squad_definition *)scenario->squads.address)[(unsigned short)i].parent_index;
    }
    for (short i = 0; i < scenario->squad_groups.count; ++i) {
        squad_group_datum *group = datum_get<squad_group_datum>(g_ai_squad_group_data, (unsigned short)i);
        if (group->parent_index != -1) {
            squad_group_datum *parent = datum_get<squad_group_datum>(g_ai_squad_group_data, group->parent_index);
            long child_index = parent->next_sibling_index;
            if (child_index == -1) parent->next_sibling_index = i;
            else {
                squad_group_datum *child;
                do {
                    child = datum_get<squad_group_datum>(g_ai_squad_group_data, child_index);
                    child_index = child->first_child_index;
                } while (child_index != -1);
                child->first_child_index = i;
            }
        }
    }
    for (short i = 0; i < scenario->squads.count; ++i) {
        long child_index_to_add = i;
        squad_datum *squad = datum_get<squad_datum>(squad_data, (unsigned short)i);
        if (squad->parent_index != -1) {
            squad_group_datum *parent = datum_get<squad_group_datum>(g_ai_squad_group_data, squad->parent_index);
            long child_index = parent->first_squad_index;
            if (child_index == -1) parent->first_squad_index = child_index_to_add;
            else {
                squad_datum *child;
                do {
                    child = datum_get<squad_datum>(squad_data, child_index);
                    child_index = child->next_squad_index;
                } while (child_index != -1);
                child->next_squad_index = (short)child_index_to_add;
            }
        }
    }
}

static __forceinline void squads_initialize_group_new(squads_group_definition *definition)
{
    long absolute_index = datum_new((s_data_array *)g_ai_squad_group_data) & 0xffff;
    squad_group_datum *group = DATUM_GET_ABSOLUTE(g_ai_squad_group_data, squad_group_datum, absolute_index);
    group->next_sibling_index = -1;
    group->first_squad_index = -1;
    group->first_child_index = -1;
    group->initial_strength = -1;
    group->active_count = 0;
    group->alerted = false;
    group->previous_strength = -1;
    group->reserved_count = -1;
    group->status = 0;
    group->placed = 0;
    group->parent_index = definition->parent_index;
    group->first_child_index = -1;
}


static __forceinline short squad_new_actor_type_default_team(short actor_type)
{
    return g_actor_type_default_team[actor_type];
}

void squad_new(s_odst_squad_definition *definition)
{
    long squad_index = datum_new((s_data_array *)squad_data) & 0xffff;
    squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_index);
    squad->flags = 0;
    squad->flags = (definition->flags >> 1) & 1;
    if ((long)definition->flags & 4)
        squad->flags |= 2;
    else
        squad->flags &= ~2;
    squad->first_actor_index = -1;
    squad->inactive_ticks = 0;
    squad->status_level = 0;
    squad->count = 0;
    squad->temporary = 0;
    squad->highest_rank = 0;
    float initial_count = 0.0f;
    squad->active_count = initial_count;
    squad->original_count = initial_count;
    squad->first_vehicle_index = -1;
    squad->last_activation_time = -1;
    squad->follow_object_index = -1;
    squad->last_dynamic_area_update_time = NONE;
    squad->objective = -1;
    squad->task = -1;
    squad->next_index = -1;
    squad->last_task_change_time = -1;
    squad->objective2_index = -1;
    squad->task2_index = -1;
    squad->parent_index = definition->parent_index;
    squad->next_squad_index = -1;
    squad->style.set_all();
    squad->style_index = -1;
    signed char team = (signed char)definition->team;
    squad->team = team;
    if (team == 0) {
        scenario *scenario_data = global_scenario;
        for (long i = 0; i < definition->designer_fireteams.count() && squad->team == 0; ++i) {
            const s_odst_designer_fireteam &fireteam = definition->designer_fireteams[i];
            for (long j = 0; j < fireteam.characters.count() && squad->team == 0; ++j) {
                short character_index = fireteam.characters[j].palette_index;
                if (character_index < 0 || character_index >= scenario_data->characters.count)
                    continue;
                s_tag_reference *reference = &((s_tag_reference *)scenario_data->characters.address)[character_index];
                long character_tag = reference->index;
                if (character_tag == -1)
                    continue;
                character_definition *character = (character_definition *)tag_get('char', character_tag);
                long unit_index = character->unit.index;
                if (unit_index == -1)
                    unit_index = character->creature.index;
                if (unit_index != -1)
                    squad->team = (unsigned char)((unit_definition *)tag_get('unit', unit_index))->default_team;
                if (squad->team == 0) {
                    character_general_properties *properties = (character_general_properties *)character_definition_general_properties_get(reference->index);
                    if (properties != 0) {
                        short actor_type = properties->type;
                        if (actor_type >= 0 && actor_type < 25)
                            squad->team = (unsigned char)squad_new_actor_type_default_team(actor_type);
                    }
                }
            }
        }
    }
}

void squads_initialize_for_new_map(void)
{
    scenario *scenario_data = global_scenario_get();
    data_make_valid((s_data_array *)squad_data);
    data_make_valid((s_data_array *)g_ai_squad_group_data);
    for (short index = 0; index < scenario_data->squads.count; index++) {
        s_odst_squad_definition *definition = (s_odst_squad_definition *)tag_block_get_element_with_size(
            &scenario_data->squads, index, sizeof(s_odst_squad_definition));
        squad_new(definition);
    }
    for (short index = 0; index < scenario_data->squad_groups.count; index++) {
        squads_group_definition *definition = (squads_group_definition *)tag_block_get_element_with_size(
            &scenario_data->squad_groups, index, sizeof(squads_group_definition));
        squads_initialize_group_new(definition);
    }
    squads_build_hierarchy();
}



// @address 0x54a6e8 ?starting_location_new@@YAXPAUactor_starting_location_definition@@@Z
void starting_location_new(struct actor_starting_location_definition * starting_location)
{
    memset(starting_location, 0, sizeof(*starting_location));
    starting_location->position.set(global_origin3d);
    starting_location->character = NONE;
    starting_location->primary_weapon = NONE;
    starting_location->secondary_weapon = NONE;
    starting_location->equipment_palette_index = NONE;
    starting_location->vehicle_type = NONE;
    starting_location->grenade_type = NONE;
    starting_location->emitter_palette_index = NONE;
    starting_location->giant_index = NONE;
    starting_location->biped_index = NONE;
    starting_location->script_index = NONE;
    starting_location->activity_patrol_source = _activity_patrol_source_none;
    starting_location->activity_variant_index = NONE;
    starting_location->activity_variant = NONE;
}

// @address 0x54a780 ?squad_placement_find_seat@@YAFJFPAJPAF@Z
short squad_placement_find_seat(long unit_index, short seat_type, long *selected_unit_index, short *occupied_seat_count)
{
    short seat_count = 0;
    short result = -1;
    unit_seat_source seats[64];
    unit_get_all_seats_internal(unit_index, seats, &seat_count, 64, 0);
    short count = seat_count;
    if (count > 0) {
        short i = 0;
        for (;;) {
            unit_seat_source *seat = &seats[i];
            long seat_unit_index = seat->unit_index;
            short seat_index = seat->seat_index;
            if (unit_seat_get_occupant(seat_unit_index, seat_index) != -1) {
                if (occupied_seat_count)
                    ++*occupied_seat_count;
            } else if (result == -1) {
                bool usable = false;
                short type = (short)seat->definition->type;
                if (type != 0) {
                    switch (seat_type) {
                    case 0:
                        if (type != 3 && type != 4) usable = true;
                        break;
                    case 1:
                        if (type == 1) usable = true;
                        break;
                    case 2:
                        if (type == 2) usable = true;
                        break;
                    case 3:
                        if (type == 5) usable = true;
                        break;
                    case 4:
                        if (type == 3) usable = true;
                        break;
                    case 5:
                        if (type == 4) usable = true;
                        break;
                    case 6:
                    case 7:
                        ASSERT(false);
                        break;
                    default:
                        break;
                    }
                }
                if (usable) {
                    result = seat_index;
                    if (selected_unit_index)
                        *selected_unit_index = seat_unit_index;
                    if (!occupied_seat_count)
                        break;
                }
            }
            i = (short)(i + 1);
            if (i >= count)
                break;
        }
    }
    return result;
}



static __forceinline s_scenario_object *squads_identifier_find_scenario_object(const c_object_identifier *identifier, long *scenario_object_index)
{
    return identifier->find_scenario_object_from_scenario(global_scenario_get(), scenario_object_index);
}
// @address 0x54a8f8 ?squad_placement_find_vehicle@@YAJFFJPAF@Z
long squad_placement_find_vehicle(short vehicle_type, short seat_type, long first_vehicle, short * vehicle_seat_index)
{
    long result = -1;
    long vehicle_index = first_vehicle;
    scenario *scenario_data = global_scenario_get();
    long best_vehicle_index = -1;
    short best_preference = 32767;
    short best_seat_index;
    if (seat_type != 3 && seat_type != 6 && first_vehicle != -1) {
        const scenario_object_palette_entry *vehicle_type_definition = (const scenario_object_palette_entry *)tag_block_get_element_with_size(
            &scenario_data->vehicle_palette, vehicle_type, sizeof(scenario_object_palette_entry));
        while (vehicle_index != -1) {
            vehicle_datum *vehicle = ((vehicle_datum *)object_get_and_verify_type(vehicle_index, 2));
            if (vehicle_type_definition->object.index == vehicle->object.definition_index) {
                short preference = 0;
                long selected_vehicle = -1;
                short seat_index = ::squad_placement_find_seat(vehicle_index, seat_type, (long *)(&selected_vehicle), (short *)(&preference));
                if (seat_index != -1 && preference < best_preference) {
                    best_preference = preference;
                    best_vehicle_index = selected_vehicle;
                    best_seat_index = seat_index;
                    if (preference == 0) break;
                }
            }
            vehicle_index = vehicle->vehicle.next_vehicle_index;
        }
        if (best_vehicle_index != -1) {
            result = best_vehicle_index;
            *vehicle_seat_index = best_seat_index;
        }
    }
    return result;
}

namespace {
}

// @address 0x54aa10 ?ai_handle_squad_group_placement@@YAXJPAV?$c_static_flags@$0KA@@@@Z
void ai_handle_squad_group_placement(long group_index, c_static_flags<160> *flags)
{
    squad_group_datum *group = DATUM_GET_ABSOLUTE(squad_group_data, squad_group_datum, datum_index_to_absolute_index(group_index));
    if (group->placed)
        return;
    if (flags->test(group_index))
        return;
    squads_group_definition *definition = (squads_group_definition *)tag_block_get_element_with_size(
        &(global_scenario_get())->squad_groups, datum_index_to_absolute_index(group_index), sizeof(squads_group_definition));
    long parent_index = (short)definition->parent_index;
    group->placed = true;
    if (parent_index != -1) {
        squad_group_datum *parent = DATUM_GET_ABSOLUTE(squad_group_data, squad_group_datum, (unsigned short)parent_index);
        if (!parent->placed)
            ai_handle_squad_group_placement(parent_index, flags);
    }
    flags->set(group_index, true);
}
void ai_handle_squad_placement(long squad_index)
{
    squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_index);
    s_odst_squad_definition *definition = (s_odst_squad_definition *)tag_block_get_element_with_size(
        &(global_scenario_get())->squads, datum_index_to_absolute_index(squad_index), sizeof(s_odst_squad_definition));
    scenario *scenario_data = global_scenario_get();
    if (!(squad->flags & 4)) {
        c_static_flags<160> flags;
        flags.clear();
        squad->flags |= 4;
        if (definition->parent_index != -1) {
            squad_group_datum *group = DATUM_GET_ABSOLUTE(g_ai_squad_group_data, squad_group_datum, (unsigned short)definition->parent_index);
            if (!group->placed) ai_handle_squad_group_placement(definition->parent_index, &flags);
        }
        if (definition->objective >= 0 && definition->objective < scenario_data->objectives.count) {
            short task_index = -1;
            s_objective *objective = (s_objective *)tag_block_get_element_with_size(
                &scenario_data->objectives, definition->objective, sizeof(s_objective));
            if (definition->task >= 0 && definition->task < objective->tasks.count)
                task_index = definition->task;
            ::squad_set_objective(squad_index, definition->objective, task_index, false);
        } else {
            short group_index = definition->parent_index;
            while (group_index != -1) {
                squads_group_definition *group_definition = (squads_group_definition *)tag_block_get_element_with_size(
                    &scenario_data->squad_groups, (unsigned short)group_index, sizeof(squads_group_definition));
                if (group_definition->objective >= 0 && group_definition->objective < scenario_data->objectives.count) {
                    short task_index = -1;
                    ::squad_set_objective(squad_index, group_definition->objective, task_index, false);
                    break;
                }
                group_index = group_definition->parent_index;
            }
        }
    }
    ::squad_update_status(squad_index);
    ai_update_activation();
    clumps_update_state();
}


long emitter_index_get_runtime_object_index(short emitter_index)
{
    long result = NONE;
    c_object_iterator<vehicle_datum> iterator;
    iterator.begin(1UL << 1, 0);
    while (iterator.next()) {
        vehicle_datum *vehicle = iterator.get_datum();
        long scenario_object_index;
        if (squads_identifier_find_scenario_object(&vehicle->object.object_identifier, &scenario_object_index) && scenario_object_index == emitter_index) {
            result = iterator.get_index();
            break;
        }
    }
    return result;
}

// @address 0x54ad28 ?emitter_is_usable@@YA_NJ@Z
bool emitter_is_usable(long emitter_object_index)
{
    bool result = true;
    object_datum *object = object_get(emitter_object_index);
    if (object->m_damage_flags.test(_object_damage_body_depleted_bit))
        result = false;
    else if (action_executing(emitter_object_index, _action_emit_ai))
        result = false;
    return result;
}

static bool squad_point_is_usable(const s_odst_spawn_point &point)
{
    if (point.emitter != -1) {
        long object_index = emitter_index_get_runtime_object_index(point.emitter);
        return object_index != -1 && emitter_is_usable(object_index);
    }
    if (point.biped == -1)
        return true;
    if (point.biped < 0 || point.biped >= global_scenario->bipeds.count)
        return false;
    long object_index = ((s_scenario_biped *)global_scenario->bipeds.address)
        [point.biped].object_identifier.find_object_index();
    if (object_index == -1)
        return false;
    return ((unit_datum *)object_get_and_verify_type(object_index, 1))->unit.actor == -1;
}

void squad_remove_vehicle(long squad_index, long datum_index)
{
  vehicle_datum *element;
  bool found;
  long *link;

  found = false;
  link = &((squad_datum *)squad_data->data)[datum_index_to_absolute_index(squad_index)].first_vehicle_index;
  if (*link != -1) {
    do {
      element = (vehicle_datum *)((s_object_header *)object_header_data->data)[datum_index_to_absolute_index(*link)].datum;
      if (*link == datum_index) {
        found = true;
        *link = element->vehicle.next_vehicle_index;
        break;
      }
      link = &element->vehicle.next_vehicle_index;
    } while (*link != -1);
  }
  if (found) {
    ((vehicle_datum *)((s_object_header *)object_header_data->data)[datum_index_to_absolute_index(datum_index)].datum)->vehicle.squad_index = -1;
  }
}

extern "C" void squad_vehicle_change_squad(unsigned int datum_index, int owner_index)
{
  vehicle_datum *datum;
  squad_datum *owner;

  datum = (vehicle_datum *)((s_object_header *)object_header_data->data)[datum_index_to_absolute_index(datum_index)].datum;
  if (datum->vehicle.squad_index != -1) {
    ::squad_remove_vehicle(datum->vehicle.squad_index, datum_index);
  }
  if (owner_index != -1) {
    owner = &((squad_datum *)squad_data->data)[datum_index_to_absolute_index(owner_index)];
    ((vehicle_datum *)((s_object_header *)object_header_data->data)
        [datum_index_to_absolute_index(datum_index)].datum)->vehicle.next_vehicle_index = owner->first_vehicle_index;
    owner->first_vehicle_index = datum_index;
    if ((owner_index & ~0xffff) == 0) {
      datum->vehicle.squad_index = (unsigned int)(unsigned short)owner->header << 16 | owner_index;
    }
    else {
      datum->vehicle.squad_index = owner_index;
    }
  }
}

// 0x54c4e0 (dev ?squad_group_test_activation@@YAXJ@Z)
static __forceinline void squads_group_activate(long squad_group_index)
{
    squad_group_datum *group = DATUM_GET_ABSOLUTE(squad_group_data, squad_group_datum, squad_group_index);
    group->active = true;
}
void squad_group_test_activation(long squad_group_index)
{
    squad_group_datum *group = DATUM_GET_ABSOLUTE(squad_group_data, squad_group_datum, squad_group_index);
    bool activate = false;
    for (long child_index = group->next_sibling_index; child_index != NONE; ) {
        squad_group_test_activation(child_index);
        squad_group_datum *child = DATUM_GET_ABSOLUTE(squad_group_data, squad_group_datum, child_index);
        activate |= child->active;
        child_index = child->first_child_index;
    }
    for (long squad_index = group->first_squad_index; squad_index != NONE; ) {
        squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_index);
        activate |= (squad->flags & 0x80) != 0;
        squad_index = squad->next_squad_index;
    }
    if (activate && !group->active)
        squads_group_activate(squad_group_index);
}

// 0x54c5d8 (dev ?squad_group_update_status@@YAXJ@Z)
void squad_group_update_status(long squad_group_index)
{
    squad_group_datum *group = DATUM_GET_ABSOLUTE(squad_group_data, squad_group_datum, squad_group_index);
    bool alerted = false;
    short strength = 0;
    short reserved_count = 0;
    group->status = 0;
    group->active_count = 0;
    float weighted_status = 0.0f;
    for (long child_index = group->next_sibling_index; child_index != NONE; ) {
        squad_group_update_status(child_index);
        squad_group_datum *child = DATUM_GET_ABSOLUTE(squad_group_data, squad_group_datum, child_index);
        strength += child->strength;
        reserved_count += child->reserved_count;
        alerted |= child->alerted;
        if (child->status > group->status) group->status = child->status;
        group->active_count += child->active_count;
        if (child->active_count > 0) weighted_status += child->weighted_status * (float)child->active_count;
        child_index = child->first_child_index;
    }
    for (long squad_index = group->first_squad_index; squad_index != NONE; ) {
        squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_index);
        strength += squad->strength;
        reserved_count += squad->reserved_count;
        alerted |= (squad->flags & 32) != 0;
        group->active_count += squad->active_count;
        if (squad->active_count > 0.0f) weighted_status += squad->status * squad->active_count;
        if (squad->status_level > group->status) group->status = squad->status_level;
        squad_index = squad->next_squad_index;
    }
    if (group->active_count > 0) group->weighted_status = weighted_status / (float)group->active_count;
    else group->weighted_status = 0.0f;
    if ((group->reserved_count == -1 || group->reserved_count == 0) && reserved_count > 0) {
        if (group->strength == 65535) group->previous_strength = strength;
        else group->previous_strength = group->strength;
    }
    group->strength = strength;
    group->reserved_count = reserved_count;
    group->alerted = alerted;
}

bool squad_update_style(long squad_index, short style_global_index)
{
    squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_index);
    s_game_globals *game_globals = ((s_game_globals *)global_game_globals);
    bool result = false;
    if (game_globals_get_ai_globals(game_globals)) {
        long style_index = game_globals_get_style_index(game_globals, style_global_index);
        if (style_index != -1) {
            style_definition *style = (style_definition *)tag_get('styl', style_index);
            if (style) {
                squad->style = style_flags_from_odst_tag(&style->style);   // styl bits are in ODST behavior order
                squad->style_index = style_index;
                result = true;
            }
        }
        if (!result) {
            squad->style.set_all();
            squad->style_index = -1;
            result = true;
        }
    }
    if (!result) {
        squad->style.set_all();
        squad->style_index = -1;
    }
    s_task *task = ::squad_get_task(squad);
    if (task) {
        s_style_flags flags;
        style_flags_inhibit_behaviors(&flags, task->vehicle_inhibit_flags);
        squad->style.intersect(&flags);
    }
    return result;
}

// 0x54cf10 (dev ?major_upgrade_chance@@YAXJFPA_N0PAM@Z)
static __forceinline placement_properties *squads_character_placement_properties_get(long character_index)
{
    placement_properties *result = 0;
    long index = character_index;
    while (index != NONE) {
        character_definition *definition = (character_definition *)tag_get('char', index);
        if (definition->placement_properties.count > 0) {
            result = (placement_properties *)definition->placement_properties.address;
            break;
        }
        index = definition->parent_character.index;
    }
    return result;
}
static __forceinline unsigned long squads_game_skull_flags()
{
    unsigned long flags;
    if (game_globals->options.game_mode == 1) flags = game_globals->options.active_skulls;
    else flags = 0;
    return flags;
}
extern "C" void major_upgrade_chance(
    // match: 0x54cf10: without __restrict the *is_random/*force_major stb stores and *random_chance stfs reorder (extra stb, moved stfs)
    long character_index, short type, bool *__restrict force_major, bool *__restrict is_random, float *__restrict random_chance)
{
    placement_properties *properties = squads_character_placement_properties_get(character_index);
    if (properties) {
        short difficulty = game_globals->options.game_mode == 1 ? game_globals->options.campaign_difficulty : 1;
        switch (type) {
        case 3:
            *is_random = false;
            *force_major = false;
            break;
        case 4:
            if (properties->high[difficulty] > 0.0f) {
                *is_random = false;
                *force_major = true;
            } else {
                *is_random = true;
                *random_chance = 0.0f;
            }
            break;
        case 1:
            *is_random = true;
            *random_chance = properties->low[difficulty];
            break;
        case 2:
            *is_random = true;
            *random_chance = properties->high[difficulty];
            break;
        default:
            *is_random = true;
            *random_chance = properties->normal[difficulty];
            break;
        }
    } else {
        *is_random = false;
        *force_major = false;
    }
    bool skull_active = ((squads_game_skull_flags() >> 6) & 1) != 0;
    if (skull_active) {
        *is_random = false;
        *force_major = true;
    }
}

static long squad_character_tag(short palette_index)
{
    if (palette_index < 0 || palette_index >= global_scenario->characters.count)
        return -1;
    return ((const s_tag_reference *)global_scenario->characters.address)[palette_index].index;
}

void squad_get_actor_character_definition_index(short squad_index, short team_index, short point_index, long *out)
{
    *out = -1;
    if (squad_index < 0 || squad_index >= global_scenario->squads.count)
        return;
    const s_odst_squad_definition &squad = ((const s_odst_squad_definition *)global_scenario->squads.address)[squad_index];
    if (point_index >= 0 && point_index < squad.spawn_points.count())
        *out = squad_character_tag(squad.spawn_points[point_index].character);
    if (*out == -1 && team_index >= 0 && team_index < squad.designer_fireteams.count()) {
        const s_odst_designer_fireteam &team = squad.designer_fireteams[team_index];
        if (team.characters.count() == 1)
            *out = squad_character_tag(team.characters[0].palette_index);
    }
}

void squad_set_actor_starting_location(long actor_index, short squad_index, short team_index, short point_index)
{
    actor_datum *actor = DATUM_GET_ABSOLUTE(actor_data, actor_datum, actor_index);
    actor->starting_formation_index = -1;
    actor->cell_index = team_index;
    actor->starting_location_index = point_index;
    if (actor->unit_index != -1)
        simulation_action_object_update(actor->unit_index, 0x4000);
}

// 0x54d328 (dev ?squad_consider_major_upgrade@@YA_NFM@Z)
bool squad_consider_major_upgrade(short squad_index, float chance)
{
    squad_datum *squad = &((squad_datum *)squad_data->data)[(unsigned short)squad_index];
    float global_error = -ai_globals->major_upgrade_bias / 3.0f;
    float squad_error = -squad->upgrade_bias / 1.0f;
    float error = fabs(global_error) > fabs(squad_error) ? global_error : squad_error;
    float random = _real_random_range(tls_random_seed(), 0.0f, 1.0f);
    bool upgrade = random < chance + error;
    float delta = (float)upgrade - chance;
    squad->upgrade_bias += delta;
    ai_globals->major_upgrade_bias += delta;
    return upgrade;
}
static __forceinline short squads_fire_team_random_range(short minimum, short maximum)
{
    unsigned long *seed = TLS_RANDOM_SEED;
    *seed = 1664525UL * (*seed) + 1013904223UL;
    short result = (short)(((*seed >> 16) * (maximum - minimum)) >> 16);
    return minimum + result;
}
// 0x54d6a8 (dev ?squad_force_activate@@YA_NJ@Z)
bool squad_force_activate(long squad_index)
{
    squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_index);
    squad->activation_ticks = (short)game_seconds_to_ticks_round(5.0f);
    squad->flags &= ~0x80;
    return squad_activate(squad_index);
}
bool squad_activate(long squad_index)
{
 squad_datum *squad=DATUM_GET_ABSOLUTE(squad_data,squad_datum,squad_index);
 if(!(squad->flags&0x80))
 {
  bool any_active=false;
  squad->flags|=0x80;
  squad_actor_iterator iterator;
  squad_actor_iterator_new(&iterator,squad_index,false);
  actor_datum *actor=::squad_actor_iterator_next(&iterator);
  while(actor)
  {
   any_active|=(actor->active||actor_set_active(iterator.index,true));
   actor=::squad_actor_iterator_next(&iterator);
  }
  if(any_active)
   squad->last_activation_time=game_time_globals->time;
  else
   squad->flags&=~0x80;
  unsigned short objective_index=squad->objective;
  short objective=(short)objective_index;
  if(objective>=0 && objective<((scenario *)global_scenario_get())->objectives.count)
   ((s_objective_record *)g_objectives_data->data)[objective_index].changed=1;
 }
 return (squad->flags&0x80)!=0;
}

// 0x54d880 (dev ?squad_deactivate@@YAXJ@Z)
void squad_deactivate(long squad_index)
{
    squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_index);
    squad->flags &= ~0x80;
    squad_actor_iterator iterator;
    squad_actor_iterator_new(&iterator, squad_index, true);
    actor_datum *actor = ::squad_actor_iterator_next(&iterator);
    while (actor) {
        if (actor->active)
            actor_set_active(iterator.index, false);
        actor = ::squad_actor_iterator_next(&iterator);
    }
}

// @address 0x54d910 ?squad_attach_actor@@YAXJF_N@Z
void squad_attach_actor(long actor_index, short squad_index, bool preserve_team)
{
    if (ai_globals->enabled) {
        actor_datum *actor = &((actor_datum *)actor_data->data)[datum_index_to_absolute_index(actor_index)];
        squad_datum *squad = &((squad_datum *)squad_data->data)[datum_index_to_absolute_index(squad_index)];
        if (actor->active && !(squad->flags & 0x80))
            squad_activate(squad_index);
        actor->next_squad_actor_index = squad->first_actor_index;
        squad->first_actor_index = actor_index;
        actor->squad_index = squad_index;
        actor_set_active(actor_index, (_rotl(squad->flags, 25) & 1) != 0);
        unsigned char team = squad->team;
        if (actor->team != (signed char)team && !preserve_team)
            actor_set_team(actor_index, (signed char)team);
        if (actor->unit_index != -1)
            squad->active_count = actor->weight + squad->active_count;
        squad->original_count = squad->original_count + real_constant_pool_one();
        squad->flags |= 0x100;
        short rank = ::actor_get_rank(actor_index);
        if (squad->highest_rank < rank)
            squad->highest_rank = rank;
        if (::squad_valid_task((squad_datum *)(const squad_datum *)squad))
            objective_update_leadership(squad->objective, squad->task, 0, actor_index);
    }
}
// @address 0x54da78 ?squad_detach_actor@@YAXJ_N@Z
void squad_detach_actor(long actor_index, bool died)
{
    if (ai_globals->enabled) {
        actor_datum *actor = &((actor_datum *)actor_data->data)[datum_index_to_absolute_index(actor_index)];
        long squad_index = actor->squad_index;
        if (squad_index != -1) {
            squad_datum *squad = &((squad_datum *)squad_data->data)[datum_index_to_absolute_index(squad_index)];
            short rank = ::actor_get_rank(actor_index);
            long *actor_index_reference = &squad->first_actor_index;
            long link_index = *actor_index_reference;
            while (link_index != actor_index) {
                actor_index_reference = &((actor_datum *)actor_data->data)[datum_index_to_absolute_index(link_index)].next_squad_actor_index;
                link_index = *actor_index_reference;
            }
            *actor_index_reference = actor->next_squad_actor_index;
            if (squad->first_actor_index == -1)
                squad_patrol_on_squad_emptied(squad_index);
            if (!died) {
                if (actor->unit_index != -1 && actor->weight > real_constant_pool_zero())
                    squad->active_count -= actor->weight;
                squad->original_count -= real_constant_pool_one();
            }
            if (::squad_valid_task((squad_datum *)(const squad_datum *)squad))
                objective_update_leadership(squad->objective, squad->task, (died != 0) + 1, actor_index);
            actor->next_squad_actor_index = -1;
            actor->squad_index = -1;
            squad->flags |= 0x100;
            if (rank >= squad->highest_rank) {
                short refresh_index = (short)squad_index;
                squad_datum *refresh_squad = &((squad_datum *)squad_data->data)[(unsigned short)refresh_index];
                refresh_squad->highest_rank = 0;
                squad_actor_iterator iterator;
                squad_actor_iterator_new(&iterator, refresh_index, true);
                while (::squad_actor_iterator_next(&iterator)) {
                    short actor_rank = 0;
                    actor_datum *iterator_actor = &((actor_datum *)actor_data->data)[(unsigned short)iterator.index];
                    character_general_properties *properties = character_definition_general_properties_get(iterator_actor->character_index);
                    if (properties)
                        actor_rank = properties->rank;
                    if (actor_rank > refresh_squad->highest_rank)
                        refresh_squad->highest_rank = actor_rank;
                }
            }
        }
    }
}
void squadless_attach_actor(long actor_index)
{
  if (ai_globals->enabled) {
    actor_datum *actor = &((actor_datum *)actor_data->data)[datum_index_to_absolute_index(actor_index)];
    actor->next_squad_actor_index = ai_globals->first_actor_index;
    ai_globals->first_actor_index = actor_index;
    actor->squadless = true;
    actor->attach_time = game_time_globals->time;
    actor_flush_position_indices(actor_index, false);
  }
}

extern "C" void squadless_detach_actor(int actor_index)
{
  if (ai_globals->enabled) {
    long *link = (long *)&ai_globals->first_actor_index;
    actor_datum *actors = (actor_datum *)actor_data->data;
    actor_datum *actor = &actors[datum_index_to_absolute_index(actor_index)];
    int index = *link;

    while (index != actor_index) {
      link = &actors[datum_index_to_absolute_index(index)].next_squad_actor_index;
      index = *link;
    }
    *link = actor->next_squad_actor_index;
    actor->squadless = false;
    actor->next_squad_actor_index = -1;
    actor->force_active = false;
  }
}

static __forceinline float squads_adoption_distance3d(const c_ai_point3d *a, const real_point3d *b)
{
    return sqrtf(ai_distance_squared3d(a, b));
}
float squad_adoption_distance_to_actor(long squad_index, long actor_index, short area_type)
{
    actor_datum *actor = &((actor_datum *)actor_data->data)[datum_index_to_absolute_index(actor_index)];
    squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_index);
    float result = FLT_MAX;
    if ((squad->flags & 128) &&
        !game_team_is_enemy((e_game_team)actor->team,
        (e_game_team)(signed char)((squad_datum *)squad_data->data)[datum_index_to_absolute_index(squad_index)].team)) {
        squad_area_iterator iterator;
        squad_area_iterator_new(&iterator, (short)squad_index, 7, area_type, false, _pureform_none);
        while (squad_area_iterator_next(&iterator) != -1) {
            zone_definition *zone = squads_rva_area_zone_get(iterator.zone_index);
            area_definition *area = &((area_definition *)zone->areas.address)[iterator.area_index];
            float distance = squads_adoption_distance3d((const c_ai_point3d *)&area->point, &actor->position.body) - area->radius;
            distance = distance > 0.0f ? distance : 0.0f;
            if (distance < result) result = distance;
        }
    }
    return result;
}

// @address 0x54e810 squad_iterator_next
extern "C" squad_datum *squad_iterator_next(squad_iterator *iterator)
{
 squad_datum *result=0;
 if(ai_globals->enabled) {
  squad_datum *datum=(squad_datum *)data_iterator_next(&iterator->iterator);
  iterator->datum=datum;
  if(datum)
   result=datum;
  iterator->index=(unsigned short)iterator->iterator.index;
 }
 return result;
}

squad_datum *squad_group_squad_iterator_next(squad_group_squad_iterator *iterator)
{
    if (!iterator->squad_group)
        return 0;

    if (iterator->next_squad_index == NONE)
    {
        if (iterator->squad_group == iterator->root_squad_group)
        {
            iterator->squad_group = 0;
            return 0;
        }

        long squad_group_index = iterator->squad_group->first_child_index;
        if (squad_group_index == NONE)
        {
            squad_group_index = iterator->squad_group->parent_index;
            iterator->squad_group = DATUM_GET_ABSOLUTE(squad_group_data, squad_group_datum, squad_group_index);
            iterator->next_squad_index = iterator->squad_group->first_squad_index;
            return squad_group_squad_iterator_next(iterator);
        }
        else
        {
            while (squad_group_index != NONE)
            {
                iterator->squad_group = DATUM_GET_ABSOLUTE(squad_group_data, squad_group_datum, squad_group_index);
                squad_group_index = iterator->squad_group->next_sibling_index;
            }
            iterator->next_squad_index = iterator->squad_group->first_squad_index;
            return squad_group_squad_iterator_next(iterator);
        }
    }

    squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, iterator->next_squad_index);
    iterator->previous_squad_index = iterator->squad_index;
    iterator->squad_index = iterator->next_squad_index;
    iterator->next_squad_index = squad->next_squad_index;
    return squad;
}

bool squad_ancestor_of_squad_group(unsigned int owner_index, int datum_index)
{
    squad_datum *owner = (squad_datum *)squad_data->data + (datum_index_to_absolute_index(owner_index));
    bool result = false;
    for (int entry_index = owner->parent_index; entry_index != -1; entry_index = 
        ((squad_group_datum *)g_ai_squad_group_data->data + (datum_index_to_absolute_index(entry_index)))->parent_index) {
        if (entry_index == datum_index) {
            result = true;
            break;
        }
    }
    return result;
}




// 0x54ea08
template <>
void *t_restricted_allocation_manager<1,static_cast<void (*)(void *)>(0),static_cast<void (*)(void *)>(0),
    __tls_set_g_squad_data_allocator>::allocate(unsigned int size, const char *name)
{
    return reserve_memory(name, "", size, 0);
}

// @address 0x54eaa8 ?deallocate@?$t_restricted_allocation_manager@$00$0A@$0A@$1?__tls_set_g_squad_data_allocator@@YAXPAX@Z@@UAAXPAX@Z
template<> void t_restricted_allocation_manager<1, static_cast<void (*)(void *)>(0), static_cast<void (*)(void *)>(0),
    &__tls_set_g_squad_data_allocator>::deallocate(void *allocation)
{
    squad_data = 0;
    restricted_region_free_member(1, m_member_index);
}

// @address 0x54eac8 ?allocate@?$t_restricted_allocation_manager@$00$0A@$0A@$1?__tls_set_g_squad_group_data_allocator@@YAXPAX@Z@@UAAPAXIPBD@Z

template <>
void *t_restricted_allocation_manager<1,static_cast<void (*)(void *)>(0),static_cast<void (*)(void *)>(0),
    __tls_set_g_squad_group_data_allocator>::allocate(unsigned int size, const char *name)
{
    m_member_index = restricted_region_add_member<t_restricted_allocator_publisher<__tls_set_g_leaf_system_data_allocator> >(
        1, name, "", size, 0, __tls_set_g_leaf_system_data_allocator);
    m_thread_id = g_registered_thread_index;
    return restricted_region_get_member_address(1, m_member_index);
}

// 0x54eb68
template <>
void t_restricted_allocation_manager<1,static_cast<void (*)(void *)>(0),static_cast<void (*)(void *)>(0),
    &__tls_set_g_squad_group_data_allocator>::deallocate(void *memory)
{
    g_ai_squad_group_data = 0;
    restricted_region_free_member(1, m_member_index);
}

// 0xa9a98 (dev ?squads_update_dirty_status@@YAXXZ)
static __forceinline void squads_dirty_iterator_begin(s_squads_dirty_iterator *it)
{
    if (ai_globals->enabled) {
        it->iterator.data = (s_data_array *)squad_data;
        it->iterator.absolute_index = -1;
        it->iterator.index = -1;
    }
}
static __forceinline squad_datum *squads_dirty_iterator_next(s_squads_dirty_iterator *it)
{
    squad_datum *result = 0;
    if (ai_globals->enabled) {
        it->datum = (squad_datum *)data_iterator_next(&it->iterator);
        if (it->datum) result = it->datum;
        it->index = (unsigned short)it->iterator.index;
    }
    return result;
}
// @address 0xa9a98 ?squads_update_dirty_status@@YAXXZ
void squads_update_dirty_status(void)
{
    s_squads_dirty_iterator iterator;
    squads_dirty_iterator_begin(&iterator);
    squad_datum *squad;
    while ((squad = squads_dirty_iterator_next(&iterator)) != 0) {
        if (squad->flags & 0x100)
            ::squad_update_status(iterator.index);
    }
}

// @address 0x54a090 ?__tls_set_g_leaf_system_data_allocator@@YAXPAX@Z
// @address 0xa0538 ?action_executing@@YA_NJW4e_action@@@Z
// @address 0x5006f0 ?actor_set_active@@YA_NJ_N@Z
// @address 0x1ec830 ?data_set_new_base_address@@YAXPAPAUs_data_array@@PAU1@@Z
// @address 0xc1a90 ?euler_angles2d_from_vector3d@@YAPATreal_euler_angles2d@@PAT1@PBTreal_vector3d@@@Z
// @address 0x319108 ?find_scenario_object_from_scenario@c_object_identifier@@QBAPAUs_scenario_object@@PAUscenario@@PAJ@Z
// @address 0xfcf30 ?internal_object_get_markers_by_string_id@@YAFJJPAUobject_marker@@F_N@Z
// @address 0x1d6bb0 ?restricted_region_free_member@@YAXJJ@Z

// @address 0xcbdb0 ?squad_area_iterator_next@@YAFPAUsquad_area_iterator@@@Z
// @address 0x54a2f0 ?squads_initialize_for_new_map@@YAXXZ
// @address 0x54aae8 ?ai_handle_squad_placement@@YAXJ@Z
// @address 0x54e4f8 ?squad_adoption_distance_to_actor@@YAMJJF@Z
// @address 0x1ec580 ?data_delete_all@@YAXPAUs_data_array@@@Z
// @address 0x9c9f8 ?game_team_is_enemy@@YA_NW4e_game_team@@0@Z
// @address 0xcba08 ?squad_area_iterator_new@@YA_NPAUsquad_area_iterator@@FFF_NW4e_pureform@@@Z
// @address 0xcc0c0 ?zone_get_area@@YAPAUarea_definition@@FF@Z
// @address 0x84740 ?data_iterator_next@@YAPAXPAUs_data_iterator@@@Z
// @address 0xaae70 ?datum_new@@YAJPAUs_data_array@@@Z
// @address 0x4fbb30 ?cs_attach_command_script@@YAJJFJ@Z
// @address 0x501c08 ?actor_flush_position_indices@@YAXJ_N@Z
// @address 0x500580 ?actor_set_team@@YAXJF@Z
// @address 0xadcf0 ?character_definition_general_properties_get@@YAPAUcharacter_general_properties@@J@Z
// @address 0x320050 ?find_object_index@c_object_identifier@@QBAJXZ
// @address 0xaaca8 ?game_difficulty_level_get@@YAFXZ
// @address 0x5103b8 ?objective_update_leadership@@YAXFFFJ@Z


static __forceinline actor_datum *squads_status_actor_get(long index)
{
    return &((actor_datum *)actor_data->data)[datum_index_to_absolute_index(index)];
}


// @address 0xb4980 ?actor_update_squad_status@@YAXJ@Z
void actor_update_squad_status(long index)
{
    actor_datum *a = squads_status_actor_get(index);
    if (a->seeking_squad) {
        if (a->squad_seek_ticks > 0) --a->squad_seek_ticks;
        if (a->squad_seek_ticks == 0) {
            long squad = squad_actor_adopt_squad(index, actor_get_area_type(index));
            if (squad == -1 && a->original_squad_index != -1 && a->squad_seek_attempts >= 3)
                squad = a->original_squad_index;
            if (squad != -1) {
                if (squad != a->squad_index) {
                    actor_change_squad(index, (short)squad);
                    actor_attach_to_vehicle(index, -1, false);
                    if (a->support_object_index != -1)
                        actor_dynamic_firing_set_support_object(index, -1);
                }
                a->seeking_squad = false;
            } else {
                a->squad_seek_ticks = (short)game_seconds_to_ticks_integer(3);
                ++a->squad_seek_attempts;
            }
        }
    }
}

// 0x509868

// @address 0x5063c0 ?ai_index_squad_iterator_next@@YAPAUsquad_datum@@PAUai_index_squad_iterator@@@Z
// @address 0xadb80 ?actor_runtime_within_structure_bsp@@YA_NJ@Z
// @address 0x500ab8 actor_switch_bsp
// @address 0x110a98 ?object_detach@@YAXJ@Z
// @address 0x318a80 ?object_set_position_direct@@YAXJPBTreal_point3d@@PBTreal_vector3d@@1PBUs_location@@_N@Z
// @address 0x50ccc8 ?ai_reference_frame_transform_point@@YA_NFPBTreal_point3d@@PAT1@@Z

// @address 0x509868 ?squads_test_activation@@YAXJ@Z
void squads_test_activation(long ai_index)
{
    unsigned long ai_type = (unsigned long)ai_index >> 29;
    if (ai_type != 1 && ai_type != 2)
        return;
    ai_index_squad_iterator squad_iterator;
    ::ai_index_squad_iterator_new(ai_index, &squad_iterator);
    while (ai_index_squad_iterator_next(&squad_iterator) != 0) {
        long squad_index = squad_iterator.squad_index;
        long squad_ref = datum_index_to_absolute_index(squad_index);
        const s_odst_squad_definition &definition = ((const s_odst_squad_definition *)global_scenario->squads.address)[squad_ref];
        short total = definition.spawn_points.count() < 128 ? definition.spawn_points.count() : 128;
        if (total <= 0)
            continue;
        unsigned long used[4];
        memset(used, 0, sizeof(used));
        short placed = 0;
        short actor_count = 0;
        struct { real_point3d point; long point_pad; squad_actor_iterator iterator; } scratch;
        if (ai_globals->enabled) {
            scratch.iterator.squad_index = squad_index;
            scratch.iterator.index = -1;
            scratch.iterator.active_only = false;
            if (squad_index == -1)
                scratch.iterator.next_index = ai_globals->first_actor_index;
            else
                scratch.iterator.next_index = (&((squad_datum *)squad_data->data)[squad_ref])->first_actor_index;
        }
        long actor_list[258];
        actor_datum *actor = ::squad_actor_iterator_next(&scratch.iterator);
        while (actor != 0) {
            long listed_index = scratch.iterator.index;
            if (!actor_runtime_within_structure_bsp(listed_index) && actor->unit_index != -1) {
                actor_list[actor_count] = listed_index;
                actor_count++;
            }
            actor = ::squad_actor_iterator_next(&scratch.iterator);
        }
        if (actor_count > 0) {
            short i = 0;
            do {
                long actor_index = actor_list[i];
                actor_datum *listed_actor = &((actor_datum *)actor_data->data)[datum_index_to_absolute_index(actor_index)];
                float best;
                short best_pair;
                short attempt = 0;
                do {
                    best = k_real_max;
                    best_pair = -1;
                    for (short v = 0; v < total; v++) {
                        if ((used[v >> 5] & (unsigned long)(1 << (v & 31))) == 0) {
                            float distance = ai_distance_squared3d(&definition.spawn_points[v].pose.position, &listed_actor->position.body);
                            if (distance < best) {
                                best = distance;
                                best_pair = v;
                            }
                        }
                    }
                    if (best_pair != -1)
                        break;
                    attempt++;
                    memset(used, 0, sizeof(used));
                } while (attempt < 2);
                if (best_pair != -1) {
                    long object_index = listed_actor->unit_index;
                    const c_ai_point3d *point = &definition.spawn_points[best_pair].pose.position;
                    s_object_header *header = &((s_object_header *)object_header_data->data)[datum_index_to_absolute_index(object_index)];
                    object_datum *object = (object_datum *)header->datum;
                    if ((unsigned short)point->attachment_index == 0xffff ||
                        !ai_reference_frame_transform_point(point->attachment_index, &point->point, &scratch.point))
                        scratch.point = point->point;
                    if (object->parent_object_index != -1)
                        object_detach(object_index);
                    object_set_position_direct(listed_actor->unit_index, &scratch.point, 0, 0, 0, false);
                    used[best_pair >> 5] |= (unsigned long)(1 << (best_pair & 31));
                    placed++;
                    actor_switch_bsp(actor_index);
                }
                i++;
            } while (i < actor_count);
        }
        squad_index = squad_iterator.squad_index;
        if (placed > 0)
            ai_handle_squad_placement(squad_index);
    }
}

static __forceinline void squads_adopt_iterator_begin(squad_iterator *iterator)
{
    if (ai_globals->enabled)
    {
        iterator->iterator.data = (s_data_array *)squad_data;
        iterator->iterator.absolute_index = NONE;
        iterator->iterator.index = NONE;
    }
}

static __forceinline squad_datum *squads_adopt_iterator_next(squad_iterator *iterator)
{
    squad_datum *result = 0;
    if (ai_globals->enabled)
    {
        iterator->datum = (squad_datum *)data_iterator_next(&iterator->iterator);
        if (iterator->datum)
            result = iterator->datum;
        iterator->index = (unsigned short)iterator->iterator.index;
    }
    return result;
}

// @address 0x54e638 ?squad_actor_adopt_squad@@YAJJF@Z
long squad_actor_adopt_squad(long actor_index, short area_type)
{
    actor_datum *actor = &((actor_datum *)actor_data->data)[datum_index_to_absolute_index(actor_index)];
    long best_squad = -1;
    float best_distance = 15.0f;
    squad_iterator squads;
    squads_adopt_iterator_begin(&squads);
    squad_datum *squad;
    while ((squad = squads_adopt_iterator_next(&squads)) != 0) {
        if (!(squad->flags & 128)) continue;
        if (objective_task_is_vehicle_task(squad->objective, squad->task) && actor->attached_vehicle_index == -1) continue;
        if ((signed char)squad->team != actor->team) continue;
        float distance = squad_adoption_distance_to_actor(squads.index, actor_index, area_type);
        if (distance >= k_real_max) continue;
        if (squads.index == actor->original_squad_index) distance *= 0.5f;
        if (distance >= best_distance) continue;
        squad_actor_iterator members;
        bool same_type = false;
        squad_actor_iterator_new(&members, squads.index, false);
        actor_datum *member;
        while ((member = ::squad_actor_iterator_next(&members)) != 0) {
            if (squads.index != actor_index && member->type == actor->type) {
                same_type = true;
                break;
            }
        }
        if (!same_type) distance *= 2.0f;
        if (distance < best_distance) { best_squad = squads.index; best_distance = distance; }
    }
    return best_squad;
}


static __forceinline long squads_load_root_object(long index)
{
 while(index != -1) {
  const vehicle_datum *object = (const vehicle_datum *)((s_object_header *)object_header_data->data)[datum_index_to_absolute_index(index)].datum;
  bool attached = ((object->object.flags >> 26) & 1) != 0;
  if(!attached) break;
  index = object->object.parent;
 }
 return index;
}
// @address 0x54dd40 ?squad_load_in_squad@@YAXJJ@Z
void squad_load_in_squad(long squad_index, long destination_index)
{
    if (squad_index == -1 || destination_index == -1) return;
    squad_datum *source = &((squad_datum *)squad_data->data)[datum_index_to_absolute_index(squad_index)];
    squad_datum *destination = &((squad_datum *)squad_data->data)[datum_index_to_absolute_index(destination_index)];
    for (long vehicle_index = source->first_vehicle_index; vehicle_index != -1;) {
        vehicle_datum *vehicle = (vehicle_datum *)((s_object_header *)object_header_data->data)[datum_index_to_absolute_index(vehicle_index)].datum;
        vehicle_definition *definition = (vehicle_definition *)global_tag_instances[datum_index_to_absolute_index(vehicle->object.definition)].definition;
        for (long target = destination->first_vehicle_index; target != -1;) {
            long selected = -1;
            vehicle_datum *target_object = (vehicle_datum *)((s_object_header *)object_header_data->data)[datum_index_to_absolute_index(target)].datum;
            short seat_type = (definition->havok_vehicle_physics.size != 0) + 4;
            short seat = ::squad_placement_find_seat(target, seat_type, (long *)(&selected), (short *)(0));
            if (seat != -1) {
                squads_action_request request;
                request.type = _action_vehicle_enter;
                request.seat.parent_index = selected;
                request.seat.seat_index = seat;
                request.flag_a = true;
                request.flag_b = false;
                if (action_submit(vehicle_index, &request)) break;
            }
            target = target_object->vehicle.next_vehicle_index;
        }
        vehicle_index = vehicle->vehicle.next_vehicle_index;
    }
    squad_actor_iterator iterator;
    squad_actor_iterator_new(&iterator, squad_index, true);
    actor_datum *actor;
    while ((actor = ::squad_actor_iterator_next(&iterator)) != 0) {
        vehicle_datum *unit = (vehicle_datum *)((s_object_header *)object_header_data->data)[datum_index_to_absolute_index(actor->unit_index)].datum;
        if (unit->object.parent != -1) {
            long parent = squads_load_root_object(unit->object.parent);
            vehicle_datum *root = (vehicle_datum *)((s_object_header *)object_header_data->data)[datum_index_to_absolute_index(parent)].datum;
            if (root->object.type == 1 &&
                datum_index_to_absolute_index(root->vehicle.squad_index) != datum_index_to_absolute_index(squad_index))
                action_submit_event(actor->unit_index,
        20);
        }
        if (unit->object.parent == -1) {
            for (long target = destination->first_vehicle_index; target != -1;) {
                long selected = -1;
                vehicle_datum *target_object = (vehicle_datum *)((s_object_header *)object_header_data->data)[datum_index_to_absolute_index(target)].datum;
                short seat = ::squad_placement_find_seat(target, 0, (long *)(&selected), (short *)(0));
                if (seat != -1) {
                    squads_action_request request;
                    request.type = _action_vehicle_enter;
                    request.seat.parent_index = selected;
                    request.seat.seat_index = seat;
                    request.flag_a = true;
                    request.flag_b = false;
                    if (action_submit(actor->unit_index, &request)) break;
                }
                target = target_object->vehicle.next_vehicle_index;
            }
        }
    }
}

// @address 0x54ca40 ?squad_update_status@@YAXJ@Z
void squad_update_status(long squad_index)
{
    squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_index);
    bool enemy = false;
    squad->flags = (short)(squad->flags & -33);
    squad->reserved_count = 0;
    squad->current_non_swarm_count = 0;
    squad->current_swarm_count = 0;
    squad->strength = 0;
    squad->status = 0.0f;
    squad->status_level = 0;
    squad_actor_iterator iterator;
    squad_actor_iterator_new(&iterator, squad_index, false);
    actor_datum *actor;
    while ((actor = squad_actor_iterator_next(&iterator)) != 0) {
        float strength = 0.0f;
        short actor_count = 0;
        if (actor->unit_index != -1) {
            object_datum *unit = object_get(actor->unit_index);
            strength = unit->body_vitality * unit->maximum_body_vitality;
            actor_count = 1;
            squad->status += strength;
            squad->current_non_swarm_count++;
        } else if (actor->swarm_index != -1) {
            swarm_datum *swarm = (swarm_datum *)((char *)g_swarm_data->data + ((actor->swarm_index & 0xffff)) * 52);
            actor_count = swarm->creature_count;
            squad->current_swarm_count = (short)(squad->current_swarm_count + actor_count);
        }
        squad->strength = (short)(squad->strength + actor_count);
        squad->reserved_count = (short)(squad->reserved_count + actor_count * (short)actor_in_combat(iterator.index));
        if (actor->target_prop_index != -1) {
            prop_ref_datum *prop_ref = (prop_ref_datum *)((char *)prop_ref_data->data + ((actor->target_prop_index & 0xffff)) * 60);
            if (!game_team_is_ally((e_game_team)actor->team,
                    (e_game_team)((prop_datum *)((char *)prop_data->data + ((prop_ref->prop_index & 0xffff)) * 196))->team))
                enemy = true;
            if (actor->active) {
                if (actor->combat_status > squad->status_level)
                    squad->status_level = (signed char)actor->combat_status;
                if (actor->combat_status >= 7)
                    squad->flags = (short)(squad->flags | 32);
            }
        }
    }
    if (enemy)
        squad->flags = (short)(squad->flags & -65);
    if (squad->active_count > 0.0f) {
        float v = squad->status / squad->active_count;
        if (!(v >= 0.0f))
            v = 0.0f;
        squad->status = v;
    }
    squad->flags = (short)(squad->flags & -257);
    squad->centroid = *global_origin3d;
    if (squad->strength > 0) {
        short count = 0;
        squad_actor_iterator iterator2;
        squad_actor_iterator_new(&iterator2, squad_index, true);
        while ((actor = squad_actor_iterator_next(&iterator2)) != 0) {
            add_points3d(&actor->position.body, &squad->centroid, &squad->centroid);
            count++;
        }
        if (count > 0) {
            scale_point3d(&squad->centroid, 1.0f / (float)count, &squad->centroid);
        } else {
            squad_actor_iterator_new(&iterator2, squad_index, false);
            squad->centroid = *global_origin3d;
            while ((actor = squad_actor_iterator_next(&iterator2)) != 0) {
                add_points3d(&actor->position.body, &squad->centroid, &squad->centroid);
                count++;
            }
            if (count > 0) {
                scale_point3d(&squad->centroid, 1.0f / (float)count, &squad->centroid);
            }
        }
    }
    squad_update_dynamic_areas(squad_index, false);

}

enum {
    k_maximum_dynamic_area_candidates = 128,
    k_maximum_opposing_footprint_points = 1024,
    k_opposing_area_limit = 12,
    k_opposing_area_minimum = 4,
    k_opposing_firing_position_budget = 40,
    k_objective_include_players = 1,
    k_task_use_static_areas = 0x800,
    k_task_exclude_from_opposing_footprint = 0x1000
};

struct squads_dynamic_area_candidate {
    zone_area_ref area;
    unsigned long connectivity;
    short task_area_index;
    float yaw;
};

struct squads_opposing_area_score {
    short candidate_index;
    short selected_index;
    float distance;
    unsigned char distance_rank;
    unsigned char facing_rank;
    bool inside;
};

static bool squad_task_uses_opposing_areas(const squad_datum &squad, const s_task &task)
{
    const s_objective &objective = ((const s_objective *)global_scenario->objectives.address)[squad.objective_index];
    return !(task.flags & k_task_use_static_areas) &&
        (objective.opposing_objectives.count > 0 || (objective.flags & k_objective_include_players));
}

static long squad_get_dynamic_area_candidates(long squad_index, const squad_datum *squad,
    const s_tag_block *task_areas, bool opposing, squads_dynamic_area_candidate *candidates)
{
    if (task_areas->count > 0) {
        long count = MIN(task_areas->count, k_maximum_dynamic_area_candidates);
        const squads_area_zone_set_entry *entries = (const squads_area_zone_set_entry *)task_areas->address;
        for (long i = 0; i < count; ++i) {
            candidates[i].area.zone_index = entries[i].zone_index;
            candidates[i].area.area_index = entries[i].area_index;
            candidates[i].connectivity = entries[i].connectivity;
            candidates[i].task_area_index = (short)i;
            candidates[i].yaw = entries[i].yaw;
        }
        return count;
    }

    if (opposing)
        return 0;

    scenario *scenario = global_scenario_get();
    short zone_index;
    if (squad->objective >= 0 && squad->objective < scenario->objectives.count) {
        zone_index = ((s_objective *)scenario->objectives.address)[squad->objective].zone_index;
    } else {
        long index = datum_index_to_absolute_index(squad_index);
        if (index >= scenario->squads.count)
            return 0;
        zone_index = ((s_odst_squad_definition *)scenario->squads.address)[index].zone_index;
    }
    if (zone_index < 0 || zone_index >= scenario->zones.count)
        return 0;

    const zone_definition *zone = &((zone_definition *)scenario->zones.address)[zone_index];
    long count = MIN(zone->areas.count, k_maximum_dynamic_area_candidates);
    for (short i = 0; i < count; ++i) {
        candidates[i].area.zone_index = zone_index;
        candidates[i].area.area_index = i;
        candidates[i].connectivity = 0;
        candidates[i].task_area_index = NONE;
        candidates[i].yaw = 0.0f;
    }
    return count;
}

static long squads_player_unit(short slot)
{
    long player_index = tls_ai_player_states()[slot].id;
    return player_index == NONE ? NONE : DATUM_GET_ABSOLUTE(player_data, player_datum, player_index)->unit_index;
}

static bool squads_same_footprint_point(const real_point2d &a, const real_point2d &b)
{
    return fabsf(a.x - b.x) < 0.0001f && fabsf(a.y - b.y) < 0.0001f;
}

// ODST 0x824d69a0. Deduplicate the generated vertices within each area.
static short squads_collect_area_vertices(const zone_area_ref &reference, real_point2d *vertices, short capacity)
{
    const area_definition *area = zone_get_area(reference.zone_index, reference.area_index);
    if (!area)
        return 0;

    struct squads_area_generation_point {
        c_ai_point3d position;
        float yaw;
        float pitch;
    };
    static_assert(sizeof(squads_area_generation_point) == 0x18, "ODST area generation point");
    const squads_area_generation_point *points = (const squads_area_generation_point *)area->points.address;
    short count = 0;
    for (long i = 0; i < area->points.count && count < capacity; ++i) {
        real_point3d position;
        ai_point_get_position(&points[i].position, &position);
        short existing = 0;
        while (existing < count && !squads_same_footprint_point(vertices[existing], position.xy))
            ++existing;
        if (existing == count)
            vertices[count++] = position.xy;
    }
    return count;
}

// ODST 0x824d6ab8.
static short squads_collect_opposing_footprint(const squad_datum &squad, const s_task &task, real_point2d *samples)
{
    const s_tag_block &objectives = global_scenario->objectives;
    const s_objective *definitions = (const s_objective *)objectives.address;
    const s_objective &objective = definitions[squad.objective_index];
    short count = 0;
    if (objective.flags & k_objective_include_players) {
        static const float diagonal = 0.70710677f;
        static const real_vector2d offsets[] = {
            {{0.0f, 1.0f}}, {{1.0f, 0.0f}}, {{0.0f, -1.0f}}, {{-1.0f, 0.0f}},
            {{diagonal, diagonal}}, {{-diagonal, diagonal}}, {{diagonal, -diagonal}}, {{-diagonal, -diagonal}}
        };
        float radius = task.player_front_radius > 0.0f ? task.player_front_radius : 2.0f;
        for (short slot = 0; slot < 4; ++slot) {
            long unit = squads_player_unit(slot);
            if (unit == NONE)
                continue;
            real_point3d position;
            const real_point3d *origin = object_get_origin(unit, &position);
            for (long i = 0; i < NUMBEROF(offsets); ++i)
                point_from_line2d(&origin->xy, &offsets[i], radius, &samples[count++]);
        }
    }

    struct squads_opposing_objective_reference { short index; short padding; };
    const squads_opposing_objective_reference *opponents =
        (const squads_opposing_objective_reference *)objective.opposing_objectives.address;
    for (long i = 0; i < objective.opposing_objectives.count && count < k_maximum_opposing_footprint_points; ++i) {
        short opponent_index = opponents[i].index;
        if (opponent_index < 0 || opponent_index >= objectives.count)
            continue;
        const s_objective &opponent = definitions[opponent_index];
        for (short j = 0; j < opponent.tasks.count && count < k_maximum_opposing_footprint_points; ++j) {
            const s_task &occupied = ((const s_task *)opponent.tasks.address)[j];
            if ((occupied.flags & k_task_exclude_from_opposing_footprint) ||
                objective_get_task_record(opponent_index, j)->count <= 0)
                continue;
            const squads_area_zone_set_entry *areas = (const squads_area_zone_set_entry *)occupied.areas.address;
            for (long k = 0; k < occupied.areas.count && count < k_maximum_opposing_footprint_points; ++k) {
                if (areas[k].type == 0 || areas[k].type == 2) {
                    zone_area_ref reference;
                    reference.zone_index = areas[k].zone_index;
                    reference.area_index = areas[k].area_index;
                    count += squads_collect_area_vertices(reference, samples + count,
                        k_maximum_opposing_footprint_points - count);
                }
            }
        }
    }
    return count;
}

// ODST 0x824d6dc0 and 0x8240f408. Walk the boundary from the lowest point,
// taking the smallest counterclockwise turn and the farthest collinear point.
static short squads_build_opposing_footprint(const squad_datum &squad, const s_task &task, real_point2d *polygon)
{
    real_point2d samples[k_maximum_opposing_footprint_points];
    short count = squads_collect_opposing_footprint(squad, task, samples);
    if (count < 3)
        return 0;

    real_vector2d axis = {};
    short second = 1;
    while (second < count) {
        vector_from_points2d(&samples[0], &samples[second], &axis);
        if (normalize2d(&axis) > 0.0f)
            break;
        ++second;
    }
    short off_axis = second + 1;
    while (off_axis < count) {
        real_vector2d offset;
        vector_from_points2d(&samples[0], &samples[off_axis], &offset);
        if (fabsf(cross_product2d(&axis, &offset)) >= 0.0001f)
            break;
        ++off_axis;
    }
    if (off_axis >= count)
        return 0;

    short first = 0;
    for (short i = 1; i < count; ++i)
        if (samples[i].y < samples[first].y)
            first = i;

    short indices[k_maximum_opposing_footprint_points];
    short current = first;
    float heading = 0.0f;
    bool left_start = false;
    const float full_turn = 6.28318548f;
    for (short vertex = 0; vertex < count; ++vertex) {
        indices[vertex] = current;
        short next = NONE;
        float best_turn = k_real_max;
        float best_heading = 0.0f;
        float best_distance = 0.0f;
        for (short i = 0; i < count; ++i) {
            real_vector2d edge;
            vector_from_points2d(&samples[current], &samples[i], &edge);
            float distance = magnitude2d(&edge);
            if (distance <= 0.000244140625f)
                continue;
            float angle = atan2f(edge.j, edge.i);
            float turn = angle - heading;
            while (turn < -0.0001f)
                turn += full_turn;
            if (turn < best_turn - 0.0001f ||
                (turn <= best_turn + 0.0001f && (i == first || (next != first && distance > best_distance)))) {
                next = i;
                best_turn = turn;
                best_heading = angle;
                best_distance = distance;
            }
        }
        if (next == NONE)
            return 0;
        bool at_start = squads_same_footprint_point(samples[next], samples[first]);
        if (next == first || (left_start && at_start)) {
            short polygon_count = vertex + 1;
            if (polygon_count < 3)
                return 0;
            for (short i = 0; i < polygon_count; ++i)
                polygon[i] = samples[indices[i]];
            return polygon_count;
        }
        left_start |= !at_start;
        current = next;
        heading = best_heading;
    }

    // If the walk exhausted the samples, keep the closed portion of a repeated cycle.
    for (short i = 1; i < count; ++i) {
        for (short j = 0; j < i; ++j) {
            if (indices[i] == indices[j]) {
                short polygon_count = i - j;
                if (polygon_count < 3)
                    return 0;
                for (short k = 0; k < polygon_count; ++k)
                    polygon[k] = samples[indices[j + k]];
                return polygon_count;
            }
        }
    }
    return 0;
}

static unsigned char squads_opposing_facing_rank(unsigned char distance_rank, float alignment)
{
    static const float thresholds[4][3] = {
        {0.0f, 0.342020154f, 0.0f},
        {0.866025388f, 0.0f, 0.0f},
        {0.939692617f, 0.0f, 0.0f},
        {0.939692617f, 0.0f, 0.0f}
    };
    for (unsigned char i = 0; i < 3; ++i)
        if (alignment > thresholds[distance_rank - 1][i])
            return i + 1;
    return 4;
}

static real_vector2d squads_footprint_edge(const real_point2d *polygon, short count, short edge)
{
    real_vector2d direction;
    vector_from_points2d(&polygon[edge], &polygon[(edge + 1) % count], &direction);
    return direction;
}

static unsigned char squads_opposing_corner_rank(const real_vector2d &edge, const real_vector2d &toward_boundary,
    const real_vector2d &facing, unsigned char distance_rank)
{
    real_vector2d normal;
    set_real_vector2d(&normal, -edge.j, edge.i);
    normalize2d(&normal);
    if (dot_product2d(&normal, &toward_boundary) < 0.0f)
        negate_vector2d(&normal, &normal);
    return squads_opposing_facing_rank(distance_rank, dot_product2d(&normal, &facing));
}

// ODST 0x824d7268. Project the center onto the nearest boundary segment.
static bool squads_score_opposing_area(const squads_dynamic_area_candidate &candidate,
    const real_point2d *polygon, short count, squads_opposing_area_score &score)
{
    const area_definition *area = zone_get_area(candidate.area.zone_index, candidate.area.area_index);
    if (!area)
        return false;
    real_point3d center;
    ai_point_get_position(&area->point, &center);

    short nearest_edge = NONE;
    float nearest_fraction = 0.0f;
    float nearest_distance_squared = k_real_max;
    real_vector2d toward_boundary = {};
    for (short i = 0; i < count; ++i) {
        real_vector2d edge = squads_footprint_edge(polygon, count, i);
        real_vector2d to_center;
        vector_from_points2d(&polygon[i], &center.xy, &to_center);
        float length_squared = magnitude_squared2d(&edge);
        float fraction = length_squared > 0.0001f ?
            PIN(dot_product2d(&edge, &to_center) / length_squared, 0.0f, 1.0f) : 0.0f;
        real_vector2d offset;
        set_real_vector2d(&offset, fraction * edge.i - to_center.i, fraction * edge.j - to_center.j);
        float distance_squared = magnitude_squared2d(&offset);
        if (distance_squared < nearest_distance_squared) {
            nearest_edge = i;
            nearest_fraction = fraction;
            nearest_distance_squared = distance_squared;
            toward_boundary = offset;
        }
    }
    if (nearest_edge == NONE)
        return false;

    score.selected_index = NONE;
    score.distance = sqrtf(nearest_distance_squared);
    score.distance_rank = score.distance < 4.0f ? 1 : score.distance < 6.0f ? 2 : score.distance < 10.0f ? 3 : 4;
    score.inside = false;
    real_vector2d facing;
    set_real_vector2d(&facing, cosf(candidate.yaw), sinf(candidate.yaw));
    if (nearest_fraction > 0.0f && nearest_fraction < 1.0f) {
        real_vector2d edge = squads_footprint_edge(polygon, count, nearest_edge);
        score.inside = cross_product2d(&edge, &toward_boundary) < 0.0f;
        normalize2d(&toward_boundary);
        score.facing_rank = squads_opposing_facing_rank(score.distance_rank, dot_product2d(&facing, &toward_boundary));
    } else {
        short vertex = nearest_fraction > 0.0f ? (nearest_edge + 1) % count : nearest_edge;
        real_vector2d next = squads_footprint_edge(polygon, count, vertex);
        real_vector2d previous = squads_footprint_edge(polygon, count, (vertex + count - 1) % count);
        unsigned char next_rank = squads_opposing_corner_rank(next, toward_boundary, facing, score.distance_rank);
        unsigned char previous_rank = squads_opposing_corner_rank(previous, toward_boundary, facing, score.distance_rank);
        score.facing_rank = MIN(next_rank, previous_rank);
    }
    return true;
}

static bool squads_opposing_primary_compare(long a, long b, const void *context)
{
    const squads_opposing_area_score *scores = (const squads_opposing_area_score *)context;
    const squads_opposing_area_score &left = scores[a];
    const squads_opposing_area_score &right = scores[b];
    if ((left.selected_index != NONE) != (right.selected_index != NONE))
        return left.selected_index != NONE;
    if (left.inside != right.inside)
        return left.inside;
    static const short distance_weights[] = {-1, 50, 48, 10, 8};
    static const short facing_weights[] = {-1, 10, 6, 2, -100};
    long left_total = distance_weights[left.distance_rank] + facing_weights[left.facing_rank];
    long right_total = distance_weights[right.distance_rank] + facing_weights[right.facing_rank];
    return left_total != right_total ? left_total < right_total : left.distance > right.distance;
}

static bool squads_opposing_connected_compare(long a, long b, const void *context)
{
    const squads_opposing_area_score *scores = (const squads_opposing_area_score *)context;
    const squads_opposing_area_score &left = scores[a];
    const squads_opposing_area_score &right = scores[b];
    if ((left.selected_index != NONE) != (right.selected_index != NONE))
        return left.selected_index != NONE;
    if (left.inside != right.inside)
        return left.inside;
    return left.distance > right.distance;
}

static bool squads_opposing_fallback_compare(long a, long b, const void *context)
{
    const squads_opposing_area_score *scores = (const squads_opposing_area_score *)context;
    const squads_opposing_area_score &left = scores[a];
    const squads_opposing_area_score &right = scores[b];
    if ((left.selected_index != NONE) != (right.selected_index != NONE))
        return left.selected_index != NONE;
    if (left.inside != right.inside)
        return !left.inside;
    return left.facing_rank != right.facing_rank ? left.facing_rank < right.facing_rank : left.distance > right.distance;
}

static bool squads_opposing_pass_full(short area_count, long firing_positions)
{
    return area_count >= k_opposing_area_limit ||
        (area_count >= k_opposing_area_minimum && firing_positions >= k_opposing_firing_position_budget);
}

static short squads_find_selected_area(const squad_datum &squad, const zone_area_ref &area)
{
    for (short i = 0; i < squad.num_dynamic_areas; ++i)
        if (squad.dynamic_areas[i].value == area.value)
            return i;
    return NONE;
}

static long squads_commit_opposing_area(squad_datum &squad, const squads_dynamic_area_candidate &candidate,
    squads_opposing_area_score &score, e_squad_dynamic_area_type type)
{
    score.selected_index = squad.num_dynamic_areas;
    squad.dynamic_areas[squad.num_dynamic_areas] = candidate.area;
    squad.dynamic_area_types[squad.num_dynamic_areas++] = type;
    return zone_get_area(candidate.area.zone_index, candidate.area.area_index)->firing_position_count;
}

static bool squads_opposing_rank_exceeds(unsigned char rank, unsigned char first_rank)
{
    return (first_rank > 0 && first_rank <= 2 && rank >= 3) || (first_rank == 3 && rank >= 4);
}

// ODST 0x824d7088. Each ranked pass has its own firing-position budget.
static long squads_commit_opposing_pass(squad_datum &squad, const squads_dynamic_area_candidate *candidates,
    squads_opposing_area_score *scores, long *order, short count, bool fallback, float nearest_selected)
{
    if (count > 1)
        templated_sort<long>::qsort(order, count,
            fallback ? squads_opposing_fallback_compare : squads_opposing_primary_compare, scores);
    long firing_positions = 0;
    short area_count = 0;
    bool has_inside = false;
    bool has_outside = false;
    unsigned char first_distance_rank = 0;
    unsigned char first_facing_rank = 0;
    for (short i = 0; i < count && squad.num_dynamic_areas < NUMBEROF(squad.dynamic_areas) &&
        !squads_opposing_pass_full(area_count, firing_positions); ++i) {
        squads_opposing_area_score &score = scores[order[i]];
        const squads_dynamic_area_candidate &candidate = candidates[score.candidate_index];
        if (score.selected_index != NONE || squads_find_selected_area(squad, candidate.area) != NONE)
            continue;
        if (!first_distance_rank)
            first_distance_rank = score.distance_rank;
        if (!first_facing_rank)
            first_facing_rank = score.facing_rank;
        has_inside |= score.inside;
        has_outside |= !score.inside;
        bool stop = squads_opposing_rank_exceeds(score.distance_rank, first_distance_rank) ||
            squads_opposing_rank_exceeds(score.facing_rank, first_facing_rank);
        if (fallback) {
            stop |= (has_inside && score.inside) ||
                (!score.inside && (nearest_selected == k_real_max || score.distance > 2.0f * nearest_selected));
        } else {
            stop = firing_positions > 5 && (stop || (has_outside && score.inside));
        }
        if (stop)
            break;

        firing_positions += squads_commit_opposing_area(squad, candidate, score,
            fallback ? _squad_dynamic_area_fallback : _squad_dynamic_area_primary);
        ++area_count;
    }
    return firing_positions;
}

// ODST 0x824d7758. Seed the front, expand to connected areas with compatible
// facing, then run a fallback pass ranked by facing and boundary distance.
static void squads_select_opposing_areas(squad_datum &squad, const s_task &task,
    const squads_dynamic_area_candidate *candidates, long candidate_count)
{
    real_point2d polygon[k_maximum_opposing_footprint_points];
    short polygon_count = squads_build_opposing_footprint(squad, task, polygon);
    if (polygon_count < 3)
        return;

    squads_opposing_area_score scores[k_maximum_dynamic_area_candidates];
    long order[k_maximum_dynamic_area_candidates];
    short count = 0;
    for (short i = 0; i < candidate_count; ++i) {
        if (squads_score_opposing_area(candidates[i], polygon, polygon_count, scores[count])) {
            scores[count].candidate_index = i;
            order[count] = count;
            ++count;
        }
    }
    long firing_positions = squads_commit_opposing_pass(squad, candidates, scores, order, count, false, 0.0f);
    if (count > 1)
        templated_sort<long>::qsort(order, count, squads_opposing_connected_compare, scores);

    unsigned long connected = 0;
    for (short i = 0; i < count; ++i)
        if (scores[i].selected_index != NONE)
            connected |= candidates[scores[i].candidate_index].connectivity;

    for (short i = 0; i < count && !squads_opposing_pass_full(squad.num_dynamic_areas, firing_positions); ++i) {
        squads_opposing_area_score &score = scores[order[i]];
        const squads_dynamic_area_candidate &candidate = candidates[score.candidate_index];
        if (score.selected_index != NONE || candidate.task_area_index < 0 || candidate.task_area_index >= 32 ||
            !(connected & (1UL << candidate.task_area_index)) || squads_find_selected_area(squad, candidate.area) != NONE)
            continue;
        bool compatible = true;
        for (short j = 0; j < count && compatible; ++j) {
            if (scores[j].selected_index != NONE) {
                const float other_yaw = candidates[scores[j].candidate_index].yaw;
                float separation = fabsf(candidate.yaw - other_yaw);
                if (separation > 3.14159274f)
                    separation = fabsf(6.28318548f - separation);
                compatible = separation < 2.35619449f;
            }
        }
        if (compatible) {
            firing_positions += squads_commit_opposing_area(squad, candidate, score, _squad_dynamic_area_primary);
            connected |= candidate.connectivity;
        }
    }

    float nearest_selected = k_real_max;
    for (short i = 0; i < count; ++i) {
        const squads_opposing_area_score &score = scores[i];
        if (score.selected_index != NONE) {
            if (score.distance > 5.0f)
                squad.dynamic_area_types[score.selected_index] = _squad_dynamic_area_distant;
            nearest_selected = MIN(nearest_selected, score.distance);
        }
    }
    squads_commit_opposing_pass(squad, candidates, scores, order, count, true, nearest_selected);
}

static bool dynamic_area_distance_compare(long a, long b, const void *context)
{
    const float *distances = (const float *)context;
    return distances[a] > distances[b];
}

static void squad_select_dynamic_areas(squad_datum *squad, const squads_dynamic_area_candidate *candidates,
    long count, const real_point3d *target, float falloff, float z_clamp)
{
    float distances[k_maximum_dynamic_area_candidates];
    long order[k_maximum_dynamic_area_candidates];
    long eligible_count = 0;
    for (long i = 0; i < count; ++i) {
        const area_definition *area = zone_get_area(candidates[i].area.zone_index, candidates[i].area.area_index);
        if (!area)
            continue;
        real_point3d position;
        ai_point_get_position(&area->point, &position);
        if (z_clamp > 0.0f && fabsf(position.z - target->z) > z_clamp)
            continue;
        float distance = distance3d(target, &position) - area->radius;
        distances[i] = MAX(0.0f, distance);
        order[eligible_count++] = i;
    }
    if (eligible_count > 1)
        templated_sort<long>::qsort(order, eligible_count, dynamic_area_distance_compare, distances);

    for (long i = 0; i < eligible_count && squad->num_dynamic_areas < NUMBEROF(squad->dynamic_areas); ++i) {
        long index = order[i];
        if (squad->num_dynamic_areas > 0 && distances[index] > falloff)
            break;
        squad->dynamic_areas[squad->num_dynamic_areas] = candidates[index].area;
        squad->dynamic_area_types[squad->num_dynamic_areas++] = _squad_dynamic_area_primary;
    }
}

static long squads_find_follow_player(const squad_datum &squad)
{
    bool best_active = false;
    long best_object = NONE;
    float best_distance = k_real_max;
    for (short i = 0; i < 4; ++i) {
        long unit_index = squads_player_unit(i);
        if (unit_index == NONE)
            continue;
        real_point3d position;
        const real_point3d *origin = object_get_origin(unit_index, &position);
        float distance = distance3d(&squad.centroid, origin);
        bool active = (squad.flags & 0x800) != 0 && ai_player_has_no_nearby_vehicle(i);
        if ((active && !best_active) || (active == best_active && distance < best_distance)) {
            best_active = active;
            best_object = unit_index;
            best_distance = distance;
        }
    }
    return best_object;
}

// @address 0x54e000 ?calculate_dynamic_areas@@YAXJPAUs_tag_block@@M@Z
void calculate_dynamic_areas(long squad_index, s_tag_block *tag_block, float falloff)
{
    squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_index);
    const s_task *task = squad_get_task(squad);
    const bool opposing = task && squad_task_uses_opposing_areas(*squad, *task);
    squads_dynamic_area_candidate candidates[k_maximum_dynamic_area_candidates];
    long count = squad_get_dynamic_area_candidates(squad_index, squad, tag_block, opposing, candidates);
    squad->num_dynamic_areas = 0;
    if (count == 0)
        return;

    const float z_clamp = !opposing && task && task->follow_mode == 1 ? task->follow_z_clamp : 0.0f;
    if (opposing) {
        squad->follow_object_index = NONE;
        squads_select_opposing_areas(*squad, *task, candidates, count);
    } else {
        squad->follow_object_index = squads_find_follow_player(*squad);
        if (squad->follow_object_index != NONE) {
            real_point3d position;
            const real_point3d *origin = object_get_origin(squad->follow_object_index, &position);
            squad_select_dynamic_areas(squad, candidates, count, origin, falloff, z_clamp);
        }
    }
    if (squad->num_dynamic_areas == 0)
        squad_select_dynamic_areas(squad, candidates, count, &squad->centroid, 5.0f, z_clamp);
    if (squad->num_dynamic_areas > 0) {
        squad->last_dynamic_area_update_time = game_time_get();
        squad_actor_iterator iterator;
        squad_actor_iterator_new(&iterator, squad_index, false);
        actor_datum *actor = (actor_datum *)squad_actor_iterator_next(&iterator);
        if (actor) {
            do {
                firing_position_ref current = actor->firing_position_reference;
                bool keep = false;
                if (!fp_ref_equals(current, FP_REF_NONE)) {
                    if ((current.block & 0x8000) == 0 && !fp_ref_equals(current, FP_REF_CURRENT)) {
                        firing_position_definition *definition = firing_position_ref_get_definition(current);
                        if (definition) {
                            for (short i = 0; i < squad->num_dynamic_areas; i++) {
                                if (squad->dynamic_areas[i].zone_index == current.block &&
                                    squad->dynamic_areas[i].area_index == definition->area) {
                                    keep = true;
                                    break;
                                }
                            }
                        } else {
                            keep = false;
                        }
                    }
                }
                if (!keep) {
                    actor_set_current_firing_position(iterator.index, FP_REF_NONE.value);
                    actor->search_active = 0;
                    actor->path_refresh_pending = true;
                }
                actor = (actor_datum *)squad_actor_iterator_next(&iterator);
            } while (actor);
        }
    }
}

// ODST 0x824d61c0 and the refresh branches of 0x824d4ee0/0x824e8f70.
void squad_update_dynamic_areas(long squad_index, bool task_changed)
{
    squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_index);
    s_task *task = squad_get_task(squad);
    if (task_changed)
        squad->follow_object_index = NONE;
    if (!task || (!squad_task_uses_opposing_areas(*squad, *task) && task->follow_mode != 1)) {
        squad->follow_object_index = NONE;
        squad->flags &= ~k_squad_dynamic_areas_flag;
        return;
    }
    if (!task_changed && squad->last_dynamic_area_update_time != NONE &&
        game_ticks_to_seconds((float)(game_time_get() - squad->last_dynamic_area_update_time)) <= 2.0f)
        return;

    calculate_dynamic_areas(squad_index, &task->areas, task->distance);
    if (squad->num_dynamic_areas > 0)
        squad->flags |= k_squad_dynamic_areas_flag;
    else
        squad->flags &= ~k_squad_dynamic_areas_flag;
}

static __forceinline long squads_update_seconds_to_ticks_round(float seconds)
{
    return (long)((float)game_time_globals->ticks_per_second * seconds + 0.5f);
}
static __forceinline long squads_update_half_second_to_ticks_round(void)
{
    float prod = (float)game_time_globals->ticks_per_second * 0.5f;
    return (long)(prod + 0.5f);
}
static __forceinline void squads_update_groups_begin(s_squads_update_iterator *iterator)
{
    if (ai_globals->enabled) {
        iterator->iterator.data = (s_data_array *)g_ai_squad_group_data;
        iterator->iterator.absolute_index = -1;
        iterator->iterator.index = -1;
    }
}
static __forceinline void *squads_update_groups_next(s_squads_update_iterator *iterator)
{
    void *result = 0;
    if (ai_globals->enabled) {
        iterator->datum = data_iterator_next(&iterator->iterator);
        if (iterator->datum) result = iterator->datum;
        iterator->index = iterator->iterator.index;
    }
    return result;
}
static __forceinline void squads_update_squads_begin(s_squads_update_iterator *iterator)
{
    if (ai_globals->enabled) {
        iterator->iterator.data = (s_data_array *)squad_data;
        iterator->iterator.absolute_index = -1;
        iterator->iterator.index = -1;
    }
}
static __forceinline void *squads_update_squads_next(s_squads_update_iterator *iterator)
{
    void *result = 0;
    if (ai_globals->enabled) {
        iterator->datum = data_iterator_next(&iterator->iterator);
        if (iterator->datum) result = iterator->datum;
        iterator->index = (unsigned short)iterator->iterator.index;
    }
    return result;
}
static __forceinline void squad_groups_test_activation(s_squads_update_iterator *iterator)
{
    squads_update_groups_begin(iterator);
    squad_group_datum *group;
    while ((group = (squad_group_datum *)squads_update_groups_next(iterator)) != 0) {
        if (group->parent_index == -1)
            squad_group_test_activation(iterator->index);
    }
}
static __forceinline void squad_groups_update_status(s_squads_update_iterator *iterator)
{
    squads_update_groups_begin(iterator);
    squad_group_datum *group;
    while ((group = (squad_group_datum *)squads_update_groups_next(iterator)) != 0) {
        if (group->parent_index == -1)
            squad_group_update_status(iterator->index);
    }
}

// ODST 0x824d4dd8.
static void squad_update_disengagement(long squad_index, squad_datum *squad)
{
    if (squad->status_level < 3) {
        squad->flags &= ~k_squad_disengaged_flag;
    } else if (!(squad->flags & k_squad_disengaged_flag)) {
        short disengaged = 0;
        squad_actor_iterator iterator;
        squad_actor_iterator_new(&iterator, squad_index, true);
        while (const actor_datum *actor = ::squad_actor_iterator_next(&iterator)) {
            if (actor->target_prop_index != NONE &&
                TEST_BIT(datum_get<prop_ref_datum>(prop_ref_data, actor->target_prop_index)->flags, 5))
                ++disengaged;
        }
        if (disengaged >= (squad->strength + 1) / 2)
            squad->flags |= k_squad_disengaged_flag;
    }
}

// @address 0xa9858 ?squads_update@@YAXXZ
void squads_update(void)
{
    long time = game_time_get();
    long activation_interval = (long)((float)game_time_globals->ticks_per_second + 0.5f);
    long group_interval = squads_update_seconds_to_ticks_round(2.0f);
    long squad_interval = squads_update_half_second_to_ticks_round();
    s_squads_update_iterator iterator;
    if (time % activation_interval == 0) {
        squads_update_dirty_status();
        ai_update_activation();
        squad_groups_test_activation(&iterator);
    }
    if (time % group_interval == 10) {
        squad_groups_update_status(&iterator);
    }
    squads_update_squads_begin(&iterator);
    squad_datum *squad;
    while ((squad = (squad_datum *)squads_update_squads_next(&iterator)) != 0) {
        if (squad->flags & 0x80) {
            if (((unsigned short)iterator.index + time) % squad_interval == 0)
                squad_update_status(iterator.index);
            squad_update_disengagement(iterator.index, squad);
        }
    }
    squads_update_dirty_status();
}



static __forceinline long squads_create_root_object(long object_index)
{
    long root = -1;
    while (object_index != -1) {
        root = object_index;
        object_index = ((vehicle_datum *)object_get_and_verify_type(object_index, 0xffffffff))->object.parent_object_index;
    }
    return root;
}
static __forceinline void squads_create_add_vehicle(long squad_index, long vehicle_index)
{
    squad_datum *squad = &((squad_datum *)squad_data->data)[datum_index_to_absolute_index(squad_index)];
    vehicle_datum *vehicle = ((vehicle_datum *)object_get_and_verify_type(vehicle_index, 2));
    vehicle->vehicle.next_vehicle_index = squad->first_vehicle_index;
    squad->first_vehicle_index = vehicle_index;
}

struct s_squad_spawn {
    actor_starting_location_definition location;
    short team_index;
    short point_index;
    short formation_index;
    short formation_slot_index;
};

// ODST 0x824d1ce8 + 0x824d15f0: difficulty mask, plus Firefight round/set bounds when in survival mode.
static bool squad_spawn_conditions_met(const s_odst_spawn_conditions &conditions)
{
    if (conditions.difficulty_mask && (conditions.difficulty_mask & (1 << game_difficulty_level_get())) == 0)
        return false;
    bool survival = game_globals && (game_globals->initializing || game_globals->map_active) &&
        game_globals->options.game_mode == 1 && game_globals->options.survival_mode_enabled;
    if (survival && g_survival_mode_globals) {
        short round = g_survival_mode_globals->round;
        short set = g_survival_mode_globals->set;
        bool round_valid = !(conditions.round_range[0] > 0 || conditions.round_range[1] > 0) ||
            (round >= conditions.round_range[0] && round <= conditions.round_range[1]);
        bool set_valid = (conditions.set_range[0] == 0 && conditions.set_range[1] == 0) ||
            (set >= conditions.set_range[0] && set <= conditions.set_range[1]);
        if (!round_valid || !set_valid)
            return false;
    }
    return true;
}

static short fireteam_choose_palette(const c_typed_tag_block<s_odst_fireteam_choice> &choices)
{
    long total = 0;
    for (long i = 0; i < choices.count(); ++i)
        if (squad_spawn_conditions_met(choices[i].conditions))
            total += choices[i].chance;
    if (total <= 0)
        return -1;
    long choice = squads_fire_team_random_range(0, total);
    for (long i = 0; i < choices.count(); ++i) {
        if (squad_spawn_conditions_met(choices[i].conditions)) {
            choice -= choices[i].chance;
            if (choice < 0)
                return choices[i].palette_index;
        }
    }
    return -1;
}

// ODST 0x824d36e0 resolves a transient record. Never pass a cache spawn point
// to actor_place: the two layouts and their palette fields differ.
static void resolve_squad_spawn(s_squad_spawn &spawn, const s_odst_designer_fireteam &team,
    const s_odst_spawn_formation *formation, const s_odst_spawn_point *point)
{
    actor_starting_location_definition &location = spawn.location;
    starting_location_new(&location);
    const s_odst_spawn_pose &pose = point ? point->pose : formation->pose;
    location.position = pose.position;
    location.facing = pose.facing;
    location.roll = pose.roll;
    location.grenade_type = team.grenade_type;
    location.vehicle_type = team.vehicle_type;
    location.vehicle_variant = team.vehicle_variant;
    if (formation) {
        location.initial_movement_distance = formation->movement_distance;
        location.movement_mode = formation->movement_mode;
        location.script_index = formation->script_index;
        location.activity_name = formation->activity;
        location.activity_variant = formation->point_set;
        if (formation->point_set != NONE)
            location.activity_patrol_source = _activity_patrol_source_formation;
    }
    if (team.command_script_index != -1)
        location.script_index = team.command_script_index;
    if (team.point_set_index != NONE) {
        location.activity_variant = team.point_set_index;
        location.activity_patrol_source = _activity_patrol_source_fireteam;
    }
    if (team.activity_name)
        location.activity_name = team.activity_name;
    if (point) {
        location.starting_location_name = point->name;
        location.initial_movement_mode = point->flags;
        location.initial_state = point->swarm_count;
        location.seat_type = point->seat;
        location.actor_variant = point->actor_variant;
        location.initial_movement_distance = point->movement_distance;
        location.emitter_palette_index = point->emitter;
        location.giant_index = point->giant;
        location.biped_index = point->biped;
        if (point->movement_mode)
            location.movement_mode = point->movement_mode;
        if (point->vehicle != -1)
            location.vehicle_type = point->vehicle;
        if (point->vehicle_variant)
            location.vehicle_variant = point->vehicle_variant;
        if (point->grenades != -1)
            location.grenade_type = point->grenades;
        if (point->script_index != -1)
            location.script_index = point->script_index;
        if (point->point_set != NONE) {
            location.activity_variant = point->point_set;
            location.activity_patrol_source = _activity_patrol_source_spawn_point;
        }
        if (point->activity)
            location.activity_name = point->activity;
    }
    location.character = point && point->character != -1 ? point->character : fireteam_choose_palette(team.characters);
    location.primary_weapon = point && point->primary_weapon != -1 ? point->primary_weapon : fireteam_choose_palette(team.primary_weapons);
    location.secondary_weapon = point && point->secondary_weapon != -1 ? point->secondary_weapon : fireteam_choose_palette(team.secondary_weapons);
    location.equipment_palette_index = point && point->equipment != -1 ? point->equipment : fireteam_choose_palette(team.equipment);
}

// ODST 0x824d3188 consumes the resolved placements for the entire squad. Seats
// on vehicles placed by an earlier fireteam remain available to later actors.
static short fire_team_create(long squad_index, const s_squad_placement_request &placement_request,
    s_squad_spawn *spawns, short count)
{
    squad_datum *squad = DATUM_GET_ABSOLUTE(squad_data, squad_datum, squad_index);
    const s_odst_squad_definition *definition = &((const s_odst_squad_definition *)global_scenario->squads.address)[datum_index_to_absolute_index(squad_index)];
    long first_vehicle_index = -1;
    short objective_index = squad->flags & 4 ? squad->objective_index : -1;
    short task_index = squad->flags & 4 ? squad->task_index : -1;
    short placed_count = 0;
    bool force = (placement_request.flags & 1) != 0;
    bool collect = (placement_request.flags & 2) != 0;
    bool created_by_script = (placement_request.flags & 4) != 0;
    for (short i = 0; i < count; ++i) {
        short fire_team_index = spawns[i].team_index;
        short starting_location_index = spawns[i].point_index;
        actor_starting_location_definition *location = &spawns[i].location;
        long emitter_index = -1;
        bool emitted = false;
        if (location->emitter_palette_index != -1) {
            emitter_index = emitter_index_get_runtime_object_index(location->emitter_palette_index);
            if (!force && emitter_index != -1) {
                squads_action_request request;
                request.type = _action_emit_ai;
                request.emit_ai.squad_index = (short)squad_index;
                request.emit_ai.spawn_index = fire_team_index;
                request.emit_ai.location_index = starting_location_index;
                if (action_submit(emitter_index, &request))
                    emitted = true;
            }
        }
        if (!emitted) {
            long vehicle_index = -1;
            short vehicle_seat_index = -1;
            scenario *scenario_data = global_scenario_get();
            ++placed_count;
            long vehicle_type = location->vehicle_type;
            if (vehicle_type >= 0 && vehicle_type < scenario_data->vehicle_palette.count && location->seat_type != 7) {
                vehicle_index = squad_placement_find_vehicle((short)vehicle_type, location->seat_type, first_vehicle_index, &vehicle_seat_index);
                if (vehicle_index == -1) {
                    const scenario_object_palette_entry *vehicle_definition =
                        &((const scenario_object_palette_entry *)scenario_data->vehicle_palette.address)[vehicle_type];
                    object_placement_data placement;
                    object_placement_data_new(&placement, vehicle_definition->object.index, -1, 0);
                    ai_point_get_position(&location->position, &placement.position);
                    vectors3d_from_euler_angles2d(&placement.forward, &placement.up, &location->facing);
                    placement.model_variant_index = location->vehicle_variant;
                    placement.multiplayer_cinematic_object = created_by_script;
                    vehicle_index = object_new(&placement);
                    vehicle_seat_index = -1;
                    if (vehicle_index != -1) {
                        vehicle_datum *vehicle = ((vehicle_datum *)object_get_and_verify_type(vehicle_index, 2));
                        vehicle->vehicle.squad_index = squad_index;
                        vehicle->vehicle.next_vehicle_index = first_vehicle_index;
                        vehicle->vehicle.starting_location_name = location->starting_location_name;
                        first_vehicle_index = vehicle_index;
                        if (squad->team == 0) {
                            short team = ((unit_definition *)tag_get('unit', vehicle->object.definition_index))->default_team;
                            if (team != 0)
                                squad->team = (signed char)team;
                        } else {
                            vehicle->unit.team = static_cast<e_game_team>(squad->team);
                        }
                        simulation_action_object_create(vehicle_index);
                        if (location->seat_type != 6) {
                            long selected_vehicle = -1;
                            vehicle_seat_index = squad_placement_find_seat(vehicle_index, location->seat_type, &selected_vehicle, 0);
                            if (vehicle_seat_index != -1)
                                vehicle_index = selected_vehicle;
                        }
                        if (location->initial_movement_mode & (1 << 5))
                            vehicle->unit.unit_flags |= 0x40000000;
                    }
                }
                if (vehicle_index != -1) {
                    vehicle_datum *vehicle = ((vehicle_datum *)object_get_and_verify_type(vehicle_index, 2));
                    if (location->initial_movement_mode & (1 << 4)) {
                        long root_index = squads_create_root_object(vehicle_index);
                        if (root_index != -1 && ((1 << ((s_object_header *)object_header_data->data)
                            [datum_index_to_absolute_index(root_index)].object_type) & 0x1003))
                            ((vehicle_datum *)object_get_and_verify_type(root_index, 0x1003))->unit.flags400 |= 2;
                        else
                            vehicle->unit.flags400 |= 2;
                    }
                    if ((long)definition->flags & (1 << 5))
                        vehicle->unit.unit_flags |= 0x1000;
                }
            }
            if (location->seat_type != 6) {
                long character = squad_character_tag(location->character);
                long actor_index = -1;
                if (character != -1) {
                    if (collect)
                        objects_garbage_collection();
                    actor_index = actor_place(character, (short)squad_index, fire_team_index, location, 1 | (created_by_script ? 2 : 0));
                }
                if (actor_index != -1) {
                    squad_set_actor_starting_location(actor_index, (short)squad_index, fire_team_index, starting_location_index);
                    DATUM_GET_ABSOLUTE(actor_data, actor_datum, actor_index)->starting_formation_index = spawns[i].formation_index;
                    squad->count++;
                    if (objective_index != -1) {
                        if (task_index != -1) {
                            s_objective *objective = &(
                                (s_objective *)global_scenario_get()->objectives.address)[objective_index];
                            s_task *task = &((s_task *)objective->tasks.address)[task_index];
                            actor_handle_task_change(actor_index, task);
                        } else {
                            actor_handle_change_internal(actor_index, false, false);
                        }
                    }
                    if (vehicle_index != -1 && vehicle_seat_index != -1) {
                        actor_datum *actor = &((actor_datum *)actor_data->data)[datum_index_to_absolute_index(actor_index)];
                        squads_action_request request;
                        request.type = _action_vehicle_enter;
                        request.seat.parent_index = vehicle_index;
                        request.seat.seat_index = vehicle_seat_index;
                        request.flag_a = true;
                        request.flag_b = false;
                        if (action_submit(actor->unit_index, &request)) {
                            vehicle_datum *vehicle = ((vehicle_datum *)object_get_and_verify_type(vehicle_index, 2));
                            long root_vehicle_index = ai_get_root_vehicle(vehicle_index);
                            vehicle->unit.team = static_cast<e_game_team>(actor->team);
                            actor_attach_to_vehicle(actor_index, root_vehicle_index, true);
                            actor_attach_to_seat(actor_index, vehicle_index, vehicle_seat_index, 0.0f, true);
                        }
                    }
                    if (location->script_index != -1)
                        cs_attach_command_script(actor_index, location->script_index, -1);
                }
            }
        }
    }
    if (first_vehicle_index != -1) {
        long vehicle_index = first_vehicle_index;
        while (vehicle_index != -1) {
            long index = vehicle_index;
            vehicle_datum *vehicle = ((vehicle_datum *)object_get_and_verify_type(index, 2));
            vehicle_index = vehicle->vehicle.next_vehicle_index;
            squads_create_add_vehicle(squad_index, index);
        }
    }
    return placed_count;
}

// ODST squad_create assigns leader-only formation positions to actors of the
// highest rank when multiple ranks are present. Authored points keep their pose.
static void position_squad_formation(s_squad_formation_runtime &runtime, short count, s_squad_spawn *spawns)
{
    short ranks[256];
    short minimum = 32767;
    short maximum = 0;
    for (short i = 0; i < count; ++i) {
        ranks[i] = NONE;
        if (spawns[i].point_index != NONE)
            continue;
        long character = squad_character_tag(spawns[i].location.character);
        if (character == NONE)
            continue;
        const character_general_properties *general = character_definition_general_properties_get(character);
        if (general) {
            ranks[i] = general->rank;
            minimum = MIN(minimum, general->rank);
            maximum = MAX(maximum, general->rank);
        }
    }
    for (short i = 0; i < count; ++i) {
        if (spawns[i].point_index == NONE && squad_character_tag(spawns[i].location.character) != NONE) {
            bool leader = maximum > 0 && maximum > minimum && ranks[i] == maximum;
            spawns[i].formation_slot_index = squad_formation_reserve_slot(runtime, leader);
        }
    }

    for (short i = 0; i < count; ++i) {
        short slot = spawns[i].formation_slot_index;
        if (slot != NONE)
            squad_formation_set_location(spawns[i].location.position, squad_formation_get_slot(runtime, slot));
    }
}

// ODST 0x824d26f8. Spawn points and formations belong to the squad, while
// counts and weighted palette choices belong to each designer fireteam.
void squad_create(long squad_index, const s_squad_placement_request &request)
{
    long index = datum_index_to_absolute_index(squad_index);
    if (!ai_globals->enabled || index < 0 || index >= global_scenario->squads.count)
        return;
    const s_odst_squad_definition &squad = ((const s_odst_squad_definition *)global_scenario->squads.address)[index];
    short team_count = squad.designer_fireteams.count() < 10 ? squad.designer_fireteams.count() : 10;
    short counts[10] = {};
    short formation_index = request.formation_index;
    short point_index = request.spawn_point_index;
    if (point_index != -1) {
        if (point_index < 0 || point_index >= squad.spawn_points.count())
            return;
        const s_odst_spawn_point &point = squad.spawn_points[point_index];
        if (point.fireteam_index < 0 || point.fireteam_index >= team_count ||
            (!(request.flags & 1) && point.emitter != -1 && !squad_point_is_usable(point)))
            return;
        counts[point.fireteam_index] = 1;
    } else {
        short weights[10] = {};
        short remaining[10];
        short total = 0;
        for (short i = 0; i < team_count; ++i) {
            const s_odst_designer_fireteam &team = squad.designer_fireteams[i];
            if ((request.fireteam_index == -1 || request.fireteam_index == i) && squad_spawn_conditions_met(team.conditions))
                weights[i] = team.spawn_count;
            total += weights[i];
            remaining[i] = weights[i];
            if (request.count == -1)
                counts[i] = weights[i];
        }
        short available = total;
        for (short n = 0; total > 0 && n < request.count && n < 256; ++n) {
            short choice = squads_fire_team_random_range(0, available > 0 ? available : total);
            for (short i = 0; i < team_count; ++i) {
                choice -= available > 0 ? remaining[i] : weights[i];
                if (choice < 0) {
                    ++counts[i];
                    if (available > 0) {
                        --remaining[i];
                        --available;
                    }
                    break;
                }
            }
        }
        if (formation_index == -1) {
            short formations[8];
            short n = 0;
            for (short i = 0; i < squad.spawn_formations.count() && n < 8; ++i)
                if (squad_spawn_conditions_met(squad.spawn_formations[i].conditions))
                    formations[n++] = i;
            if (n > 0)
                formation_index = formations[squads_fire_team_random_range(0, n)];
        }
    }
    if (formation_index < -1 || formation_index >= squad.spawn_formations.count())
        return;
    const s_odst_spawn_formation *formation = formation_index == -1 ? 0 : &squad.spawn_formations[formation_index];
    s_squad_formation_runtime formation_runtime;
    bool has_formation_slots = formation && point_index == NONE && squad_formation_initialize(formation_runtime, *formation);
    s_squad_spawn spawns[256];
    short spawn_count = 0;
    for (short i = 0; i < team_count && spawn_count < 256; ++i) {
        if (counts[i] <= 0)
            continue;
        short candidates[128], priorities[128];
        short candidate_count = 0;
        if (point_index != -1) {
            candidates[0] = point_index;
            priorities[0] = 0;
            candidate_count = 1;
        } else {
            for (short j = 0; j < squad.spawn_points.count() && candidate_count < 128; ++j) {
                const s_odst_spawn_point &point = squad.spawn_points[j];
                if (point.fireteam_index == i && squad_spawn_conditions_met(point.conditions) && squad_point_is_usable(point)) {
                    candidates[candidate_count] = j;
                    priorities[candidate_count++] = point.seat + ((point.flags & 4) ? 100 : 0);
                }
            }
        }
        bool used[128] = {};
        short unused = candidate_count;
        for (short j = 0; j < counts[i] && spawn_count < 256; ++j) {
            if (!candidate_count && !formation)
                break;
            short selected = -1;
            if (unused || !formation) {
                if (!unused) {
                    unused = candidate_count;
                    memset(used, 0, sizeof(used));
                }
                short best = -32768, tied = 0;
                for (short k = 0; k < candidate_count; ++k) {
                    if (!used[k] && priorities[k] > best) {
                        best = priorities[k];
                        tied = 0;
                    }
                    if (!used[k] && priorities[k] == best)
                        ++tied;
                }
                short choice = squads_fire_team_random_range(0, tied);
                for (short k = 0; k < candidate_count; ++k) {
                    if (!used[k] && priorities[k] == best && choice-- == 0) {
                        selected = candidates[k];
                        used[k] = true;
                        --unused;
                        break;
                    }
                }
            }
            s_squad_spawn &spawn = spawns[spawn_count++];
            spawn.team_index = i;
            spawn.point_index = selected;
            spawn.formation_index = formation_index;
            spawn.formation_slot_index = NONE;
            resolve_squad_spawn(spawn, squad.designer_fireteams[i], formation, selected == -1 ? 0 : &squad.spawn_points[selected]);
            if ((request.flags & 1) && spawn.location.emitter_palette_index != -1) {
                long emitter = emitter_index_get_runtime_object_index(spawn.location.emitter_palette_index);
                object_marker marker;
                if (emitter != -1 && object_get_markers_by_string_id(emitter, 658, &marker, 1) > 0) {
                    s_cluster_reference cluster = scenario_cluster_reference_from_point(&marker.matrix.position);
                    spawn.location.position.set(&marker.matrix.position, NONE, cluster.bsp_index);
                    euler_angles2d_from_vector3d(&spawn.location.facing, &marker.matrix.forward);
                    spawn.location.roll = 0;
                }
            }
        }
    }
    if (has_formation_slots)
        position_squad_formation(formation_runtime, spawn_count, spawns);
    if (fire_team_create(squad_index, request, spawns, spawn_count) > 0)
        ai_handle_squad_placement(squad_index);
}

void squad_create(long squad_index, short fire_team_index, short location_index, short count,
    bool force, bool collect, bool created_by_script)
{
    s_squad_placement_request request = { fire_team_index, location_index, -1, count,
        (unsigned short)((force ? 1 : 0) | (collect ? 2 : 0) | (created_by_script ? 4 : 0)) };
    squad_create(squad_index, request);
}

t_restricted_allocation_manager<1, static_cast<void (*)(void *)>(0), static_cast<void (*)(void *)>(0), &__tls_set_g_squad_data_allocator> g_ai_squads_allocator;
t_restricted_allocation_manager<1, static_cast<void (*)(void *)>(0), static_cast<void (*)(void *)>(0),
    &__tls_set_g_squad_group_data_allocator> g_ai_squad_group_allocator;
