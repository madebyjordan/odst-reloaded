#ifndef AI_SQUAD_FORMATION_PLACEMENT_H
#define AI_SQUAD_FORMATION_PLACEMENT_H

#include <math.h>
#include <float.h>
#include "ai/ai_reference_frame.h"
#include "ai/sector_geometry.h"
#include "ai/squad_definitions.h"
#include "game/game_globals.h"
#include "physics/collision_types.h"
#include "physics/collision_vector_query.h"
#include "scenario/scenario.h"
#include "tag_files/tag_groups.h"

enum {
    k_squad_formation_primitive_limit = 4,
    k_squad_formation_member_limit = 32,
    k_formation_primitive_radial = 1,
    k_formation_primitive_leaders_only = 2
};

struct s_formation_point {
    float angle;
    float offset;
};

struct s_formation_primitive {
    unsigned short flags;
    short priority;
    short capacity;
    short padding;
    float forward_limit, backward_limit;
    float rank_spacing, file_spacing;
    c_typed_tag_block<s_formation_point> points;
};

struct s_formation_definition {
    long name;
    c_typed_tag_block<s_formation_primitive> primitives;
};

static_assert(sizeof(s_formation_point) == 8, "ODST 0x825027cc");
static_assert(sizeof(s_formation_primitive) == 0x24, "ODST 0x82502078");
static_assert(offsetof(s_formation_primitive, flags) == 0 && offsetof(s_formation_primitive, priority) == 2 &&
    offsetof(s_formation_primitive, capacity) == 4, "ODST 0x825025c0");
static_assert(offsetof(s_formation_primitive, forward_limit) == 8 && offsetof(s_formation_primitive, backward_limit) == 0xc &&
    offsetof(s_formation_primitive, rank_spacing) == 0x10 && offsetof(s_formation_primitive, file_spacing) == 0x14 &&
    offsetof(s_formation_primitive, points) == 0x18, "ODST 0x825020b0, 0x82502354, 0x825027a8");
static_assert(sizeof(s_formation_definition) == 0x10 && offsetof(s_formation_definition, primitives) == 4,
    "ODST 0x824d28a8");

static const s_formation_definition *squad_find_formation(long name)
{
    if (!name)
        return 0;
    const s_ai_globals_definition *ai_globals = game_globals_get_ai_globals(global_game_globals);
    if (!ai_globals)
        return 0;
    const c_typed_tag_block<s_tag_reference> &refs = ai_globals->formations;
    for (long i = 0; i < refs.count(); ++i) {
        if (refs[i].index != -1) {
            const s_formation_definition *tag = TAG_GET('form', s_formation_definition, refs[i].index);
            if (tag && tag->name == name)
                return tag;
        }
    }
    return 0;
}

// ODST 0x825023b8 projects the slot onto a walkable sector.
static bool squad_formation_ground(real_point3d &point)
{
    real_point3d start = point;
    start.z += 1.0f;
    real_vector3d down = {};
    down.k = -2.0f;
    collision_result hit;
    if (!collision_test_vector(k_biped_ground_collision_flags, false, &start, &down, -1, -1, -1, &hit))
        return false;
    c_sector_ref sector = collision_surface_get_sector((short)hit.structure_bsp_index, hit.surface_index,
        hit.instance_index, hit.object_index, hit.bsp_reference, &hit.point);
    if (!sector.valid())
        return false;
    point = hit.point;
    point.z += 0.01f;
    return true;
}

static void squad_formation_set_location(c_ai_point3d &location, const real_point3d &point)
{
    long bsp = -1;
    if (scenario_leaf_index_from_point(&point, &bsp) == -1)
        bsp = -1;
    location.set(&point, -1, (short)bsp);
}

static real_vector2d squad_formation_direction(float x, float y)
{
    real_vector2d direction = {};
    float length = sqrtf(x * x + y * y);
    if (length >= 0.0001f) {
        direction.i = x / length;
        direction.j = y / length;
    }
    return direction;
}

// ODST 0x82502758 constructs a parallel polyline for each successive file.
// Radial primitives expand along each authored spoke. Interior corners of
// linear primitives use the intersection of their two offset segments.
static void squad_formation_file(const s_formation_primitive &primitive, const real_point3d &origin,
    real_vector2d forward, float offset, real_point3d *vertices)
{
    const long count = primitive.points.count();
    real_point3d base[16];
    for (long i = 0; i < count; ++i) {
        const s_formation_point &p = primitive.points[i];
        float c = cosf(p.angle), s = sinf(p.angle);
        real_vector2d spoke = squad_formation_direction(forward.i * c - forward.j * s, forward.j * c + forward.i * s);
        base[i] = origin;
        base[i].x += p.offset * spoke.i;
        base[i].y += p.offset * spoke.j;
    }
    for (long i = 0; i < count; ++i) {
        vertices[i] = base[i];
        if (offset == 0.0f)
            continue;
        real_vector2d radial = squad_formation_direction(base[i].x - origin.x, base[i].y - origin.y);
        real_vector2d normal = radial;
        if (!(primitive.flags & k_formation_primitive_radial) && count > 1) {
            long adjacent = i + 1 < count ? i + 1 : i - 1;
            real_vector2d next = squad_formation_direction(base[i].x - base[adjacent].x, base[i].y - base[adjacent].y);
            normal.i = -next.j;
            normal.j = next.i;
            if (i != 0 && i + 1 < count) {
                real_vector2d prev = squad_formation_direction(base[i].x - base[i-1].x, base[i].y - base[i-1].y);
                real_vector2d bisector = squad_formation_direction(prev.i + next.i, prev.j + next.j);
                float projection = bisector.i * normal.i + bisector.j * normal.j;
                if (fabsf(projection) >= 0.0001f) {
                    normal.i = bisector.i / projection;
                    normal.j = bisector.j / projection;
                }
            }
        }
        float sign = normal.i * radial.i + normal.j * radial.j;
        if (fabsf(sign) < 0.0001f)
            normal = forward;
        else if (sign < 0.0f) {
            normal.i = -normal.i;
            normal.j = -normal.j;
        }
        vertices[i].x += offset * normal.i;
        vertices[i].y += offset * normal.j;
    }
}

// ODST 0x82502048 centers ranks along the polyline, starting with the
// authored file, stepping backwards to its limit and then forwards.
static short squad_formation_distribute(const s_formation_primitive &primitive, const real_point3d &origin,
    real_vector2d forward, short requested, real_point3d **out)
{
    if (primitive.points.count() <= 0 || primitive.points.count() > 16)
        return 0;
    const float spacing = primitive.rank_spacing > 0.0f ? primitive.rank_spacing : 1.0f;
    const float file_spacing = primitive.file_spacing > 0.0f ? primitive.file_spacing : 1.0f;
    short placed = 0;
    float file = 0;
    do {
        real_point3d vertices[16];
        float distance[16] = {};
        squad_formation_file(primitive, origin, forward, file, vertices);
        for (long i = 1; i < primitive.points.count(); ++i) {
            float dx = vertices[i].x - vertices[i-1].x, dy = vertices[i].y - vertices[i-1].y;
            distance[i] = distance[i-1] + sqrtf(dx * dx + dy * dy);
        }
        float length = distance[primitive.points.count()-1];
        short ranks = requested - placed;
        if (length / spacing < ranks - 1)
            ranks = (short)(length / spacing) + 1;
        float along = (length - (ranks - 1) * spacing) * 0.5f;
        long segment = 0;
        for (short rank = 0; rank < ranks; ++rank, along += spacing) {
            while (segment + 1 < primitive.points.count() && along > distance[segment+1] + 0.0001f)
                ++segment;
            real_point3d point = vertices[segment];
            if (segment + 1 < primitive.points.count()) {
                real_vector2d direction = squad_formation_direction(vertices[segment+1].x - point.x, vertices[segment+1].y - point.y);
                point.x += (along - distance[segment]) * direction.i;
                point.y += (along - distance[segment]) * direction.j;
            }
            if (squad_formation_ground(point))
                *out[placed++] = point;
        }
        if (file <= 0.0f) {
            file -= file_spacing;
            if (file < -primitive.backward_limit)
                file = file_spacing;
        } else {
            file += file_spacing;
        }
    } while (placed < requested && file <= primitive.forward_limit);
    return placed;
}

struct s_squad_formation_slot {
    real_point3d position;
    short primitive_index;
};

struct s_squad_formation_runtime {
    const s_formation_definition *definition;
    real_point3d origin;
    real_vector2d forward;
    short count;
    unsigned short dirty_primitives;
    short capacity[k_squad_formation_primitive_limit];
    s_squad_formation_slot slots[k_squad_formation_member_limit];
};

// ODST 0x824d2c78, 0x82502ab0 and the capacity probe in squad_create.
// The placement request owns the temporary runtime record for this spawn.
static bool squad_formation_initialize(s_squad_formation_runtime &runtime, const s_odst_spawn_formation &formation)
{
    runtime.definition = squad_find_formation(formation.formation_type);
    if (!runtime.definition || runtime.definition->primitives.count() <= 0 ||
        runtime.definition->primitives.count() > k_squad_formation_primitive_limit)
        return false;

    runtime.count = 0;
    runtime.dirty_primitives = 0;
    for (short i = 0; i < k_squad_formation_member_limit; ++i) {
        runtime.slots[i].position = {};
        runtime.slots[i].primitive_index = NONE;
    }

    ai_point_get_position(&formation.pose.position, &runtime.origin);
    const float yaw = formation.pose.facing.yaw;
    const float pitch_cosine = cosf(formation.pose.facing.pitch);
    runtime.forward = squad_formation_direction(cosf(yaw) * pitch_cosine, sinf(yaw) * pitch_cosine);
    real_point3d scratch;
    real_point3d *probes[k_squad_formation_member_limit];
    for (short i = 0; i < k_squad_formation_member_limit; ++i)
        probes[i] = &scratch;
    for (short i = 0; i < runtime.definition->primitives.count(); ++i) {
        runtime.capacity[i] = squad_formation_distribute(runtime.definition->primitives[i],
            runtime.origin, runtime.forward, k_squad_formation_member_limit, probes);
    }
    return true;
}

// ODST 0x82501de0 and 0x825024f0.
static short squad_formation_reserve_slot(s_squad_formation_runtime &runtime, bool leader)
{
    if (runtime.count >= k_squad_formation_member_limit)
        return NONE;

    short members[k_squad_formation_primitive_limit] = {};
    short open_slot = NONE;
    for (short i = 0; i < k_squad_formation_member_limit; ++i) {
        short primitive = runtime.slots[i].primitive_index;
        if (primitive != NONE)
            ++members[primitive];
        else if (open_slot == NONE)
            open_slot = i;
    }
    if (open_slot == NONE)
        return NONE;

    ++runtime.count;
    short best = NONE;
    short priority = -32768;
    float fill = FLT_MAX;
    for (short i = 0; i < runtime.definition->primitives.count(); ++i) {
        const s_formation_primitive &primitive = runtime.definition->primitives[i];
        short capacity = runtime.capacity[i] == NONE ? primitive.capacity : runtime.capacity[i];
        if (capacity <= 0 || primitive.points.count() <= 0 ||
            ((primitive.flags & k_formation_primitive_leaders_only) && !leader))
            continue;
        float fraction = (float)members[i] / capacity;
        if ((primitive.priority > priority && fraction < 1.0f) ||
            (primitive.priority == priority && fraction < fill)) {
            best = i;
            priority = primitive.priority;
            fill = fraction;
        }
    }
    if (best == NONE)
        return NONE;

    runtime.slots[open_slot].primitive_index = best;
    runtime.dirty_primitives |= 1 << best;
    return open_slot;
}

// ODST 0x82501ed8. Lay out each dirty primitive once with all its reserved
// members, then serve the cached position for each slot.
static const real_point3d &squad_formation_get_slot(s_squad_formation_runtime &runtime, short slot_index)
{
    const s_squad_formation_slot &slot = runtime.slots[slot_index];
    short primitive = slot.primitive_index;
    unsigned short mask = 1 << primitive;
    if (runtime.dirty_primitives & mask) {
        real_point3d *positions[k_squad_formation_member_limit];
        short count = 0;
        for (short i = 0; i < k_squad_formation_member_limit; ++i)
            if (runtime.slots[i].primitive_index == primitive)
                positions[count++] = &runtime.slots[i].position;
        short placed = squad_formation_distribute(runtime.definition->primitives[primitive],
            runtime.origin, runtime.forward, count, positions);
        for (short i = placed; i < count; ++i)
            *positions[i] = runtime.origin;
        runtime.dirty_primitives &= ~mask;
    }
    return slot.position;
}
#endif
