// port/sdk/online/firefight_bots.cpp: bot squadmates for Firefight (see firefight_bots.h).
//
// Built like the game (MS ABI, the game's headers). Each bot is a host-local input user; once a game tick it reads
// the game and decides its buttons, the way a person at a controller would:
//   - who to fight: Covenant units it can see (in front of it and in the clear) or hear close by, taking a person's
//     reaction time to notice one (the reflex model of Halo 3 Reloaded's bots, mp_bots_reflex.inl);
//   - where to aim: a moment-old read of the target carried forward along its movement and the shot's flight time,
//     with a hand that wanders as people's do, more the harder the shot (Halo 3 Reloaded's k_bot_hand);
//   - when to fire: inside the weapon's reach (read from its tag), the crosshair on the target, nobody friendly in
//     the way; an automatic weapon held, a semi-automatic one tapped at a person's pace;
//   - where to go: with the squad's leader (the first human), along the level's own AI pathfinding (the sectors the
//     Covenant walk), keeping its weapon's distance from the enemy and strafing; with nobody to follow, to the nearest
//     Covenant on the ground (where the AI's map does not reach, as near as it does and on in a straight line).
// Who plays: port_ff_bots_tick signs bots in as guests on free controllers to fill a Firefight lobby this machine
// leads (the Firefight Bots setting), and out again when a person joins or the party breaks up.
// It never writes game state and draws no game random numbers: the host's bots are the same on every machine because
// only their buttons travel, as any player's do.
//
// Development switches (environment): ODST_BOT_USERS=<mask> makes those local users bots (bit n = user n; with user 0
// among them the bots drive every player, the host's included, and user 0 keeps its view to watch);
// ODST_BOT_LOG=1 writes the bots' comings and goings ("ff-bot:" lines) to the error log.
#include "firefight_bots.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "cseries/cseries.h"
#include "memory/data.h"
#include "memory/datum_index.h"
#include "memory/tls_globals.h"
#include "game/game_globals_storage.h"
#include "game/game_time_access.h"
#include "game/game_time_types.h"
#include "game/game_types.h"
#include "game/game_allegiance.h"
#include "game/player_access.h"
#include "game/player_types.h"
#include "game/players.h"
#include "game/players_globals.h"
#include "game/player_in_game_iterator.h"
#include "simulation/player_action.h"
#include "objects/object_datum.h"
#include "objects/object_header_access.h"
#include "objects/object_iterator.h"
#include "objects/object_types.h"
#include "units/unit_types.h"
#include "units/units.h"
#include "items/weapon_definitions.h"
#include "items/weapons.h"
#include "items/projectile_definitions.h"
#include "items/projectiles.h"
#include "ai/weapon_datum_types.h"
#include "ai/path.h"
#include "ai/path_types.h"
#include "ai/path_state_types.h"
#include "ai/path_result.h"
#include "ai/sector_geometry.h"
#include "physics/collision_test_flags.h"
#include "physics/collision_vector_query.h"
#include "physics/collision_types.h"
#include "tag_files/tag_groups.h"

#include "interface/controller_types.h"
#include "interface/gui_game_mode_types.h"
#include "interface/user_interface_controller.h"
#include "networking/logic/network_life_cycle.h"
#include "networking/logic/network_session_interface.h"
#include "networking/logic/life_cycle/life_cycle_manager.h"
#include "networking/logic/life_cycle/life_cycle_globals_types.h"
#include "networking/session/network_session.h"

#include "../runtime/port_abi.h"
#include "../runtime/port_runtime.h"

// The setting (port_config.h) and the bots' controllers and sign-ins (xam_ui.h, host code).
extern "C" PORT_MS_ABI int port_config_firefight_bots(void);
extern "C" PORT_MS_ABI int port_xam_controller_is_bot(unsigned int user);
extern "C" PORT_MS_ABI int port_xam_controller_free_for_bot(unsigned int user);
extern "C" PORT_MS_ABI unsigned int port_xam_bot_sign_in(unsigned int user, const char *name);
extern "C" PORT_MS_ABI void port_xam_bot_sign_out(unsigned int user);
extern "C" PORT_MS_ABI int port_profile_signed_in(unsigned int user_index);

// ---------------------------------------------------------------------------------------------------------------------
// Small helpers

static float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static const float k_bot_pi = 3.14159265f;
static float wrap_yaw(float a)
{
    while (a > k_bot_pi)
        a -= 2.0f * k_bot_pi;
    while (a < -k_bot_pi)
        a += 2.0f * k_bot_pi;
    return a;
}
static float angle_diff(float from, float to) { return wrap_yaw(to - from); }
static float dist3(const real_point3d &a, const real_point3d &b)
{
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}
static float dist2d(const real_point3d &a, const real_point3d &b)
{
    float dx = a.x - b.x, dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

static bool bot_log_enabled(void)
{
    static int enabled = -1;
    if (enabled < 0) {
        const char *v = getenv("ODST_BOT_LOG");
        enabled = (v && v[0] && v[0] != '0') ? 1 : 0;
    }
    return enabled != 0;
}
static void bot_log(const char *fmt, ...)
{
    if (!bot_log_enabled())
        return;
    char text[512];
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(text, sizeof(text) - 2, fmt, args);
    va_end(args);
    if (n < 0)
        return;
    if (n > (int)sizeof(text) - 2)
        n = (int)sizeof(text) - 2;
    text[n] = '\n';
    text[n + 1] = 0;
    port_write_error(text);
}

// The bots' own random numbers (never the game's: drawing those would change the game on the host alone).
static unsigned long g_rng = 0x9E3779B9u;
static unsigned long bot_rand(void)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return g_rng;
}
static float bot_rand_float(void) { return (float)(bot_rand() & 0xFFFFFF) / 16777216.0f; }
static float bot_rand_signed(void) { return bot_rand_float() * 2.0f - 1.0f; }
// Roughly normal, -1..1 mostly (sum of three uniforms).
static float bot_bell(void) { return (bot_rand_signed() + bot_rand_signed() + bot_rand_signed()) / 3.0f * 1.7f; }

// ---------------------------------------------------------------------------------------------------------------------
// Which users are bots

static unsigned long g_bot_user_mask;
static bool g_bot_mask_read;

static unsigned long bot_user_mask(void)
{
    if (!g_bot_mask_read) {
        g_bot_mask_read = true;
        const char *v = getenv("ODST_BOT_USERS");
        g_bot_user_mask = v ? (strtoul(v, 0, 0) & 0xFu) : 0;
        if (g_bot_user_mask)
            bot_log("ff-bot: users 0x%lx are bots", g_bot_user_mask);
    }
    return g_bot_user_mask;
}

extern "C" bool port_ff_bot_user(long user_index)
{
    if (user_index < 0 || user_index >= 4)
        return false;
    // A user whose controller a bot holds (the Firefight Bots setting), or one ODST_BOT_USERS names (test runs).
    for (unsigned int controller = 0; controller < 4; controller++)
        if (g_controller_globals.controllers[controller].get_user_index() == user_index)
            return port_xam_controller_is_bot(controller) != 0 || (bot_user_mask() & (1ul << user_index)) != 0;
    return (bot_user_mask() & (1ul << user_index)) != 0;
}

// ---------------------------------------------------------------------------------------------------------------------
// The lobby: bots fill a Firefight party's empty places

// Their names: invented ones, in the styles real gamertags have (Halo 3 Reloaded's bot personas), none a known player's.
static const char *const k_bot_names[] = {
    "darkhorse82", "toastyboi", "kilo nine", "frostbyte", "wafflez", "pinecone", "jbone27", "skeeter",
    "rustbucket", "nachoman5", "Cobalt Fox", "Iron Badger", "Night Owl 23", "Big Country", "Silent Storm", "Rogue Pilot",
};
static unsigned int g_bot_name_next;

static unsigned int bots_signed_in(unsigned int *highest)
{
    unsigned int count = 0;
    *highest = 0;
    for (unsigned int controller = 1; controller < 4; controller++)
        if (port_xam_controller_is_bot(controller)) {
            count++;
            *highest = controller;
        }
    return count;
}

static void bots_sign_out_all(void)
{
    for (unsigned int controller = 1; controller < 4; controller++)
        if (port_xam_controller_is_bot(controller))
            port_xam_bot_sign_out(controller);
}

// Whether a person plays after a bot in the order of users: the screen is split between the first users, so the bots
// go (and come back after the people) to keep the people's views.
static bool bots_before_a_person(void)
{
    long first_bot = 4, last_person = -1;
    for (unsigned int controller = 0; controller < 4; controller++) {
        const long user = g_controller_globals.controllers[controller].get_user_index();
        if (user < 0 || user >= 4)
            continue;
        if (port_xam_controller_is_bot(controller)) {
            if (user < first_bot)
                first_bot = user;
        } else if (port_profile_signed_in(controller)) {
            if (user > last_person)
                last_person = user;
        }
    }
    return first_bot < last_person;
}

// A bot signs in as a guest: the party has it before its name is known (the name follows in the same controller
// update), and the profile load that would send a person's name and look again never comes for a guest. Send them
// once the party has the bot with another name.
static void bots_publish_names(void)
{
    for (unsigned int controller = 1; controller < 4; controller++) {
        if (!port_xam_controller_is_bot(controller))
            continue;
        c_controller_interface *record = &g_controller_globals.controllers[controller];
        const long user = record->get_user_index();
        if (user < 0 || user >= 4 || record->get_display_name()[0] == 0)
            continue;
        s_player_configuration configuration;
        if (!network_session_interface_get_local_user_properties(user, 0, &configuration, 0))
            continue;
        if (wcsncmp(configuration.client.name, record->get_display_name(), 16) != 0)
            user_interface_controller_update_network_properties((e_controller_index)controller);
    }
}

extern "C" void port_ff_bots_tick(void)
{
    static unsigned long frame, last_change;
    frame++;
    if ((frame % 15) != 0)
        return;
    unsigned int highest = 0;
    const unsigned int bots = bots_signed_in(&highest);
    s_life_cycle_globals *life_cycle = network_life_cycle_globals_get();
    const long state = life_cycle->initialized ? (long)life_cycle->manager.m_current_state : (long)_life_cycle_state_none;
    if (state != _life_cycle_state_pre_game) {
        // Out of any party (the main menu): the bots go. A game starting, playing or over keeps the squad it has.
        if (state == _life_cycle_state_none && bots != 0)
            bots_sign_out_all();
        return;
    }
    c_network_session *squad = 0;
    if (!network_life_cycle_try_and_get_squad_session(&squad) || squad == 0 || !squad->established())
        return;
    if (bots != 0)
        bots_publish_names();
    if (frame - last_change < 60)
        return; // the party takes a sign-in in before the next
    // Bots in a Firefight lobby this machine leads, offline or System Link. (Halo 3 Online parties re-host when a local
    // player leaves; bots there come later.)
    long want = port_config_firefight_bots();
    if (network_life_cycle_squad_session_get_ui_game_mode() != _gui_game_mode_survival ||
        !network_life_cycle_squad_local_peer_is_leader() || squad->session_class() == _network_session_class_xbox_live)
        want = 0;
    // The people: everyone in the party but our bots, at least those signed in here.
    long people = squad->get_session_membership()->get_player_count() - (long)bots;
    long local_people = 0;
    for (unsigned int controller = 0; controller < 4; controller++)
        if (port_profile_signed_in(controller) && !port_xam_controller_is_bot(controller))
            local_people++;
    if (people < local_people)
        people = local_people;
    if (people < 1)
        people = 1;
    long room = 4 - people;
    if (squad->session_class() == _network_session_class_system_link)
        room--; // a place kept for someone joining; once they have, a bot gives up its own
    long target = want < room ? want : room;
    if (target < 0)
        target = 0;
    if (bots != 0 && bots_before_a_person()) {
        bot_log("ff-bot: a person after the bots: they step out to come back after");
        bots_sign_out_all();
        last_change = frame;
    } else if ((long)bots > target) {
        bot_log("ff-bot: bot on controller %u leaves (%ld wanted)", highest, target);
        port_xam_bot_sign_out(highest);
        last_change = frame;
    } else if ((long)bots < target) {
        for (unsigned int controller = 3; controller >= 1; controller--) {
            if (!port_xam_controller_free_for_bot(controller))
                continue;
            const char *name = k_bot_names[g_bot_name_next++ % (sizeof(k_bot_names) / sizeof(k_bot_names[0]))];
            const unsigned int result = port_xam_bot_sign_in(controller, name);
            bot_log("ff-bot: %s joins on controller %u (%u)", name, controller, result);
            last_change = frame;
            break;
        }
    }
}

extern "C" long port_ff_bot_view_count(long local_player_count)
{
    // The views go to users 0, 1, ... in turn, so the humans keep theirs when they come before the bots.
    long views = local_player_count;
    while (views > 1 && port_ff_bot_user(views - 1))
        views--;
    return views;
}

// ---------------------------------------------------------------------------------------------------------------------
// How a person plays (Halo 3 Reloaded's measured figures; see its mp_bots.cpp k_skill_profiles and k_bot_hand)

struct s_bot_skill {
    float aim_gain;      // 1/s: how fast the crosshair closes on the aim point
    float aim_turn_rate; // rad/s cap on turning
    float lead_accuracy; // share of the shot's flight time it leads by
    float react_ms;      // usual time to notice something
};
static const s_bot_skill k_bot_skill[4] = {
    { 9.0f, 6.0f, 0.85f, 275.0f },
    { 10.5f, 6.8f, 0.90f, 262.0f },
    { 12.0f, 7.6f, 0.95f, 250.0f },
    { 13.5f, 8.5f, 1.00f, 238.0f },
};
struct s_bot_hand {
    float steady;     // rad the crosshair wanders by on someone standing still
    float track;      // s: wander added per rad/s the target crosses the view at
    float air;        // rad added while off the ground
    float hurt;       // rad added just after being hit
    float settle;     // share of a swing onto a new target it lands off by
    float lead_slack; // how far its lead strays either side of exact
    int track_delay;  // ticks: how old its read of a moving target is
};
static const s_bot_hand k_bot_hand[4] = {
    { 0.0105f, 0.075f, 0.016f, 0.016f, 0.16f, 0.35f, 6 },
    { 0.0095f, 0.068f, 0.014f, 0.014f, 0.14f, 0.30f, 5 },
    { 0.0085f, 0.061f, 0.012f, 0.012f, 0.12f, 0.26f, 5 },
    { 0.0078f, 0.055f, 0.011f, 0.010f, 0.10f, 0.22f, 4 },
};

// ---------------------------------------------------------------------------------------------------------------------
// What a weapon is good for, read from its tag (a short form of Halo 3 Reloaded's bot_weapon_use)

struct s_bot_weapon {
    bool valid;
    bool automatic;     // trigger behavior 0: held to spray
    float full;         // within this it does all it can
    float reach;        // past this shots are wasted
    float ideal;        // where to stand to fight with it
    float rate;         // shots a second
    long magazine_max;  // rounds a full magazine holds (0 unknown)
};

static void bot_weapon_read(long definition_index, s_bot_weapon *out)
{
    memset(out, 0, sizeof(*out));
    out->full = 6.0f;
    out->reach = 15.0f;
    out->ideal = 6.0f;
    out->rate = 4.0f;
    if (definition_index == NONE)
        return;
    const weapon_definition *wd = (const weapon_definition *)tag_get('weap', definition_index);
    if (!wd)
        return;
    out->valid = true;
    float falloff = clampf(wd->autoaim_falloff_range, 1.5f, 60.0f);
    float range = clampf(wd->autoaim_range, falloff, 80.0f);
    float zoom = (wd->zoom_level_count >= 1) ? clampf(wd->zoom_magnification_maximum, 1.0f, 10.0f) : 1.0f;
    out->full = clampf(falloff * zoom, falloff, 45.0f);
    out->reach = clampf(range * zoom, range, 60.0f);
    out->ideal = zoom >= 4.0f ? 14.0f : (zoom > 1.0f ? 9.0f : clampf(falloff * 0.6f, 2.5f, 7.0f));
    short behavior = -1;
    if (wd->trigger_count > 0 && wd->triggers)
        behavior = wd->triggers[0].behavior;
    if (wd->barrel_count > 0 && wd->barrels) {
        const s_weapon_barrel_definition &b = wd->barrels[0];
        float rate = b.rounds_per_second_upper;
        if (rate < 0.5f)
            rate = (b.recovery_time > 0.15f && b.recovery_time < 4.0f) ? 1.0f / b.recovery_time : 2.5f;
        out->rate = rate;
        // A slow shot (a needle, a fuel rod) only reaches as far as it gets before the target has moved.
        if (b.projectile_index != NONE) {
            float t = projectile_estimate_time_to_target(b.projectile_index, out->reach);
            if (t > 0.9f && t < 60.0f)
                out->reach = clampf(out->reach * 0.9f / t, 6.0f, out->reach);
            if (out->full > out->reach)
                out->full = out->reach;
        }
    }
    out->automatic = behavior >= 0 ? (behavior == 0) : (out->rate >= 5.0f);
    if (wd->magazines.count() > 0) {
        const s_weapon_magazine_definition *magazine = wd->magazines.begin();
        if (magazine)
            out->magazine_max = magazine->rounds_loaded_maximum;
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// Looking at the world (read only)

static bool bot_clear_line(const real_point3d &from, const real_point3d &to, long ignore_a, long ignore_b)
{
    real_vector3d delta = { to.x - from.x, to.y - from.y, to.z - from.z };
    collision_result hit;
    memset(&hit, 0, sizeof(hit));
    return !collision_test_vector(k_ai_line_of_sight_default_flags, false, &from, &delta, ignore_a, ignore_b, NONE, &hit);
}

static unit_datum *bot_unit(long unit_index)
{
    if (unit_index == NONE)
        return 0;
    object_datum *object = object_get(unit_index);
    if (!object)
        return 0;
    if (((1ul << object->object_type) & _object_mask_unit) == 0)
        return 0;
    return (unit_datum *)object;
}

static bool bot_unit_alive(const unit_datum *unit)
{
    return unit && !unit->object.m_damage_flags.test(_object_damage_body_depleted_bit);
}

// ---------------------------------------------------------------------------------------------------------------------
// The level's AI pathfinding, used for a bot's route (one shared search state: bots plan one at a time)

static path_state g_path_state;

#define BOT_ROUTE_MAX 40

static bool bot_ground_sector(const real_point3d &position, c_ai_point3d *point, c_sector_ref *sector)
{
    real_vector3d up = { 0.0f, 0.0f, 1.0f };
    collision_result collision;
    memset(&collision, 0, sizeof(collision));
    collision.global_material.m_index = -1;
    *sector = pathfinding_find_ground_sector(&position, &up, point, &collision, 0.5f);
    return sector->sector_index != 0xffff && sector->structure_bsp_index != -1;
}

// Plans from `from` to `to` and puts up to BOT_ROUTE_MAX points along the way into `route`, the last one the end (or
// the nearest reachable point to it). Returns the number of points, 0 when there is no route.
static long bot_plan_route(long unit_index, const real_point3d &from, const real_point3d &to, real_point3d *route)
{
    c_ai_point3d start_point, goal_point;
    c_sector_ref start_sector, goal_sector;
    if (!bot_ground_sector(from, &start_point, &start_sector))
        return 0;
    if (!bot_ground_sector(to, &goal_point, &goal_sector))
        return 0;
    path_input input;
    memset(&input, 0, sizeof(input));
    input.radius = 0.25f;
    input.unit_index = unit_index;
    input.destination_object_index = NONE;
    input.attractor_object_index = NONE;
    input.start = start_point;
    input.start_sector_ref = start_sector;
    input.start_set = true;
    path_state *state = &g_path_state;
    path_state_new(&input, state, 0, 0, 0, 0);
    state->goal.set(&goal_point, &goal_sector, 0.0f);
    state->has_goal = true;
    // As the engine's own callers do: no full path still leaves the nearest reachable node to go to.
    path_state_find(state);
    path_result result;
    memset(&result, 0, sizeof(result));
    short node_index = path_node_from_hash_table(state, goal_sector);
    result.destination = state->goal;
    bool partial = false;
    if (node_index == NONE) {
        // No way through on the AI's map (a drop a player can take, say): go to the place it reached that is
        // nearest the goal, then on in a straight line.
        float nearest = 1e30f;
        for (short i = 0; i < state->node_count; i++) {
            float d = dist3(state->node_list[i].point.point, to);
            if (d < nearest) {
                nearest = d;
                node_index = i;
            }
        }
        if (node_index == NONE)
            return 0;
        result.destination.point = state->node_list[node_index].point;
        result.destination.sector = state->node_list[node_index].sector_ref;
        partial = true;
    }
    path_step steps[40];
    path_step_source sources[10];
    bool finished = true;
    short source_count = 0;
    short count = build_raw_path(NONE, state, &result, node_index, 40, steps, &finished, &source_count, sources, 10);
    if (count <= 0)
        return 0;
    long n = 0;
    for (short i = 0; i < count && n < BOT_ROUTE_MAX; i++)
        route[n++] = steps[i].point.point;
    if (partial && n < BOT_ROUTE_MAX)
        route[n++] = to;
    return n;
}

// ---------------------------------------------------------------------------------------------------------------------
// A bot's mind

#define BOT_TRACK_HISTORY 12

struct s_bot_brain {
    bool active;
    long unit_index;       // the body it was last in (a new one: it respawned)
    long last_tick;        // the tick its action was last worked out for
    player_action action;  // that action (given again on the frames in between)
    int tier;              // 0..3
    float react_ms;        // its own usual reaction time
    float yaw, pitch;      // where it is looking

    long target_unit;      // who it is fighting (NONE: nobody)
    long target_seen_tick; // when it first noticed them
    long target_ready_tick;// when it has taken them in (reaction time)
    long target_lost_tick; // last tick it could see them
    real_point3d track_pos[BOT_TRACK_HISTORY];
    real_vector3d track_vel[BOT_TRACK_HISTORY];
    int track_head, track_count;

    // the hand
    float hand_amp, hand_u_yaw, hand_u_pitch, hand_goal_yaw, hand_goal_pitch, hand_lead, hand_lead_goal;
    float settle_yaw, settle_pitch;
    bool settle_due;
    long hand_next_tick;
    long last_hurt_tick;
    float last_vitality;

    // firing
    long next_tap_tick;
    long burst_until_tick, burst_rest_until_tick;
    long empty_since_tick, empty_ready_tick;
    long reload_cooldown_tick;
    long melee_cooldown_tick;

    // moving
    real_point3d route[BOT_ROUTE_MAX];
    long route_count, route_step;
    real_point3d route_goal;
    long route_tick;
    float strafe_dir;
    long strafe_change_tick;
    real_point3d stuck_pos;
    long stuck_check_tick;
    long unstick_until_tick;
    float unstick_yaw;

    // hunting (nobody to follow): the nearest enemy, wherever it is
    bool hunt_valid;
    real_point3d hunt_pos;
    long hunt_tick;
};

static s_bot_brain g_brains[4];

// A person's reaction to something new: about their usual time, now and then a good deal slower.
static long bot_react_ticks(const s_bot_brain &brain, float extra_ms)
{
    float spread = expf(bot_bell() * 0.18f);
    float ms = brain.react_ms * spread + extra_ms;
    if (bot_rand_float() < 0.06f)
        ms *= 1.5f;
    float tick_ms = game_time_globals->tick_length * 1000.0f;
    long ticks = (long)(ms / (tick_ms > 1.0f ? tick_ms : 33.3f) + 0.5f);
    return ticks < 1 ? 1 : ticks;
}

static void bot_brain_reset(s_bot_brain &brain, long user_index, long unit_index, const unit_datum *unit)
{
    bool fresh = !brain.active;
    if (fresh) {
        memset(&brain, 0, sizeof(brain));
        brain.active = true;
        g_rng ^= (unsigned long)(user_index * 0x45d9f3b + game_time_get() * 2654435761u) | 1u;
        // Firefight squadmates are capable: the upper two tiers, one apart from bot to bot.
        brain.tier = 2 + (int)(bot_rand() % 2u);
        brain.react_ms = k_bot_skill[brain.tier].react_ms + bot_rand_signed() * 40.0f;
        brain.last_tick = -1;
    }
    brain.unit_index = unit_index;
    brain.target_unit = NONE;
    brain.track_count = 0;
    brain.route_count = 0;
    brain.route_tick = -1000;
    brain.strafe_dir = (bot_rand() & 1) ? 1.0f : -1.0f;
    brain.hand_lead = 1.0f;
    brain.hand_lead_goal = 1.0f;
    brain.last_vitality = 2.0f;
    const real_vector3d &aim = unit->unit.aiming_vector;
    brain.yaw = atan2f(aim.j, aim.i);
    brain.pitch = 0.0f;
    brain.stuck_pos = unit->object.position;
    brain.stuck_check_tick = game_time_get() + 30;
}

static bool bot_player_is_bot(const player_datum *player)
{
    s_players_globals *globals = players_globals;
    return globals && player->machine_index == globals->local_machine_index && port_ff_bot_user(player->user_index);
}

// The squad's leader: the first human player with a body.
static long bot_leader_unit(void)
{
    c_player_in_game_iterator iterator;
    iterator.begin();
    while (iterator.next()) {
        player_datum *player = iterator.get_datum();
        if (player->unit_index != NONE && !bot_player_is_bot(player) && bot_unit_alive(bot_unit(player->unit_index)))
            return player->unit_index;
    }
    return NONE;
}

// Whether someone on our side stands in the line of fire, nearer than the target.
static bool bot_friend_in_line(long my_unit, const real_point3d &eye, const real_point3d &aim, float target_dist)
{
    real_vector3d line = { aim.x - eye.x, aim.y - eye.y, aim.z - eye.z };
    float len = sqrtf(line.i * line.i + line.j * line.j + line.k * line.k);
    if (len < 0.1f)
        return false;
    c_player_in_game_iterator iterator;
    iterator.begin();
    while (iterator.next()) {
        player_datum *player = iterator.get_datum();
        if (player->unit_index == NONE || player->unit_index == my_unit)
            continue;
        unit_datum *unit = bot_unit(player->unit_index);
        if (!bot_unit_alive(unit))
            continue;
        const real_point3d &p = unit->object.bounding_center;
        real_vector3d to = { p.x - eye.x, p.y - eye.y, p.z - eye.z };
        float along = (to.i * line.i + to.j * line.j + to.k * line.k) / len;
        if (along < 0.0f || along > target_dist)
            continue;
        float d2 = to.i * to.i + to.j * to.j + to.k * to.k - along * along;
        if (d2 < 0.8f * 0.8f)
            return true;
    }
    return false;
}

struct s_bot_candidate {
    long unit_index;
    float score;
};

// Picks who to fight: enemies it can see in front of it or hear close by, the nearest and most dangerous first,
// staying with the current one unless another is clearly more pressing.
// An enemy's team: a real team the game says is hostile. An empty vehicle has none (-1), and is no threat.
static bool bot_is_enemy_team(e_game_team mine, e_game_team theirs)
{
    return (long)theirs >= 0 && game_team_is_enemy(mine, theirs);
}

// The nearest live enemy, seen or not: where a bot with nobody to follow goes to find the fight.
static bool bot_nearest_enemy(long my_unit_index, const unit_datum *me, real_point3d *position)
{
    float best = 1e30f;
    c_object_iterator<unit_datum> iterator;
    iterator.begin(_object_mask_unit, 0);
    while (iterator.next()) {
        unit_datum *unit = iterator.get_datum();
        if (iterator.get_index() == my_unit_index || !bot_unit_alive(unit) || unit->unit.player_index != NONE ||
            unit->object.parent_object_index != NONE || !bot_is_enemy_team(me->unit.team, unit->unit.team))
            continue;
        float d = dist3(me->object.position, unit->object.position);
        if (d >= best)
            continue;
        // Only one standing on ground the AI's map knows: not a dropship overhead or a Banshee in the air.
        c_ai_point3d point;
        c_sector_ref sector;
        if (!bot_ground_sector(unit->object.position, &point, &sector))
            continue;
        best = d;
        *position = unit->object.position;
    }
    return best < 1e29f;
}

static long bot_pick_target(s_bot_brain &brain, long my_unit_index, const unit_datum *me, const real_point3d &eye,
    long now)
{
    const e_game_team my_team = me->unit.team;
    s_bot_candidate best = { NONE, 1e30f };
    s_bot_candidate list[8];
    long list_count = 0;
    c_object_iterator<unit_datum> iterator;
    iterator.begin(_object_mask_unit, 0);
    while (iterator.next()) {
        unit_datum *unit = iterator.get_datum();
        long index = iterator.get_index();
        if (index == my_unit_index || !bot_unit_alive(unit))
            continue;
        if (unit->unit.player_index != NONE)
            continue; // players are never enemies in Firefight
        if (unit->object.parent_object_index != NONE)
            continue; // a driver or gunner: the vehicle is the target
        if (!bot_is_enemy_team(my_team, unit->unit.team))
            continue;
        const real_point3d &c = unit->object.bounding_center;
        float d = dist3(eye, c);
        if (d > 60.0f)
            continue;
        // In view (a person's 110 degrees or so), or close enough to hear.
        float yaw_to = atan2f(c.y - eye.y, c.x - eye.x);
        float off = fabsf(angle_diff(brain.yaw, yaw_to));
        bool heard = d < 6.0f;
        if (off > 1.0f && !heard && index != brain.target_unit)
            continue;
        float score = d + off * 6.0f - (index == brain.target_unit ? 8.0f : 0.0f);
        // Keep the nearest few for the (costly) line-of-sight tests.
        if (list_count < 8) {
            list[list_count].unit_index = index;
            list[list_count].score = score;
            list_count++;
        } else {
            long worst = 0;
            for (long i = 1; i < 8; i++)
                if (list[i].score > list[worst].score)
                    worst = i;
            if (score < list[worst].score) {
                list[worst].unit_index = index;
                list[worst].score = score;
            }
        }
    }
    for (long pass = 0; pass < list_count; pass++) {
        long pick = -1;
        for (long i = 0; i < list_count; i++)
            if (list[i].unit_index != NONE && (pick < 0 || list[i].score < list[pick].score))
                pick = i;
        if (pick < 0)
            break;
        long index = list[pick].unit_index;
        float score = list[pick].score;
        list[pick].unit_index = NONE;
        unit_datum *unit = bot_unit(index);
        if (bot_clear_line(eye, unit->object.bounding_center, my_unit_index, index)) {
            best.unit_index = index;
            best.score = score;
            break;
        }
    }
    (void)now;
    return best.unit_index;
}

// Steering: the world direction `dir_yaw` at `speed` (0..1) as the stick's forward and left from where it looks.
static void bot_stick(float look_yaw, float dir_yaw, float speed, float *forward, float *left)
{
    float rel = angle_diff(look_yaw, dir_yaw);
    *forward = cosf(rel) * speed;
    *left = sinf(rel) * speed;
}

static void bot_think(long user_index, long player_index, player_action *action)
{
    s_bot_brain &brain = g_brains[user_index];
    player_datum *me = player_get(player_index);
    long my_unit_index = me ? me->unit_index : NONE;
    unit_datum *my_unit = bot_unit(my_unit_index);
    const long now = game_time_get();
    if (!my_unit || !bot_unit_alive(my_unit)) {
        brain.unit_index = NONE;
        return; // dead or not yet spawned: leave the (idle) controller action
    }
    if (!brain.active || brain.unit_index != my_unit_index)
        bot_brain_reset(brain, user_index, my_unit_index, my_unit);
    const float dt = game_time_globals->tick_length > 0.0f ? game_time_globals->tick_length : (1.0f / 30.0f);
    const s_bot_skill &skill = k_bot_skill[brain.tier];
    const s_bot_hand &hand = k_bot_hand[brain.tier];

    real_point3d eye;
    unit_get_camera_position(my_unit_index, &eye);
    const real_point3d &my_pos = my_unit->object.position;

    // Hurt just now?
    float vitality = my_unit->object.body_vitality + my_unit->object.shield_vitality;
    if (vitality < brain.last_vitality - 0.01f)
        brain.last_hurt_tick = now;
    brain.last_vitality = vitality;

    // The weapon in hand.
    long weapon_index = NONE;
    if (my_unit->unit.current_weapon_index >= 0 && my_unit->unit.current_weapon_index < 4)
        weapon_index = my_unit->unit.weapon_object_indices[my_unit->unit.current_weapon_index];
    weapon_datum *weapon = weapon_index != NONE ? (weapon_datum *)object_get(weapon_index) : 0;
    s_bot_weapon use;
    bot_weapon_read(weapon ? weapon->item.object.definition_index : (long)NONE, &use);

    // ---- 1. Who to fight
    long target = bot_pick_target(brain, my_unit_index, my_unit, eye, now);
    if (target != NONE) {
        if (target != brain.target_unit) {
            // Someone new: it takes a reaction time to take them in, a little less if it was fighting already.
            bool switching = brain.target_unit != NONE && now - brain.target_lost_tick < 15;
            brain.target_unit = target;
            brain.target_seen_tick = now;
            brain.target_ready_tick = now + bot_react_ticks(brain, switching ? -60.0f : 0.0f);
            brain.track_count = 0;
            brain.settle_due = true;
        }
        brain.target_lost_tick = now;
    } else if (brain.target_unit != NONE && now - brain.target_lost_tick > 45) {
        brain.target_unit = NONE;
    }
    unit_datum *enemy = (target != NONE) ? bot_unit(target) : 0;
    float enemy_dist = enemy ? dist3(eye, enemy->object.bounding_center) : 999.0f;
    if (enemy) {
        brain.track_head = (brain.track_head + 1) % BOT_TRACK_HISTORY;
        brain.track_pos[brain.track_head] = enemy->object.bounding_center;
        brain.track_vel[brain.track_head] = enemy->object.translational_velocity;
        if (brain.track_count < BOT_TRACK_HISTORY)
            brain.track_count++;
    }
    const bool ready = enemy && now >= brain.target_ready_tick;

    // ---- 2. Aim
    float desired_yaw = brain.yaw, desired_pitch = 0.0f;
    float drift_lerp = clampf(dt * 3.2f, 0.0f, 1.0f);
    {
        float amp = hand.steady;
        if (enemy && enemy_dist > 0.3f) {
            const real_vector3d &mv = my_unit->object.translational_velocity;
            const real_vector3d &ev = brain.track_vel[brain.track_head];
            real_vector3d line = { enemy->object.bounding_center.x - eye.x, enemy->object.bounding_center.y - eye.y,
                enemy->object.bounding_center.z - eye.z };
            float line_len = sqrtf(line.i * line.i + line.j * line.j + line.k * line.k);
            if (line_len > 0.3f) {
                real_vector3d rel = { ev.i - mv.i, ev.j - mv.j, ev.k - mv.k };
                float along = (rel.i * line.i + rel.j * line.j + rel.k * line.k) / line_len;
                float across2 = rel.i * rel.i + rel.j * rel.j + rel.k * rel.k - along * along;
                amp += hand.track * clampf(sqrtf(across2 > 0.0f ? across2 : 0.0f) / line_len, 0.0f, 0.5f);
            }
        }
        long hurt_age = now - brain.last_hurt_tick;
        if (hurt_age >= 0 && hurt_age < 15)
            amp += hand.hurt * (1.0f - (float)hurt_age / 15.0f);
        brain.hand_amp += (amp - brain.hand_amp) * clampf(dt * 5.0f, 0.0f, 1.0f);
        if (now >= brain.hand_next_tick) {
            brain.hand_goal_yaw = bot_bell();
            brain.hand_goal_pitch = bot_bell();
            brain.hand_lead_goal = 1.0f + bot_rand_signed() * hand.lead_slack;
            brain.hand_next_tick = now + 14 + (long)(bot_rand() % 18u);
        }
        brain.hand_u_yaw += (brain.hand_goal_yaw - brain.hand_u_yaw) * drift_lerp;
        brain.hand_u_pitch += (brain.hand_goal_pitch - brain.hand_u_pitch) * drift_lerp;
        brain.hand_lead += (brain.hand_lead_goal - brain.hand_lead) * drift_lerp;
        float settle_keep = 1.0f - clampf(dt * 3.5f, 0.0f, 1.0f);
        brain.settle_yaw *= settle_keep;
        brain.settle_pitch *= settle_keep;
    }
    float hand_yaw = brain.hand_u_yaw * brain.hand_amp + brain.settle_yaw;
    float hand_pitch = brain.hand_u_pitch * brain.hand_amp * 0.6f + brain.settle_pitch;
    float aim_err = 10.0f;
    real_point3d aim_point = eye;
    if (enemy && ready) {
        int delay = hand.track_delay;
        if (delay > brain.track_count - 1)
            delay = brain.track_count - 1;
        if (delay < 0)
            delay = 0;
        int sample = (brain.track_head - delay + BOT_TRACK_HISTORY) % BOT_TRACK_HISTORY;
        aim_point = brain.track_pos[sample];
        const real_vector3d &seen_vel = brain.track_vel[sample];
        float flight = 0.0f;
        if (weapon_index != NONE) {
            flight = weapon_estimate_time_to_target(weapon_index, 0, enemy_dist);
            if (!(flight >= 0.0f) || flight > 2.0f)
                flight = 0.0f;
            if (flight > 0.8f)
                flight = 0.8f;
        }
        float ahead = ((float)delay * dt + 0.9f / skill.aim_gain + flight * skill.lead_accuracy) * brain.hand_lead;
        aim_point.x += seen_vel.i * ahead;
        aim_point.y += seen_vel.j * ahead;
        aim_point.z += seen_vel.k * ahead * 0.5f;
        float dx = aim_point.x - eye.x, dy = aim_point.y - eye.y, dz = aim_point.z - eye.z;
        float hdist = sqrtf(dx * dx + dy * dy);
        float true_yaw = atan2f(dy, dx);
        float true_pitch = atan2f(dz, hdist > 0.05f ? hdist : 0.05f);
        if (brain.settle_due) {
            // The swing onto someone new ends a little off, by the size of the swing, and is then corrected.
            brain.settle_due = false;
            float swing = fabsf(angle_diff(brain.yaw, true_yaw)) + fabsf(true_pitch - brain.pitch);
            float off = clampf(swing * hand.settle, 0.0f, 0.10f);
            brain.settle_yaw = bot_bell() * off;
            brain.settle_pitch = bot_bell() * off * 0.5f;
            hand_yaw += brain.settle_yaw;
            hand_pitch += brain.settle_pitch;
        }
        desired_yaw = wrap_yaw(true_yaw + hand_yaw);
        desired_pitch = clampf(true_pitch + hand_pitch, -1.35f, 1.35f);
        // How far off the target the crosshair is, against how big the target looks.
        aim_err = fabsf(angle_diff(brain.yaw, true_yaw)) + fabsf(brain.pitch - true_pitch);
    }

    // ---- 3. Where to go
    long leader = bot_leader_unit();
    unit_datum *leader_unit = bot_unit(leader);
    real_point3d goal = my_pos;
    bool has_goal = false;
    float stop_at = 1.5f;
    if (leader_unit) {
        const real_point3d &lp = leader_unit->object.position;
        float leader_dist = dist3(my_pos, lp);
        float slack = enemy ? 12.0f : 5.0f; // fighting, it may range further from the leader
        if (leader_dist > slack) {
            goal = lp;
            has_goal = true;
            stop_at = 3.0f;
        }
    }
    if (!has_goal && enemy && ready) {
        // Keep the weapon's distance: close in from too far, back off from too near.
        float ideal = use.ideal;
        const real_point3d &ep = enemy->object.position;
        float d2 = dist2d(my_pos, ep);
        if (d2 > use.full * 0.9f || d2 > ideal * 1.6f) {
            goal = ep;
            has_goal = true;
            stop_at = ideal;
        }
    }
    if (!has_goal && !leader_unit && !enemy) {
        // Nobody to follow and nobody in sight: go and find them.
        if (now - brain.hunt_tick >= 30 || now < brain.hunt_tick) {
            brain.hunt_valid = bot_nearest_enemy(my_unit_index, my_unit, &brain.hunt_pos);
            brain.hunt_tick = now;
        }
        if (brain.hunt_valid) {
            goal = brain.hunt_pos;
            has_goal = true;
            stop_at = 2.0f; // unseen yet (above on a ledge, round a corner): keep going until it is
        }
    }

    float move_dir = brain.yaw, move_speed = 0.0f;
    if (has_goal && dist3(my_pos, goal) > stop_at) {
        bool replan = brain.route_count == 0 || now - brain.route_tick > 45 || dist3(goal, brain.route_goal) > 2.0f;
        if (replan && now - brain.route_tick > 8) {
            brain.route_count = bot_plan_route(my_unit_index, my_pos, goal, brain.route);
            brain.route_step = 0;
            brain.route_goal = goal;
            brain.route_tick = now;
        }
        real_point3d toward = goal;
        if (brain.route_count > 0) {
            // The next point along the route not yet reached.
            while (brain.route_step < brain.route_count - 1 && dist2d(my_pos, brain.route[brain.route_step]) < 0.8f)
                brain.route_step++;
            toward = brain.route[brain.route_step];
        }
        move_dir = atan2f(toward.y - my_pos.y, toward.x - my_pos.x);
        move_speed = 1.0f;
    } else if (enemy && ready) {
        // In the fight and at its distance: strafe, changing direction now and then, never a jitter.
        if (now >= brain.strafe_change_tick) {
            brain.strafe_dir = -brain.strafe_dir;
            brain.strafe_change_tick = now + 18 + (long)(bot_rand() % 30u);
        }
        float to_enemy = atan2f(enemy->object.position.y - my_pos.y, enemy->object.position.x - my_pos.x);
        move_dir = wrap_yaw(to_enemy + brain.strafe_dir * 1.5708f);
        move_speed = 0.8f;
        if (dist2d(my_pos, enemy->object.position) < use.ideal * 0.6f)
            move_dir = wrap_yaw(to_enemy + k_bot_pi + brain.strafe_dir * 0.6f); // back off
    }

    // Stuck: trying to move and not getting anywhere. Jump and side-step, then plan again.
    unsigned long flags = 0;
    if (now >= brain.stuck_check_tick) {
        if (move_speed > 0.5f && dist2d(my_pos, brain.stuck_pos) < 0.35f && now >= brain.unstick_until_tick) {
            brain.unstick_until_tick = now + 18;
            brain.unstick_yaw = wrap_yaw(move_dir + (bot_rand() & 1 ? 1.2f : -1.2f));
            brain.route_count = 0;
            flags |= 1ul << 1; // jump
        }
        brain.stuck_pos = my_pos;
        brain.stuck_check_tick = now + 30;
    }
    if (now < brain.unstick_until_tick) {
        move_dir = brain.unstick_yaw;
        move_speed = 1.0f;
    }

    // Looking: at the target in a fight, otherwise where it is going, or the way the leader looks.
    if (!(enemy && ready)) {
        if (move_speed > 0.5f)
            desired_yaw = move_dir;
        else if (leader_unit)
            desired_yaw = atan2f(leader_unit->unit.aiming_vector.j, leader_unit->unit.aiming_vector.i);
        desired_pitch = 0.0f;
    }
    float max_step = skill.aim_turn_rate * dt;
    float close_frac = clampf(skill.aim_gain * dt, 0.0f, 0.9f);
    if (!(enemy && ready)) {
        max_step *= 0.6f; // nobody whips round to look along a corridor
        close_frac *= 0.5f;
    }
    brain.yaw = wrap_yaw(brain.yaw + clampf(angle_diff(brain.yaw, desired_yaw) * close_frac, -max_step, max_step));
    brain.pitch = clampf(brain.pitch + clampf((desired_pitch - brain.pitch) * close_frac, -max_step, max_step),
        -1.4f, 1.4f);

    // ---- 4. Fire, melee, reload
    float primary = 0.0f;
    unsigned short buttons = 0;
    short rounds_loaded = weapon ? weapon->magazines[0].rounds_loaded : 0;
    short rounds_inventory = weapon ? weapon->magazines[0].rounds_inventory : 0;
    bool has_magazine = use.magazine_max > 0;
    bool dry = has_magazine && rounds_loaded <= 0;
    float heat = weapon ? weapon->heat : 0.0f;
    if (enemy && ready && weapon && !dry && heat < 0.9f) {
        float radius = 0.35f;
        float cone = atan2f(radius, enemy_dist > 0.5f ? enemy_dist : 0.5f) * 1.3f + 0.015f;
        bool in_reach = enemy_dist <= use.reach;
        bool clear = !bot_friend_in_line(my_unit_index, eye, enemy->object.bounding_center, enemy_dist);
        if (in_reach && clear && aim_err < cone) {
            if (use.automatic) {
                // Held; at the edge of its range fired in bursts, as people do.
                if (enemy_dist > use.full) {
                    if (now >= brain.burst_rest_until_tick && now >= brain.burst_until_tick) {
                        brain.burst_until_tick = now + 8 + (long)(bot_rand() % 8u);
                        brain.burst_rest_until_tick = brain.burst_until_tick + 6 + (long)(bot_rand() % 8u);
                    }
                    if (now < brain.burst_until_tick)
                        primary = 1.0f;
                } else {
                    primary = 1.0f;
                }
            } else if (now >= brain.next_tap_tick) {
                // A tap, then a person's pace to the next: no faster than the weapon fires, nor than a finger.
                primary = 1.0f;
                float interval = 1.0f / (use.rate > 0.5f ? use.rate : 2.0f);
                float finger = 0.17f + bot_rand_float() * 0.08f;
                if (interval < finger)
                    interval = finger;
                brain.next_tap_tick = now + 1 + (long)(interval / dt + 0.5f);
            }
        }
        if (primary > 0.0f)
            flags |= 1ul << 18;
    }
    // Melee: someone in lunge reach (the game's own pick, the action context's melee target).
    if (enemy && ready && action->action_context.melee_target_unit == target && enemy_dist < 1.6f &&
        now >= brain.melee_cooldown_tick)
    {
        flags |= 1ul << 5;
        brain.melee_cooldown_tick = now + 25 + bot_react_ticks(brain, 0.0f);
    }
    // Reload: a dry gun a reaction time after it goes dry; a low one when nobody is about.
    if (!dry) {
        brain.empty_since_tick = 0;
    } else if (brain.empty_since_tick == 0) {
        brain.empty_since_tick = now;
        brain.empty_ready_tick = now + bot_react_ticks(brain, 0.0f);
    }
    bool low = has_magazine && rounds_loaded < use.magazine_max / 2;
    if (weapon && rounds_inventory > 0 && now >= brain.reload_cooldown_tick &&
        ((dry && now >= brain.empty_ready_tick) || (low && !enemy && now - brain.target_lost_tick > 30)))
    {
        buttons |= 1u << 2;
        flags |= 1ul << 29;
        brain.reload_cooldown_tick = now + 55;
    }

    // ---- 5. The action
    float forward = 0.0f, left = 0.0f;
    bot_stick(brain.yaw, move_dir, move_speed, &forward, &left);
    action->unit_valid = 1;
    action->unit_flags = (unsigned char)(my_unit->unit.unit_input_flags & 0xFu);
    // The action's yaw is 0..2pi, as the controller's is: the lockstep packs it for that range, and a value outside
    // it spills into the buttons packed before it (every button down: a cinematic skip, a reload...).
    float yaw = brain.yaw;
    while (yaw < 0.0f)
        yaw += 2.0f * k_bot_pi;
    while (yaw >= 2.0f * k_bot_pi)
        yaw -= 2.0f * k_bot_pi;
    action->facing.yaw = yaw;
    action->facing.pitch = clampf(brain.pitch, -1.48f, 1.48f);
    action->move.x = clampf(forward, -1.0f, 1.0f);
    action->move.y = clampf(left, -1.0f, 1.0f);
    action->primary = primary;
    action->secondary = 0.0f;
    action->flags = flags;
    action->action_flags = buttons;
    action->velocity_exceeds_motion_tracker_threshold = move_speed > 0.5f;
}

// The parts of an action the bot decides: the sticks, the triggers and the buttons.
static void bot_apply_controls(const player_action &from, player_action *to)
{
    to->unit_valid = from.unit_valid;
    to->unit_flags = from.unit_flags;
    to->facing = from.facing;
    to->move = from.move;
    to->primary = from.primary;
    to->secondary = from.secondary;
    to->flags = from.flags;
    to->action_flags = from.action_flags;
    to->velocity_exceeds_motion_tracker_threshold = from.velocity_exceeds_motion_tracker_threshold;
}

extern "C" void port_ff_bot_action(long user_index, long player_index, player_action *action)
{
    if (user_index < 0 || user_index >= 4 || player_index == NONE)
        return;
    s_bot_brain &brain = g_brains[user_index];
    const long now = game_time_get();
    if (brain.active && brain.last_tick == now) {
        // Once a tick: the frames in between give the same sticks and buttons again. Only those: the rest of the
        // action (its commands, context, weapons) is this frame's own.
        if (brain.unit_index != NONE)
            bot_apply_controls(brain.action, action);
        return;
    }
    bot_think(user_index, player_index, action);
    brain.last_tick = now;
    brain.action = *action;
}
