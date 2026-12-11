// PC only (no retail counterpart): distributed Firefight's state that no replicated entity carries. See
// include/networking/simulation_survival_state.h.
#if !defined(_XBOX) || defined(__clang__)
#include <string.h>
#include "networking/simulation_survival_state.h"
#include "networking/simulation_survival_protocol.h"
#include "networking/messages/network_message_type_collection.h"
#include "networking/messages/network_messages_test.h"
#include "networking/network_trace.h"
#include "simulation/simulation.h"
#include "simulation/simulation_globals.h"
#include "simulation/simulation_world_types.h"
#include "simulation/simulation_view.h"
#include "game/game_globals_storage.h"
#include "memory/tls_globals.h"
#include "game/game_time_access.h"
#include "game/game_engine_survival.h"
#include "game/odst_tls_globals.h"
#include "game/campaign_metagame_globals.h"
#include "game/campaign_metagame_player_types.h"
#include "interface/user_interface_pda.h"
#include "sound/game_sound.h"
#include "sound/scripted_looping_sound.h"
#include "sound/game_sound_types.h"
#include "sound/game_looping_sound_data.h"
#include "tag_files/tag_groups.h"
#include "memory/data.h"

namespace {

enum { k_survival_state_identifier = 0xf1f5, k_survival_state_event_count = 8, k_survival_state_sound_count = 16 };

struct s_survival_state_sound
{
    long op, definition_index;
    float value;
    long extra;
};

struct s_survival_state_player
{
    unsigned char identifier[8];
    long pending, total, bonus, score, timer0, points, timer1, last_delta, timer2, ai_kills, total_kills;
    unsigned char valid;
};

struct s_survival_state_message
{
    s_network_message_test header;              // retail's 8 bytes; id is k_survival_state_identifier
    long game_time;
    unsigned char survival[0x28];               // s_survival_mode_globals up to the wave history
    long primary_skulls, secondary_skulls;
    unsigned char bonus_timer_visible, bonus_timer_running;
    long bonus_timer, bonus_target, bonus_start_score, bonus_score;
    s_campaign_metagame_player_globals player_globals;
    s_survival_state_player players[4];
    long event_total;                           // announcements the host has made this game
    long events[k_survival_state_event_count];  // the newest, event n at events[n % count]
    long global_event_total;                    // events that end the game the host has applied this game
    long global_events[k_survival_state_event_count];
    long sound_total;                           // looping sound changes the host's scripts have made this game
    s_survival_state_sound sounds[k_survival_state_sound_count];
};
static_assert(sizeof(s_survival_state_message) == 740, "original beta wire format");

enum { k_compact_request = 0xf1f6, k_compact_state = 0xf1f7, k_medal_count = 16 };

struct s_medal
{
    unsigned char identifier[8];
    unsigned char medal;
};

struct s_snapshot
{
    s_survival_state_message state;
    long medal_total;
    s_medal medals[k_medal_count];
};
static_assert(sizeof(s_snapshot) == 888, "compact snapshot wire layout");

struct s_request
{
    s_network_message_test header;
    unsigned __int64 game_instance;
};

struct s_compact_message
{
    s_request request;
    survival_protocol::packed_state<s_snapshot> payload;
};
static_assert(sizeof(s_compact_message) <= k_simulation_survival_state_message_size_max, "compact snapshot size");

bool survival_state_available()
{
    const game_globals_storage *globals = tls_game_globals();
    return globals && globals->options.survival_mode_enabled && g_survival_mode_globals && g_odst_map_state &&
        g_campaing_metagame_globals;
}

c_simulation_world *survival_state_world()
{
    c_simulation_world *world = (c_simulation_world *)g_simulation_globals.world;
    return world && world->is_distributed() ? world : 0;
}

// A view slot can be reused. A new connection must establish its own capability and receive a fresh snapshot.
struct s_recipient
{
    long datum;
    unsigned long connection;
    bool compact, sent;
    s_snapshot last;
};

s_recipient g_recipients[15];
s_snapshot g_host;
s_snapshot g_received;
bool g_pending, g_have_state, g_compact;
unsigned long g_requested_connection;
bool g_requested;
long g_events_shown, g_global_events_applied, g_sounds_applied, g_medals_shown;
bool g_survival_showing_host_event;

s_recipient &recipient_for(const c_simulation_view *view)
{
    s_recipient &recipient = g_recipients[view->get_world_view_index()];
    if (recipient.datum != view->m_view_datum_index || recipient.connection != view->get_connection_identifier()) {
        memset(&recipient, 0, sizeof(recipient));
        recipient.datum = view->m_view_datum_index;
        recipient.connection = view->get_connection_identifier();
    }
    return recipient;
}

void survival_state_build(s_survival_state_message *message)
{
    message->header.in_sequence = true;
    message->header.id = k_survival_state_identifier;
    message->game_time = game_time_get();
    memcpy(message->survival, g_survival_mode_globals, sizeof(message->survival));
    const game_options &options = tls_game_globals()->options;
    message->primary_skulls = options.primary_skulls;
    message->secondary_skulls = options.secondary_skulls;
    message->bonus_timer_visible = g_odst_map_state->bonus_timer_visible;
    message->bonus_timer_running = g_odst_map_state->bonus_timer_running;
    message->bonus_timer = g_odst_map_state->bonus_timer;
    message->bonus_target = g_odst_map_state->bonus_target;
    message->bonus_start_score = g_odst_map_state->bonus_start_score;
    message->bonus_score = g_odst_map_state->bonus_score;
    message->player_globals = g_campaign_metagame_player_globals;
    for (long i = 0; i < 4; ++i) {
        const s_campaing_metagame_player &from = g_campaing_metagame_globals->players[i];
        s_survival_state_player &to = message->players[i];
        memcpy(to.identifier, from.identifier, sizeof(to.identifier));
        to.pending = from.pending;
        to.total = from.total;
        to.bonus = from.bonus;
        to.score = from.score;
        to.timer0 = from.timer0;
        to.points = from.points;
        to.timer1 = from.timer1;
        to.last_delta = from.last_delta;
        to.timer2 = from.timer2;
        to.ai_kills = from.ai_kills;
        to.total_kills = from.total_kills;
        to.valid = from.valid;
    }
}

// Compare against the timers the client can advance on its own. A reset, pause or correction still goes out.
bool survival_state_changed(const s_snapshot &current, const s_snapshot &last)
{
    s_snapshot expected = last;
    s_survival_state_message &state = expected.state;
    const long elapsed = current.state.game_time - state.game_time;
    state.game_time = current.state.game_time;
    state.player_globals.ticks = current.state.player_globals.ticks;
    if (state.bonus_timer_running)
        state.bonus_timer = survival_protocol::countdown(state.bonus_timer, elapsed);
    for (auto &player : state.players) {
        player.timer0 = survival_protocol::countdown(player.timer0, elapsed);
        player.timer1 = survival_protocol::countdown(player.timer1, elapsed);
        player.timer2 = survival_protocol::countdown(player.timer2, elapsed);
    }
    return memcmp(&current, &expected, sizeof(current)) != 0;
}

void survival_state_apply_sound(const s_survival_state_sound &sound)
{
    if (!tag_try_and_get_unsafe('lsnd', sound.definition_index))
        return;
    switch (sound.op) {
    case _simulation_survival_sound_start:
        scripted_looping_sound_start_with_effect(sound.definition_index, -1, sound.value, sound.extra);
        break;
    case _simulation_survival_sound_stop:
        scripted_looping_sound_stop_internal(sound.definition_index, (e_looping_sound_fadeout_type)sound.extra);
        break;
    case _simulation_survival_sound_alternate:
    case _simulation_survival_sound_scale: {
        const long index = scripted_looping_sound_get_sound_index(sound.definition_index);
        if (index == -1)
            break;
        game_looping_sound_datum *looping_sound = datum_get<game_looping_sound_datum>(game_looping_sound_data, index);
        if (sound.op == _simulation_survival_sound_alternate)
            looping_sound->flags.set(4, sound.extra != 0);
        else
            looping_sound->scale = sound.value;
        break;
    }
    }
}

void send_state(bool urgent)
{
    c_simulation_world *world = survival_state_world();
    if (!world || !world->is_authority() || !survival_state_available())
        return;
    survival_state_build(&g_host.state);
    s_simulation_world_view_iterator iterator;
    world->iterator_begin(&iterator, 20);
    c_simulation_view *view;
    while (world->iterator_next(&iterator, &view)) {
        if (!view->established())
            continue;
        s_recipient &peer = recipient_for(view);
        const long elapsed = g_host.state.game_time - peer.last.state.game_time;
        if (!urgent && peer.sent && elapsed >= 0 &&
            (elapsed < 2 || (elapsed < 30 && !survival_state_changed(g_host, peer.last))))
            continue;
        // Coalesce routine changes while this channel drains. Never hold up the other views or an end-game event.
        if (!urgent && view->observer_channel_backlogged(_network_message_type_test)) {
            view->observer_channel_set_waiting_on_backlog(_network_message_type_test);
            continue;
        }
        long size = sizeof(g_host.state);
        if (peer.compact) {
            s_compact_message message;
            message.request.header.in_sequence = true;
            message.request.header.id = k_compact_state;
            message.request.game_instance = tls_game_globals()->options.game_instance;
            size = sizeof(message.request) + message.payload.encode(g_host);
            view->send_message(_network_message_type_test, size, &message, false);
        } else {
            view->send_message(_network_message_type_test, size, &g_host.state, false);
        }
        NETWORK_TRACE("F send tick=%ld view=%ld bytes=%ld compact=%d", g_host.state.game_time,
            view->get_world_view_index(), size, peer.compact);
        peer.last = g_host;
        peer.sent = true;
    }
}

} // namespace

void simulation_survival_state_reset()
{
    memset(g_recipients, 0, sizeof(g_recipients));
    memset(&g_host, 0, sizeof(g_host));
    memset(&g_received, 0, sizeof(g_received));
    g_pending = g_have_state = g_compact = g_requested = false;
    g_events_shown = g_global_events_applied = g_sounds_applied = g_medals_shown = 0;
    g_survival_showing_host_event = false;
}

void simulation_survival_state_queue_event(long name)
{
    c_simulation_world *world = survival_state_world();
    if (!world || !world->is_authority() || !survival_state_available())
        return;
    g_host.state.events[g_host.state.event_total++ % k_survival_state_event_count] = name;
}

void simulation_survival_state_queue_medal(const unsigned char *identifier, long medal)
{
    c_simulation_world *world = survival_state_world();
    if (!world || !world->is_authority() || !survival_state_available() ||
        (unsigned long)medal >= k_campaign_metagame_medal_count)
        return;
    s_medal &entry = g_host.medals[g_host.medal_total++ % k_medal_count];
    memcpy(entry.identifier, identifier, sizeof(entry.identifier));
    entry.medal = (unsigned char)medal;
}

void simulation_survival_state_queue_global_event(long event_type)
{
    if (event_type != 2 && event_type != 5)
        return;
    c_simulation_world *world = survival_state_world();
    if (!world || !world->is_authority() || !survival_state_available())
        return;
    g_host.state.global_events[g_host.state.global_event_total++ % k_survival_state_event_count] = event_type;
    send_state(true); // The game can end before another simulation update.
}

void simulation_survival_state_queue_sound(long op, long definition_index, float value, long extra)
{
    if (definition_index == -1)
        return;
    c_simulation_world *world = survival_state_world();
    if (!world || !world->is_authority() || !survival_state_available())
        return;
    s_survival_state_sound &sound = g_host.state.sounds[g_host.state.sound_total % k_survival_state_sound_count];
    sound.op = op;
    sound.definition_index = definition_index;
    sound.value = value;
    sound.extra = extra;
    ++g_host.state.sound_total;
}

void simulation_survival_state_send()
{
    send_state(false);
}

void simulation_survival_state_receive(c_network_channel *channel, long size, const void *storage)
{
    if (size < (long)sizeof(s_request) || size > k_simulation_survival_state_message_size_max)
        return;
    c_simulation_view *view = simulation_get_remote_view_by_channel(channel);
    c_simulation_world *world = survival_state_world();
    if (!world || !view || !view->is_distributed() || view->get_world() != world ||
        (unsigned long)view->get_world_view_index() >= NUMBEROF(g_recipients) || !survival_state_available())
        return;
    const s_request &request = *(const s_request *)storage;
    if (!request.header.in_sequence)
        return;
    const unsigned __int64 instance = tls_game_globals()->options.game_instance;
    if (world->is_authority()) {
        if (view->is_client_view() && size == sizeof(s_request) &&
            request.header.id == k_compact_request && request.game_instance == instance) {
            s_recipient &peer = recipient_for(view);
            if (!peer.compact) {
                peer.compact = true;
                peer.sent = false;
            }
        }
        return;
    }
    if (view != world->get_authority_view())
        return;

    s_snapshot next = {};
    const bool compact = request.header.id == k_compact_state;
    if (compact) {
        const auto &message = *(const s_compact_message *)storage;
        if (request.game_instance != instance || !message.payload.decode(size - sizeof(s_request), next) ||
            next.state.header.id != k_survival_state_identifier)
            return;
    } else if (!g_compact && request.header.id == k_survival_state_identifier && size == sizeof(next.state)) {
        next.state = *(const s_survival_state_message *)storage;
    } else {
        return;
    }

    // Compare to the latest *received* snapshot, including updates still waiting for the next simulation tick.
    // A win and shutdown can legitimately arrive in two messages for the same tick.
    const auto &state = next.state;
    const auto &last = g_received.state;
    if (state.game_time < last.game_time || state.event_total < last.event_total || state.sound_total < last.sound_total ||
        state.global_event_total < last.global_event_total || next.medal_total < g_received.medal_total ||
        (g_have_state && compact == g_compact && state.game_time == last.game_time &&
            state.global_event_total == last.global_event_total))
        return;
    if (!g_have_state && !compact) {
        // Original beta hosts may carry history over from a previous game. Keep their initial baseline semantics.
        g_events_shown = state.event_total;
        g_sounds_applied = state.sound_total;
        g_global_events_applied = state.global_event_total;
    }
    g_received = next;
    g_pending = g_have_state = true;
    g_compact = compact;
    NETWORK_TRACE("F recv tick=%ld bytes=%ld compact=%d", state.game_time, size, compact);
}

void simulation_survival_state_tick_timers()
{
    if (!g_have_state || !survival_state_available())
        return;
    if (g_odst_map_state->bonus_timer_running && g_odst_map_state->bonus_timer > 0)
        --g_odst_map_state->bonus_timer;
    if (g_campaign_metagame_player_globals.active)
        ++g_campaign_metagame_player_globals.ticks;
    for (auto &player : g_campaing_metagame_globals->players) {
        if (player.timer0 > 0) --player.timer0;
        if (player.timer1 > 0) --player.timer1;
        if (player.timer2 > 0) --player.timer2;
    }
}

void simulation_survival_state_apply()
{
    c_simulation_world *world = survival_state_world();
    if (!world || world->is_authority() || !survival_state_available())
        return;
    // The channel delivers ordered messages reliably. Original beta hosts ignore this short request.
    c_simulation_view *view = world->get_authority_view();
    if (!view || !view->established())
        return;
    if (!g_requested || g_requested_connection != view->get_connection_identifier()) {
        s_request request = {};
        request.header.in_sequence = true;
        request.header.id = k_compact_request;
        request.game_instance = tls_game_globals()->options.game_instance;
        view->send_message(_network_message_type_test, sizeof(request), &request, false);
        g_requested = true;
        g_requested_connection = view->get_connection_identifier();
    }
    if (!g_pending)
        return;
    g_pending = false;
    const s_survival_state_message &message = g_received.state;
    memcpy(g_survival_mode_globals, message.survival, sizeof(message.survival));
    game_options &options = tls_game_globals()->options;
    options.primary_skulls = message.primary_skulls;
    options.secondary_skulls = message.secondary_skulls;
    g_odst_map_state->bonus_timer_visible = message.bonus_timer_visible;
    g_odst_map_state->bonus_timer_running = message.bonus_timer_running;
    g_odst_map_state->bonus_timer = message.bonus_timer;
    g_odst_map_state->bonus_target = message.bonus_target;
    g_odst_map_state->bonus_start_score = message.bonus_start_score;
    g_odst_map_state->bonus_score = message.bonus_score;
    g_campaign_metagame_player_globals = message.player_globals;
    for (long i = 0; i < 4; ++i) {
        const s_survival_state_player &from = message.players[i];
        s_campaing_metagame_player &to = g_campaing_metagame_globals->players[i];
        memcpy(to.identifier, from.identifier, sizeof(to.identifier));
        to.pending = from.pending;
        to.total = from.total;
        to.bonus = from.bonus;
        to.score = from.score;
        to.timer0 = from.timer0;
        to.points = from.points;
        to.timer1 = from.timer1;
        to.last_delta = from.last_delta;
        to.timer2 = from.timer2;
        to.ai_kills = from.ai_kills;
        to.total_kills = from.total_kills;
        to.valid = from.valid;
    }
    // Only replay entries still present in each ring, including on the very first compact snapshot.
    using survival_protocol::first_unseen;
    for (long n = first_unseen(g_events_shown, message.event_total, k_survival_state_event_count);
         n < message.event_total; ++n) {
        NETWORK_TRACE("E event=%ld name=%08lx", n, (unsigned long)message.events[n % k_survival_state_event_count]);
        g_survival_showing_host_event = true;
        survival_mode_event_new(message.events[n % k_survival_state_event_count]);
        g_survival_showing_host_event = false;
    }
    g_events_shown = message.event_total;
    for (long n = first_unseen(g_sounds_applied, message.sound_total, k_survival_state_sound_count);
         n < message.sound_total; ++n) {
        const s_survival_state_sound &sound = message.sounds[n % k_survival_state_sound_count];
        NETWORK_TRACE("L sound=%ld op=%ld definition=%08lx", n, sound.op, (unsigned long)sound.definition_index);
        survival_state_apply_sound(sound);
    }
    g_sounds_applied = message.sound_total;
    for (long n = first_unseen(g_medals_shown, g_received.medal_total, k_medal_count);
         n < g_received.medal_total; ++n) {
        const s_medal &entry = g_received.medals[n % k_medal_count];
        survival_mode_show_host_medal(entry.identifier, entry.medal);
    }
    g_medals_shown = g_received.medal_total;
    for (long n = first_unseen(g_global_events_applied, message.global_event_total, k_survival_state_event_count);
         n < message.global_event_total; ++n)
        simulation_queue_game_global_event_apply_from_host(message.global_events[n % k_survival_state_event_count]);
    g_global_events_applied = message.global_event_total;
}

bool simulation_survival_state_showing_host_event()
{
    return g_survival_showing_host_event;
}
#endif
