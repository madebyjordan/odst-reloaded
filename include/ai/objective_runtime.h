#ifndef AI_OBJECTIVE_RUNTIME_H
#define AI_OBJECTIVE_RUNTIME_H

#include <stddef.h>

#include "math/real_math_types.h"
#include "memory/data_types.h"
#include "cseries/cseries_wrapped.h"
#include "ai/task_group_types.h"

enum e_task_record_flags
{
    _task_record_active_latched = 0,
    _task_record_exhausted = 1,
    _task_record_broken = 2,
    _task_record_script_executed = 3,
    _task_record_script_pending = 4,
    _task_record_activated = 5,
    _task_record_occupied = 6,
    _task_record_dialogue_spoken = 7,
    _task_record_dialogue_pending = 8,
    _task_record_kung_fu_deactivated = 9,
    _task_record_search_requested = 10,
    _task_record_engage_allowed = 11, // The port's AI dialogue and actors still test this bit directly.
    _task_record_search_allowed = 12
};

// Runtime records, distinct from the scenario s_objective and s_task tag data.
// The PC objective record keeps its 10-byte layout. Task records use ODST's 64-byte layout.
struct s_objective_record
{
    unsigned short identifier;
    short first_task;
    short first_squad_index;
    short first_unassigned_squad_index;
    bool changed;
    bool patrol_disallowed;
};

struct s_task_record
{
    long leader;
    short deaths;
    short lowest_rank;
    short highest_rank;
    c_flags_no_init<e_task_record_flags, short, 13> flags;
    long break_time;
    long last_search_time; // behavior search cooldown.
    long engage_time;
    long grenade_time;
    short count;
    short body_count;
    long exhaustion_release_time; // task_exhaust (0x824e9a18) stores it. Squads stay until then (0x824e5724).
    long start_time;              // first entry. finalize_task_change (0x824e9268) stamps the task and its ancestors.
    real_point3d position;
    bool position_valid;
    short kung_fu_deactivation_timer;
    s_task_group group;
};

#if defined(_M_PPCBE) || defined(_XBOX)
static_assert(sizeof(s_objective_record) == 10 && offsetof(s_objective_record, changed) == 8 &&
    offsetof(s_objective_record, patrol_disallowed) == 9, "native objective record layout");
static_assert(sizeof(s_task_record) == 0x40 && offsetof(s_task_record, flags) == 0xa &&
    offsetof(s_task_record, count) == 0x1c && offsetof(s_task_record, exhaustion_release_time) == 0x20 &&
    offsetof(s_task_record, start_time) == 0x24 && offsetof(s_task_record, position) == 0x28 &&
    offsetof(s_task_record, position_valid) == 0x34 && offsetof(s_task_record, kung_fu_deactivation_timer) == 0x36 &&
    offsetof(s_task_record, group) == 0x38, "ODST task record layout (0x824e4020)");
#endif

#endif // AI_OBJECTIVE_RUNTIME_H
