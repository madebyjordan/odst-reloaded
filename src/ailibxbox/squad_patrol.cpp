// ODST squad patrols. Complete retail port of squad_patrol.obj (0x824f0920-0x824f31b0).
#include <xtl.h>
#include <math.h>
#include <string.h>
#include "ai/squad_patrol.h"
#include "ai/odst_ai_scripting.h"
#include "ai/actor_datum.h"
#include "ai/actor_globals.h"
#include "ai/actor_moving_functions.h"
#include "ai/actors.h"
#include "ai/ai_point3d.h"
#include "ai/ai_reference_frame.h"
#include "ai/firing_position_ref.h"
#include "ai/objective_runtime.h"
#include "ai/objective_storage.h"
#include "ai/objectives.h"
#include "ai/path_types.h"
#include "ai/sector_ref.h"
#include "ai/squad_data.h"
#include "ai/squad_iterator_types.h"
#include "ai/squad_types.h"
#include "ai/squads.h"
#include "cache/restricted_allocation_manager_inline.h"
#include "game/game_globals.h"
#include "game/game_time_inline.h"
#include "game/odst_tls_globals.h"
#include "math/random_math.h"
#include "math/real_math.h"
#include "memory/data.h"
#include "memory/data_absolute_index.h"
#include "memory/tls_globals.h"
#include "scenario/scenario.h"
#include "scenario/scenario_tag.h"

namespace {
static inline float patrol_random()
{
    return _real_random(TLS_RANDOM_SEED);
}
static const float k_patrol_real_max = 3.4028234663852886e38f;
struct patrol_squad { short squad, pad; };
struct patrol_point { short objective, pad; float hold, search, pause, cooldown; };
struct patrol_waypoint {
    c_ai_point3d point;
    c_sector_ref sector;
};
struct patrol_transition { short from, to; s_tag_block waypoints; };
struct patrol_definition {
    long name;
    s_tag_block squads, points, transitions;
    short editor_folder, pad;
};
enum { k_patrol_points = 48, k_patrol_squads = 64, k_patrol_history = 4, k_patrol_max_actors = 256 };

// Retail 0x824f0968-0x824f09a8: 24-byte member record inside squad_patrol_datum (+0xc4).
struct patrol_member {
    short point;              // +0x00
    short phase;              // +0x02
    long phase_start;         // +0x04
    long arrival;             // +0x08
    bool checked_continue;    // +0x0c
    unsigned char pad_0d;     // +0x0d
    short history_count;      // +0x0e
    short history[k_patrol_history]; // +0x10..+0x17
};
struct patrol_runtime {
    s_datum_header header;
    short flags;
    long available_at[k_patrol_points];
    patrol_member members[k_patrol_squads];
};
static_assert(sizeof(patrol_definition) == 0x2c && sizeof(patrol_point) == 0x14 &&
    sizeof(patrol_transition) == 0x10 && sizeof(patrol_waypoint) == 0x14, "ODST scenario squad patrol blocks");
static_assert(sizeof(patrol_member) == 0x18 && offsetof(patrol_runtime, members) == 0xc4 &&
    sizeof(patrol_runtime) == sizeof(squad_patrol_datum), "ODST squad patrol runtime");

// Sidecar for ODST's per-actor patrol state. Retail stores the waypoint fields at actor_datum +0x348..+0x34f.
struct s_actor_patrol_state {
    short patrol_index;
    short transition_index;
    short waypoint_index;
    unsigned short flags; // bit 0: reverse
    short isolation_ticks;
    bool arrived;
    bool clump_stopped;
};
s_actor_patrol_state g_actor_patrol_state[k_patrol_max_actors];

struct patrol_candidate {
    long point_index;
    long objective_index;
    real_point3d position;
    real_vector3d direction;
    long transition_index;
    bool reverse;
    bool excluded;
};

s_actor_patrol_state *actor_patrol_state_get(long actor_index)
{
    if (actor_index == NONE)
        return 0;
    long abs_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(actor_index);
    if (abs_index < 0 || abs_index >= k_patrol_max_actors)
        return 0;
    return &g_actor_patrol_state[abs_index];
}

void actor_patrol_waypoint_reset(s_actor_patrol_state *state)
{
    state->patrol_index = NONE;
    state->transition_index = NONE;
    state->waypoint_index = NONE;
    state->flags = 0;
}

void actor_patrol_state_reset(s_actor_patrol_state *state)
{
    actor_patrol_waypoint_reset(state);
    state->isolation_ticks = NONE;
    state->arrived = false;
    state->clump_stopped = false;
}

s_objective_record *patrol_objective(short index)
{
    if (!g_objectives_data || !g_objectives_data->valid || index < 0 || index >= g_objectives_data->first_unallocated)
        return 0;
    return &((s_objective_record *)g_objectives_data->data)[index];
}

const patrol_definition &definition_at(long index)
{
    return ((const patrol_definition *)global_scenario->squad_patrols.address)[index];
}

const patrol_point &point_at(const patrol_definition &definition, short index)
{
    return ((const patrol_point *)definition.points.address)[index];
}

bool point_allowed(const patrol_point &point)
{
    const s_objective_record *objective = patrol_objective(point.objective);
    return objective && !objective->patrol_disallowed;
}

// Retail 0x822f4998: squared 2D distance from point to segment [seg_start, seg_start + seg_delta].
float distance_squared_point_to_line_segment_2d(const real_point3d *point, const real_point3d *seg_start, const real_vector3d *seg_delta)
{
    float len_sq = seg_delta->i * seg_delta->i + seg_delta->j * seg_delta->j;
    if (len_sq <= 0.0001f) {
        float dx = seg_start->x - point->x;
        float dy = seg_start->y - point->y;
        return dx * dx + dy * dy;
    }
    float px = point->x - seg_start->x;
    float py = point->y - seg_start->y;
    float t = (seg_delta->i * px + seg_delta->j * py) / len_sq;
    if (t < 0.0f)
        t = 0.0f;
    else if (t > 1.0f)
        t = 1.0f;
    float rx = px - seg_delta->i * t;
    float ry = py - seg_delta->j * t;
    return rx * rx + ry * ry;
}

// Retail 0x824d53b0: distance from actor to its nearest squadmate (FLT_MAX if alone).
float actor_distance_to_nearest_squadmate(long actor_index)
{
    actor_datum *self = datum_get<actor_datum>(actor_data, actor_index);
    if (self->squad_index == NONE)
        return k_patrol_real_max;
    float best_sq = k_patrol_real_max;
    squad_actor_iterator it;
    squad_actor_iterator_new(&it, self->squad_index, false);
    while (actor_datum *other = squad_actor_iterator_next(&it)) {
        if (other == self)
            continue;
        float dx = other->position.body.x - self->position.body.x;
        float dy = other->position.body.y - self->position.body.y;
        float dz = other->position.body.z - self->position.body.z;
        float d2 = dx * dx + dy * dy + dz * dz;
        if (d2 < best_sq)
            best_sq = d2;
    }
    return best_sq > 0.0f ? sqrtf(best_sq) : 0.0f;
}

// Retail 0x824f09f0: any active squad actor is approaching its firing position (< 3.0 world units) and none has arrived yet.
bool squad_patrol_squad_approaching_point(short squad_index)
{
    bool approaching = false;
    squad_actor_iterator it;
    squad_actor_iterator_new(&it, squad_index, true);
    while (squad_actor_iterator_next(&it)) {
        s_actor_patrol_state *state = actor_patrol_state_get(it.index);
        if (state && state->arrived)
            return false;
        actor_datum *actor = datum_get<actor_datum>(actor_data, it.index);
        if (actor->path.valid && actor->path_state == 1 &&
            actor_moving_to_valid_firing_position(it.index) &&
            actor_path_distance_remaining(it.index, NONE) < 3.0f) {
            approaching = true;
        }
    }
    return approaching;
}

// Retail 0x824d4ce0: clear per-actor patrol arrival flag when advancing phase.
void squad_reset_patrol_arrival(short squad_index)
{
    squad_actor_iterator it;
    squad_actor_iterator_new(&it, squad_index, true);
    while (squad_actor_iterator_next(&it)) {
        if (s_actor_patrol_state *state = actor_patrol_state_get(it.index))
            state->arrived = false;
    }
}

// Retail 0x824f0cd8: erase straggler actors that fall far behind their squad during travel/pause.
void squad_patrol_check_isolation(long patrol_index, long ordinal)
{
    const patrol_definition &definition = definition_at(patrol_index);
    const patrol_runtime &patrol = *datum_get<patrol_runtime>(g_squad_patrol_data, patrol_index);
    const patrol_member &member = patrol.members[ordinal];
    if (member.phase != _patrol_travel && member.phase != _patrol_pause)
        return;
    const patrol_squad *squads = (const patrol_squad *)definition.squads.address;
    short squad_index = squads[ordinal].squad;
    if (squad_index < 0 || squad_index >= squad_data->first_unallocated)
        return;
    float isolation_distance = 7.0f;
    float isolation_time = 15.0f;
    const s_ai_globals_definition *settings = game_globals_get_ai_globals(global_game_globals);
    if (settings && settings->squad_patrolling.patrol_isolation_distance > 0.0f &&
        settings->squad_patrolling.patrol_isolation_time > 0.0f) {
        isolation_distance = settings->squad_patrolling.patrol_isolation_distance;
        isolation_time = settings->squad_patrolling.patrol_isolation_time;
    }
    long max_ticks = game_seconds_to_ticks_round(isolation_time);
    squad_actor_iterator it;
    squad_actor_iterator_new(&it, squad_index, false);
    while (squad_actor_iterator_next(&it)) {
        long actor_index = it.index;
        s_actor_patrol_state *state = actor_patrol_state_get(actor_index);
        if (!state)
            continue;
        bool isolated = !state->arrived && actor_distance_to_nearest_squadmate(actor_index) > isolation_distance;
        if (isolated) {
            if (state->isolation_ticks == NONE) {
                state->isolation_ticks = 0;
            } else if (state->isolation_ticks < 0x7fff) {
                ++state->isolation_ticks;
                if (state->isolation_ticks > max_ticks)
                    actor_erase(actor_index, false);
            }
        } else {
            state->isolation_ticks = NONE;
        }
    }
}

// Retail 0x824f1810: build candidate points (connected transitions when at a valid point and !force_all, else all points).
long build_candidates(long patrol_index, short current_point, patrol_candidate *candidates, bool force_all, bool *used_transitions)
{
    const patrol_definition &definition = definition_at(patrol_index);
    long count = 0;
    if (used_transitions)
        *used_transitions = false;

    if (!force_all && current_point >= 0 && current_point < definition.points.count) {
        real_point3d origin = { 0.0f, 0.0f, 0.0f };
        bool has_origin = objective_get_centroid(point_at(definition, current_point).objective, &origin, true);
        const patrol_transition *edges = (const patrol_transition *)definition.transitions.address;
        for (long i = 0; i < definition.transitions.count && count < 256; ++i) {
            short target = NONE;
            bool reverse = false;
            if (edges[i].from == current_point) {
                target = edges[i].to;
                reverse = false;
            } else if (edges[i].to == current_point) {
                target = edges[i].from;
                reverse = true;
            } else {
                continue;
            }
            if (target < 0 || target >= definition.points.count)
                continue;
            patrol_candidate &cand = candidates[count];
            cand.point_index = target;
            cand.objective_index = point_at(definition, target).objective;
            cand.transition_index = i;
            cand.reverse = reverse;
            cand.excluded = false;
            bool has_target = objective_get_centroid((short)cand.objective_index, &cand.position, true);
            if (!has_target)
                cand.position = has_origin ? origin : real_point3d{ 0.0f, 0.0f, 0.0f };
            cand.direction = real_vector3d{ 0.0f, 0.0f, 0.0f };
            if (has_origin) {
                real_point3d step = cand.position;
                bool has_step = has_target;
                if (edges[i].waypoints.count > 0 && edges[i].waypoints.address) {
                    long wp_index = reverse ? (edges[i].waypoints.count - 1) : 0;
                    const patrol_waypoint *wps = (const patrol_waypoint *)edges[i].waypoints.address;
                    ai_point_get_position(&wps[wp_index].point, &step);
                    has_step = true;
                }
                if (has_step) {
                    cand.direction.i = step.x - origin.x;
                    cand.direction.j = step.y - origin.y;
                    cand.direction.k = 0.0f;
                    normalize3d(&cand.direction);
                }
            }
            ++count;
        }
        if (count > 0) {
            if (used_transitions)
                *used_transitions = true;
            return count;
        }
    }

    // Fallback or initial/force_all: consider all points in the patrol.
    for (short i = 0; i < definition.points.count && i < k_patrol_points && count < 256; ++i) {
        patrol_candidate &cand = candidates[count];
        cand.point_index = i;
        cand.objective_index = point_at(definition, i).objective;
        cand.transition_index = NONE;
        cand.reverse = false;
        cand.excluded = false;
        if (!objective_get_centroid((short)cand.objective_index, &cand.position, true))
            cand.position = real_point3d{ 0.0f, 0.0f, 0.0f };
        cand.direction = real_vector3d{ 0.0f, 0.0f, 0.0f };
        ++count;
    }
    return count;
}

// Retail 0x824f1cb0: score candidates by cooldown, occupancy, distance to squad, visited history, and direction;
// optionally randomize among candidates within 80% of the best score.
bool select_point(long patrol_index, long ordinal, const real_vector3d *desired_dir, unsigned short flags, patrol_candidate *out)
{
    const patrol_definition &definition = definition_at(patrol_index);
    const patrol_runtime &patrol = *datum_get<patrol_runtime>(g_squad_patrol_data, patrol_index);
    const patrol_squad *squads = (const patrol_squad *)definition.squads.address;
    short squad_index = squads[ordinal].squad;
    if (squad_index < 0 || squad_index >= squad_data->first_unallocated)
        return false;
    const squad_datum *squad = datum_get<squad_datum>(squad_data, squad_index);
    if (squad->living_count <= 0)
        return false;

    const patrol_member &member = patrol.members[ordinal];
    patrol_candidate candidates[256];
    float scores[256];
    bool used_transitions = false;
    long count = build_candidates(patrol_index, member.point, candidates, (flags & 0x20) != 0, &used_transitions);
    if (count <= 0)
        return false;
    memset(scores, 0, sizeof(float) * count);

    // Retail 0x824f1d8c: when member has no point yet, clear cooldown (0x01), history (0x10), and random band (0x80).
    if (member.point == NONE)
        flags &= (unsigned short)~0x91;

    // Exclude candidates whose objective disallows patrolling (0x824f1dac).
    for (long i = 0; i < count; ++i) {
        if (!candidates[i].excluded && candidates[i].objective_index != NONE) {
            const s_objective_record *obj = patrol_objective((short)candidates[i].objective_index);
            if (obj && obj->patrol_disallowed)
                candidates[i].excluded = true;
        }
    }

    long now = game_time_get();

    // Bit 0 (0x01): cooldown score (0x824f1e10).
    if (flags & 0x01) {
        for (long i = 0; i < count; ++i) {
            if (candidates[i].excluded)
                continue;
            long pt = candidates[i].point_index;
            long avail = patrol.available_at[pt];
            float cd = point_at(definition, (short)pt).cooldown;
            if (now >= avail || cd <= 0.0f) {
                scores[i] += 50.0f;
            } else {
                float cd_ticks = (float)game_seconds_to_ticks_round(cd);
                float frac = cd_ticks > 0.0f ? (float)(avail - now) / cd_ticks : 0.0f;
                if (frac < 0.0f) frac = 0.0f;
                if (frac > 1.0f) frac = 1.0f;
                scores[i] += (1.0f - frac) * 50.0f;
            }
        }
    }

    // Bit 1 (0x02): unoccupied point bonus (0x824f1f58).
    if (flags & 0x02) {
        bool occupied[k_patrol_points] = {};
        for (long j = 0; j < definition.squads.count && j < k_patrol_squads; ++j) {
            if (j == ordinal)
                continue;
            short pt = patrol.members[j].point;
            if (pt >= 0 && pt < k_patrol_points)
                occupied[pt] = true;
        }
        for (long i = 0; i < count; ++i) {
            if (!candidates[i].excluded && !occupied[candidates[i].point_index])
                scores[i] += 50.0f;
        }
    }

    // Bit 2 (0x04): distance to squad when not using transitions (0x824f21fc).
    if ((flags & 0x04) && !used_transitions) {
        for (long i = 0; i < count; ++i) {
            float dx = squad->centroid.x - candidates[i].position.x;
            float dy = squad->centroid.y - candidates[i].position.y;
            float dist = sqrtf(dx * dx + dy * dy);
            if (dist < 5.0f)
                dist = 5.0f;
            scores[i] += 100.0f / ((dist + 5.0f) * 0.1f);
        }
    }

    // Bit 4 (0x10): not-recently-visited bonus (0x824f22a8).
    if (flags & 0x10) {
        for (long i = 0; i < count; ++i) {
            if (candidates[i].excluded)
                continue;
            bool recent = false;
            for (short h = 0; h < member.history_count && h < k_patrol_history; ++h) {
                if (member.history[h] == (short)candidates[i].point_index) {
                    recent = true;
                    break;
                }
            }
            if (!recent)
                scores[i] += 50.0f;
        }
    }

    // Direction alignment (0x824f2344): dot with desired_dir; if bit 6 (0x40), exclude dot < 0.5.
    if (desired_dir) {
        for (long i = 0; i < count; ++i) {
            float dot = candidates[i].direction.i * desired_dir->i +
                        candidates[i].direction.j * desired_dir->j +
                        candidates[i].direction.k * desired_dir->k;
            if (dot < 0.0f) dot = 0.0f;
            if (dot > 1.0f) dot = 1.0f;
            if ((flags & 0x40) && dot < 0.5f)
                candidates[i].excluded = true;
            else
                scores[i] += dot * 50.0f;
        }
    }

    // Filter current point (bit 3 = 0x08) & invalid objectives, find best score (0x824f2594).
    float best_score = -1.0f;
    long best_index = NONE;
    for (long i = 0; i < count; ++i) {
        if (candidates[i].excluded)
            continue;
        if ((flags & 0x08) && candidates[i].point_index == member.point) {
            candidates[i].excluded = true;
            continue;
        }
        if (candidates[i].objective_index == NONE) {
            candidates[i].excluded = true;
            continue;
        }
        if (scores[i] > best_score) {
            best_score = scores[i];
            best_index = i;
        }
    }
    if (best_index == NONE)
        return false;

    // Bit 7 (0x80): choose uniformly at random among candidates scoring > 80% of best_score (0x824f27e0).
    if (flags & 0x80) {
        float threshold = best_score * 0.8f;
        long top[256];
        long top_count = 0;
        for (long i = 0; i < count; ++i) {
            if (!candidates[i].excluded && scores[i] > threshold)
                top[top_count++] = i;
        }
        if (top_count > 0) {
            long pick = (long)(patrol_random() * (float)top_count);
            if (pick >= top_count)
                pick = top_count - 1;
            best_index = top[pick];
        }
    }

    *out = candidates[best_index];
    return true;
}

// Retail 0x824f2ab0: assign a selected patrol point/transition to a patrol member.
void assign_point(long patrol_index, long ordinal, const patrol_candidate *candidate, short new_phase)
{
    const patrol_definition &definition = definition_at(patrol_index);
    patrol_runtime &patrol = *datum_get<patrol_runtime>(g_squad_patrol_data, patrol_index);
    patrol_member &member = patrol.members[ordinal];
    const patrol_squad *squads = (const patrol_squad *)definition.squads.address;
    short squad_index = squads[ordinal].squad;
    long now = game_time_get();

    short previous_objective = NONE;
    if (member.point >= 0 && member.point < definition.points.count) {
        const patrol_point &prev = point_at(definition, member.point);
        patrol.available_at[member.point] = now + game_seconds_to_ticks_round(prev.cooldown);
        short new_count = member.history_count + 1;
        if (new_count > k_patrol_history)
            new_count = k_patrol_history;
        member.history_count = new_count;
        for (short h = new_count - 1; h > 0; --h)
            member.history[h] = member.history[h - 1];
        member.history[0] = member.point;
        previous_objective = prev.objective;
    }

    short next_point = candidate ? (short)candidate->point_index : NONE;
    member.point = next_point;
    if (next_point == NONE) {
        squad_set_objective(squad_index, NONE, NONE, false);
        member.phase = _patrol_idle;
    } else {
        squad_set_objective(squad_index, point_at(definition, next_point).objective, NONE, false);
        member.phase = new_phase;
    }
    member.phase_start = now;
    member.arrival = NONE;
    member.checked_continue = false;

    // If the previous objective now has zero living squads, reset it (0x824f2cd4-0x824f2d94).
    if (previous_objective != NONE) {
        const s_objective_record *obj = patrol_objective(previous_objective);
        if (obj) {
            long total_living = 0;
            for (short s = obj->first_squad_index; s != NONE; ) {
                const squad_datum *sq = datum_get<squad_datum>(squad_data, s);
                total_living += sq->living_count;
                s = sq->next_index;
            }
            for (short s = obj->first_unassigned_squad_index; s != NONE; ) {
                const squad_datum *sq = datum_get<squad_datum>(squad_data, s);
                total_living += sq->living_count;
                s = sq->next_index;
            }
            if (total_living == 0)
                ai_reset_objective((long)((0xc0000000u) | (0x1fffu << 16) | (unsigned short)previous_objective));
        }
    }

    // If traveling along a transition with waypoints, attach waypoints to all actors in the squad (0x824f2d98).
    if (candidate && candidate->transition_index != NONE &&
        candidate->transition_index < definition.transitions.count) {
        const patrol_transition &edge = ((const patrol_transition *)definition.transitions.address)[candidate->transition_index];
        if (edge.waypoints.count > 0) {
            squad_actor_iterator it;
            squad_actor_iterator_new(&it, squad_index, false);
            while (squad_actor_iterator_next(&it)) {
                s_actor_patrol_state *state = actor_patrol_state_get(it.index);
                if (!state)
                    continue;
                state->patrol_index = (short)patrol_index;
                state->transition_index = (short)candidate->transition_index;
                if (candidate->reverse) {
                    state->flags |= 1;
                    state->waypoint_index = (short)(edge.waypoints.count - 1);
                } else {
                    state->flags &= ~1;
                    state->waypoint_index = 0;
                }
            }
        }
    }
}

// Retail 0x824f0af0: chance to continue smoothly through a patrol point without stopping.
bool squad_patrol_maybe_continue(long patrol_index, long ordinal)
{
    const s_ai_globals_definition *settings = game_globals_get_ai_globals(global_game_globals);
    float chance = settings ? settings->squad_patrolling.passthrough_chance : 0.0f;
    if (patrol_random() >= chance)
        return false;
    const patrol_definition &definition = definition_at(patrol_index);
    const patrol_runtime &patrol = *datum_get<patrol_runtime>(g_squad_patrol_data, patrol_index);
    const patrol_member &member = patrol.members[ordinal];
    if (member.point < 0 || member.point >= definition.points.count)
        return false;
    const patrol_squad *squads = (const patrol_squad *)definition.squads.address;
    const squad_datum *squad = datum_get<squad_datum>(squad_data, squads[ordinal].squad);
    real_point3d target = { 0.0f, 0.0f, 0.0f };
    if (!objective_get_centroid(point_at(definition, member.point).objective, &target, true))
        return false;
    real_vector3d dir = { target.x - squad->centroid.x, target.y - squad->centroid.y, 0.0f };
    if (normalize3d(&dir) <= 0.0f)
        return false;
    patrol_candidate cand;
    if (!select_point(patrol_index, ordinal, &dir, 0xdf, &cand))
        return false;
    assign_point(patrol_index, ordinal, &cand, _patrol_travel);
    return true;
}

// Retail 0x824f0ef8: full 7-phase squad patrol state machine.
void update_member(long patrol_index, long ordinal)
{
    const patrol_definition &definition = definition_at(patrol_index);
    patrol_runtime &patrol = *datum_get<patrol_runtime>(g_squad_patrol_data, patrol_index);
    const patrol_squad *squads = (const patrol_squad *)definition.squads.address;
    short squad_index = squads[ordinal].squad;
    if (squad_index < 0 || squad_index >= squad_data->first_unallocated)
        return;
    squad_datum *squad = datum_get<squad_datum>(squad_data, squad_index);
    patrol_member &member = patrol.members[ordinal];

    if (squad->living_count <= 0) {
        if (member.phase != _patrol_idle)
            assign_point(patrol_index, ordinal, 0, _patrol_idle);
        return;
    }

    const s_ai_globals_definition *settings = game_globals_get_ai_globals(global_game_globals);
    const patrol_point *current_point = (member.point >= 0 && member.point < definition.points.count)
        ? &point_at(definition, member.point) : 0;

    squad_patrol_check_isolation(patrol_index, ordinal);

    long now = game_time_get();

    if (member.point != NONE && !current_point) {
        assign_point(patrol_index, ordinal, 0, _patrol_idle);
    } else if ((squad->flags & 0x4000) || (current_point && !point_allowed(*current_point))) {
        member.phase = _patrol_ready_to_move;
        member.phase_start = now;
        member.arrival = NONE;
        member.checked_continue = false;
    }

    // Combat interruption (0x824f1100): if squad enters combat (status_level >= 3), anchor to nearest point in phase 5.
    if (member.phase != _patrol_idle && member.phase != _patrol_combat && squad->status_level >= 3) {
        patrol_candidate cand;
        if (select_point(patrol_index, ordinal, 0, 0x24, &cand))
            assign_point(patrol_index, ordinal, &cand, _patrol_combat);
    }

    // Arrival check (0x824f1184): all active actors must have arrived (and there must be at least one active actor).
    if (member.arrival == NONE) {
        squad_actor_iterator it;
        squad_actor_iterator_new(&it, squad_index, true);
        bool any_active = false;
        bool all_arrived = true;
        while (squad_actor_iterator_next(&it)) {
            any_active = true;
            s_actor_patrol_state *state = actor_patrol_state_get(it.index);
            if (!state || !state->arrived) {
                all_arrived = false;
                break;
            }
        }
        if (any_active && all_arrived)
            member.arrival = now;
    }

    switch (member.phase) {
    case _patrol_idle:
    case _patrol_ready_to_move: {
        patrol_candidate cand;
        if (select_point(patrol_index, ordinal, 0, 0x9f, &cand))
            assign_point(patrol_index, ordinal, &cand, _patrol_travel);
        break;
    }
    case _patrol_travel: {
        if (member.arrival == NONE) {
            float timeout = settings ? settings->squad_patrolling.patrol_transition_timeout : 120.0f;
            if (now > member.phase_start + game_seconds_to_ticks_round(timeout)) {
                member.phase = _patrol_ready_to_move;
                member.phase_start = now;
                member.arrival = NONE;
                member.checked_continue = false;
            } else if (!member.checked_continue && squad_patrol_squad_approaching_point(squad_index)) {
                if (!squad_patrol_maybe_continue(patrol_index, ordinal))
                    member.checked_continue = true;
            }
        } else if (current_point && now >= member.arrival + game_seconds_to_ticks_round(current_point->hold)) {
            float skip_chance = settings ? settings->squad_patrolling.search_phase_skip_chance : 0.0f;
            if (patrol_random() < skip_chance) {
                member.phase = _patrol_ready_to_move;
                member.phase_start = now;
                member.arrival = NONE;
                member.checked_continue = false;
            } else {
                member.phase = _patrol_search;
                member.phase_start = now;
                member.arrival = NONE;
                member.checked_continue = false;
                squad_reset_patrol_arrival(squad_index);
            }
        }
        break;
    }
    case _patrol_search: {
        bool done = false;
        if (member.arrival != NONE) {
            if (current_point && now >= member.arrival + game_seconds_to_ticks_round(current_point->search)) {
                done = true;
                squad_reset_patrol_arrival(squad_index);
            }
        } else {
            float timeout = settings ? settings->squad_patrolling.patrol_maneuver_timeout : 20.0f;
            if (now > member.phase_start + game_seconds_to_ticks_round(timeout))
                done = true;
        }
        if (done) {
            member.phase = _patrol_pause;
            member.phase_start = now;
            member.arrival = NONE;
            member.checked_continue = false;
        }
        break;
    }
    case _patrol_pause: {
        bool done = false;
        if (member.arrival != NONE) {
            if (current_point && now >= member.arrival + game_seconds_to_ticks_round(current_point->pause))
                done = true;
        } else {
            float timeout = settings ? settings->squad_patrolling.patrol_maneuver_timeout : 20.0f;
            if (now > member.phase_start + game_seconds_to_ticks_round(timeout))
                done = true;
        }
        if (done) {
            member.phase = _patrol_ready_to_move;
            member.phase_start = now;
            member.arrival = NONE;
            member.checked_continue = false;
        }
        break;
    }
    case _patrol_combat: {
        if (squad->status_level < 3) {
            patrol_candidate cand;
            if (select_point(patrol_index, ordinal, 0, 0x24, &cand))
                assign_point(patrol_index, ordinal, &cand, _patrol_postcombat);
            else {
                member.phase = _patrol_postcombat;
                member.phase_start = now;
                member.arrival = NONE;
                member.checked_continue = false;
            }
        }
        break;
    }
    case _patrol_postcombat: {
        if (now >= member.phase_start + game_seconds_to_ticks_round(10.0f)) {
            member.phase = _patrol_ready_to_move;
            member.phase_start = now;
            member.arrival = NONE;
            member.checked_continue = false;
        }
        break;
    }
    }
}

void set_patrol_data(void *block)
{
    data_set_new_base_address(&g_squad_patrol_data, (s_data_array *)block);
}
}

typedef t_restricted_allocation_manager<1, static_cast<void (*)(void *)>(0), static_cast<void (*)(void *)>(0), set_patrol_data> squad_patrol_allocator;
template<> void *squad_patrol_allocator::allocate(unsigned int size, const char *name)
{
    return reserve_memory(name, "", size, 0);
}
template<> void squad_patrol_allocator::deallocate(void *)
{
    free_memory();
}
static squad_patrol_allocator g_patrol_allocator;

void squad_patrol_initialize()
{
    g_squad_patrol_data = data_new("squad patrol", k_maximum_squad_patrols, sizeof(patrol_runtime), 0,
        (c_allocation_base *)&g_patrol_allocator);
}

void squad_patrol_initialize_for_new_map()
{
    data_make_valid(g_squad_patrol_data);
    for (long i = 0; i < k_patrol_max_actors; ++i)
        actor_patrol_state_reset(&g_actor_patrol_state[i]);
    for (long i = 0; i < global_scenario->squad_patrols.count && i < k_maximum_squad_patrols; ++i) {
        long index = datum_new(g_squad_patrol_data);
        if (index == NONE)
            break;
        patrol_runtime *patrol = datum_get<patrol_runtime>(g_squad_patrol_data, index);
        patrol->flags = 0;
        for (long point = 0; point < k_patrol_points; ++point)
            patrol->available_at[point] = NONE;
        for (long squad = 0; squad < k_patrol_squads; ++squad) {
            patrol_member &member = patrol->members[squad];
            member.point = NONE;
            member.phase = _patrol_idle;
            member.phase_start = NONE;
            member.arrival = NONE;
            member.checked_continue = false;
            member.history_count = 0;
            for (long h = 0; h < k_patrol_history; ++h)
                member.history[h] = NONE;
        }
    }
}

extern "C" void odst_ai_squad_patrol_set_objective_disallowed(long objective_index, bool disallowed)
{
    if (((unsigned long)objective_index >> 29) != 6)
        return;
    s_objective_record *record = patrol_objective((short)objective_index);
    if (record)
        record->patrol_disallowed = disallowed;
}

void squad_patrol_update()
{
    if (!g_squad_patrol_data || !g_squad_patrol_data->valid || !global_scenario)
        return;
    for (long i = 0; i < g_squad_patrol_data->first_unallocated; ++i) {
        const patrol_definition &definition = definition_at(i);
        for (long j = 0; j < definition.squads.count && j < k_patrol_squads; ++j)
            update_member(i, j);
    }
}

static patrol_member *find_patrol_member(long squad_index)
{
    if (squad_index == NONE || !g_squad_patrol_data || !g_squad_patrol_data->valid)
        return 0;
    short abs_squad = (short)DATUM_INDEX_TO_ABSOLUTE_INDEX(squad_index);
    for (long i = 0; i < g_squad_patrol_data->first_unallocated; ++i) {
        const patrol_definition &definition = definition_at(i);
        const patrol_squad *squads = (const patrol_squad *)definition.squads.address;
        for (long j = 0; j < definition.squads.count && j < k_patrol_squads; ++j) {
            if (squads[j].squad == abs_squad)
                return &datum_get<patrol_runtime>(g_squad_patrol_data, i)->members[j];
        }
    }
    return 0;
}

bool squad_patrol_get_squad_state(long squad_index, short *phase, short *point)
{
    patrol_member *member = find_patrol_member(squad_index);
    if (!member || member->point == NONE || member->phase == _patrol_idle ||
        member->phase == _patrol_combat || member->phase == _patrol_postcombat)
        return false;
    if (phase)
        *phase = member->phase;
    if (point)
        *point = member->point;
    return true;
}

void squad_patrol_actor_clear(long actor_index)
{
    if (s_actor_patrol_state *state = actor_patrol_state_get(actor_index))
        actor_patrol_state_reset(state);
}

void squad_patrol_actor_clear_waypoint(long actor_index)
{
    if (s_actor_patrol_state *state = actor_patrol_state_get(actor_index))
        actor_patrol_waypoint_reset(state);
}

void squad_patrol_actor_set_arrived(long actor_index, bool arrived)
{
    if (s_actor_patrol_state *state = actor_patrol_state_get(actor_index))
        state->arrived = arrived;
}

bool squad_patrol_actor_has_arrived(long actor_index)
{
    const s_actor_patrol_state *state = actor_patrol_state_get(actor_index);
    return state ? state->arrived : false;
}

static const patrol_transition *actor_patrol_get_transition(const s_actor_patrol_state *state)
{
    if (!state || state->patrol_index < 0 || state->transition_index < 0 || state->waypoint_index < 0)
        return NULL;
    if (!global_scenario || state->patrol_index >= global_scenario->squad_patrols.count)
        return NULL;
    const patrol_definition &definition = definition_at(state->patrol_index);
    if (state->transition_index >= definition.transitions.count || !definition.transitions.address)
        return NULL;
    const patrol_transition &edge = ((const patrol_transition *)definition.transitions.address)[state->transition_index];
    if (state->waypoint_index >= edge.waypoints.count || !edge.waypoints.address)
        return NULL;
    return &edge;
}

// Retail 0x824f31b0.
void squad_patrol_actor_copy_path_waypoints(long actor_index, path_input *input)
{
    const s_actor_patrol_state *state = actor_patrol_state_get(actor_index);
    const patrol_transition *edge = actor_patrol_get_transition(state);
    input->patrol_waypoint_count = 0;
    if (!edge)
        return;

    const patrol_waypoint *waypoints = (const patrol_waypoint *)edge->waypoints.address;
    long step = (state->flags & 1) ? -1 : 1;
    for (long index = state->waypoint_index;
        VALID_INDEX(index, edge->waypoints.count) && input->patrol_waypoint_count < NUMBEROF(input->patrol_waypoints);
        index += step)
    {
        const patrol_waypoint &waypoint = waypoints[index];
        if (waypoint.sector.valid())
        {
            path_patrol_waypoint &record = input->patrol_waypoints[input->patrol_waypoint_count++];
            record.point = waypoint.point;
            record.sector = waypoint.sector;
            record.remaining_cost = 0.0f;
        }
    }

    float remaining_cost = 0.0f;
    for (long index = input->patrol_waypoint_count - 2; index >= 0; --index)
    {
        path_patrol_waypoint &record = input->patrol_waypoints[index];
        remaining_cost += sqrtf(ai_distance_squared3d(&record.point, &input->patrol_waypoints[index + 1].point));
        record.remaining_cost = remaining_cost;
    }
}

// Retail 0x824f2ea0: advance or clear an actor's patrol transition waypoint as it moves.
void squad_patrol_actor_update_waypoint(long actor_index)
{
    s_actor_patrol_state *state = actor_patrol_state_get(actor_index);
    const patrol_transition *transition = actor_patrol_get_transition(state);
    if (!transition)
        return;
    const patrol_definition &definition = definition_at(state->patrol_index);
    const patrol_transition &edge = *transition;

    actor_datum *actor = datum_get<actor_datum>(actor_data, actor_index);
    const patrol_waypoint *wps = (const patrol_waypoint *)edge.waypoints.address;
    bool reverse = (state->flags & 1) != 0;
    long step = reverse ? -1 : 1;
    bool advance = false;

    float dist = sqrtf(ai_distance_squared3d(&wps[state->waypoint_index].point, &actor->position.body));
    if (dist < 2.0f) {
        advance = true;
    } else {
        real_point3d cur_pos, prev_pos = { 0.0f, 0.0f, 0.0f }, next_pos = { 0.0f, 0.0f, 0.0f };
        ai_point_get_position(&wps[state->waypoint_index].point, &cur_pos);
        long prev_idx = state->waypoint_index - step;
        long next_idx = state->waypoint_index + step;
        if (prev_idx >= 0 && prev_idx < edge.waypoints.count)
            ai_point_get_position(&wps[prev_idx].point, &prev_pos);
        else
            objective_get_centroid(point_at(definition, reverse ? edge.to : edge.from).objective, &prev_pos, true);
        if (next_idx >= 0 && next_idx < edge.waypoints.count)
            ai_point_get_position(&wps[next_idx].point, &next_pos);
        else
            objective_get_centroid(point_at(definition, reverse ? edge.from : edge.to).objective, &next_pos, true);

        real_vector3d seg_in = { cur_pos.x - prev_pos.x, cur_pos.y - prev_pos.y, 0.0f };
        real_vector3d seg_out = { next_pos.x - cur_pos.x, next_pos.y - cur_pos.y, 0.0f };
        float d_in = distance_squared_point_to_line_segment_2d(&actor->position.body, &prev_pos, &seg_in);
        float d_out = distance_squared_point_to_line_segment_2d(&actor->position.body, &cur_pos, &seg_out);
        real_vector2d seg_dir = d_in < d_out ? real_vector2d{ seg_in.i, seg_in.j } : real_vector2d{ seg_out.i, seg_out.j };
        normalize2d(&seg_dir);
        float dot = seg_dir.i * (actor->position.body.x - cur_pos.x) + seg_dir.j * (actor->position.body.y - cur_pos.y);
        if (dot > -2.0f)
            advance = true;
    }

    if (advance) {
        state->waypoint_index = (short)(state->waypoint_index + step);
        if (state->waypoint_index < 0 || state->waypoint_index >= edge.waypoints.count)
            actor_patrol_waypoint_reset(state);
    }
}

// Retail 0x82509d80-0x82509fa4 (actor_ground_throttle_control): keep patrolling squad members together.
float squad_patrol_clump_throttle_scale(long actor_index, const float *movement_direction_xy)
{
    actor_datum *actor = datum_get<actor_datum>(actor_data, actor_index);
    if (actor->squad_index == NONE)
        return 1.0f;
    short phase = _patrol_idle;
    if (!squad_patrol_get_squad_state(actor->squad_index, &phase, 0) || phase != _patrol_travel)
        return 1.0f;
    s_actor_patrol_state *state = actor_patrol_state_get(actor_index);
    if (!state)
        return 1.0f;

    float stop_distance = 5.0f;
    float resume_distance = 3.0f;
    float dist_lower = 0.5f;
    float dist_upper = 3.0f;
    float min_scale = 0.5f;
    const s_ai_globals_definition *settings = game_globals_get_ai_globals(global_game_globals);
    if (settings) {
        if (settings->clump_throttling.stop_distance > 0.0f) stop_distance = settings->clump_throttling.stop_distance;
        if (settings->clump_throttling.resume_distance > 0.0f) resume_distance = settings->clump_throttling.resume_distance;
        if (settings->clump_throttling.distance_bounds.lower > 0.0f) dist_lower = settings->clump_throttling.distance_bounds.lower;
        if (settings->clump_throttling.distance_bounds.upper > 0.0f) dist_upper = settings->clump_throttling.distance_bounds.upper;
        if (settings->clump_throttling.minimum_scale > 0.0f) min_scale = settings->clump_throttling.minimum_scale;
        if (resume_distance > stop_distance) { float t = stop_distance; stop_distance = resume_distance; resume_distance = t; }
        if (dist_lower > dist_upper) { float t = dist_upper; dist_upper = dist_lower; dist_lower = t; }
    }

    const squad_datum *squad = datum_get<squad_datum>(squad_data, actor->squad_index);
    float dir_x = movement_direction_xy ? movement_direction_xy[0] : actor->facing_vector.i;
    float dir_y = movement_direction_xy ? movement_direction_xy[1] : actor->facing_vector.j;
    float ahead = dir_x * (actor->position.body.x - squad->centroid.x) +
                  dir_y * (actor->position.body.y - squad->centroid.y);

    float scale = 1.0f;
    if (ahead > dist_lower && dist_upper > dist_lower) {
        scale = 1.0f - (ahead - dist_lower) / (dist_upper - dist_lower);
        if (scale < min_scale) scale = min_scale;
        if (scale > 1.0f) scale = 1.0f;
    }

    if (ahead > stop_distance) {
        state->clump_stopped = true;
    } else if (state->clump_stopped && ahead < resume_distance) {
        state->clump_stopped = false;
    }

    if (state->clump_stopped) {
        actor->flags &= ~1;
        return 0.0f;
    }
    return scale;
}

// Retail 0x824d5bfc-0x824d5c38 (squad_detach_actor): release patrol point & objective when last actor detaches.
void squad_patrol_on_squad_emptied(long squad_index)
{
    if (squad_index == NONE || !g_squad_patrol_data || !g_squad_patrol_data->valid ||
        !global_scenario || global_scenario->squad_patrols.count <= 0)
        return;
    short abs_squad = (short)DATUM_INDEX_TO_ABSOLUTE_INDEX(squad_index);
    for (long i = 0; i < g_squad_patrol_data->first_unallocated; ++i) {
        const patrol_definition &definition = definition_at(i);
        const patrol_squad *squads = (const patrol_squad *)definition.squads.address;
        for (long j = 0; j < definition.squads.count && j < k_patrol_squads; ++j) {
            if (squads[j].squad == abs_squad) {
                assign_point(i, j, 0, _patrol_travel);
                return;
            }
        }
    }
}
