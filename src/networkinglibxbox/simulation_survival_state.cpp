// PC only (no retail counterpart): distributed Firefight's state that no replicated entity carries. See
// include/networking/simulation_survival_state.h.
#if !defined(_XBOX) || defined(__clang__)
#include <string.h>
#include "networking/simulation_survival_state.h"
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
    long game_time;                             // the host's, so a client ignores a previous game's state
    unsigned char survival[0x28];               // s_survival_mode_globals up to the wave history
    long primary_skulls, secondary_skulls;
    bool bonus_timer_visible, bonus_timer_running;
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
static_assert(sizeof(s_survival_state_message) <= k_simulation_survival_state_message_size_max, "survival state size");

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

// The host's announcements this game.
long g_survival_event_total;
long g_survival_events[k_survival_state_event_count];
long g_survival_event_time = -1;

// The host's events that end the game.
long g_survival_global_event_total;
long g_survival_global_events[k_survival_state_event_count];

// The host's scripts' looping sound changes.
long g_survival_sound_total;
s_survival_state_sound g_survival_sounds[k_survival_state_sound_count];

// What the host sent last.
s_survival_state_message g_survival_sent;
long g_survival_sent_time = -1;

// The newest state a client received and has not applied, and the announcements it has shown.
s_survival_state_message g_survival_received;
bool g_survival_received_pending;
long g_survival_applied_time = -1;
long g_survival_events_shown = -1;
long g_survival_global_events_applied = -1;
long g_survival_sounds_applied = -1;
bool g_survival_showing_host_event;

void survival_state_build(s_survival_state_message *message)
{
    memset(message, 0, sizeof(*message));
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
    message->event_total = g_survival_event_total;
    memcpy(message->events, g_survival_events, sizeof(message->events));
    message->global_event_total = g_survival_global_event_total;
    memcpy(message->global_events, g_survival_global_events, sizeof(message->global_events));
    message->sound_total = g_survival_sound_total;
    memcpy(message->sounds, g_survival_sounds, sizeof(message->sounds));
}

// The two counters that move every tick (the clients run both themselves) don't make the state worth sending.
bool survival_state_changed(const s_survival_state_message &a, const s_survival_state_message &b)
{
    s_survival_state_message x = a, y = b;
    x.game_time = y.game_time = 0;
    x.player_globals.ticks = y.player_globals.ticks = 0;
    x.bonus_timer = y.bonus_timer = 0;
    return memcmp(&x, &y, sizeof(x)) != 0;
}

void survival_state_apply_sound(const s_survival_state_sound &sound)
{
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

} // namespace

void simulation_survival_state_queue_event(long name)
{
    c_simulation_world *world = survival_state_world();
    if (!world || !world->is_authority())
        return;
    const long now = game_time_get();
    if (now < g_survival_event_time)
        g_survival_event_total = 0;
    g_survival_event_time = now;
    g_survival_events[g_survival_event_total % k_survival_state_event_count] = name;
    ++g_survival_event_total;
}

void simulation_survival_state_queue_global_event(long event_type)
{
    if (event_type != 2 && event_type != 5)
        return;
    c_simulation_world *world = survival_state_world();
    if (!world || !world->is_authority() || !survival_state_available())
        return;
    g_survival_global_events[g_survival_global_event_total % k_survival_state_event_count] = event_type;
    ++g_survival_global_event_total;
    // Now: the game ends before the next simulation update.
    g_survival_sent_time = -1;
    simulation_survival_state_send();
}

void simulation_survival_state_queue_sound(long op, long definition_index, float value, long extra)
{
    if (definition_index == -1)
        return;
    c_simulation_world *world = survival_state_world();
    if (!world || !world->is_authority() || !survival_state_available())
        return;
    s_survival_state_sound &sound = g_survival_sounds[g_survival_sound_total % k_survival_state_sound_count];
    sound.op = op;
    sound.definition_index = definition_index;
    sound.value = value;
    sound.extra = extra;
    ++g_survival_sound_total;
}

void simulation_survival_state_send()
{
    c_simulation_world *world = survival_state_world();
    if (!world || !world->is_authority() || !survival_state_available())
        return;
    const long now = game_time_get();
    if (now < g_survival_event_time) {
        g_survival_event_total = 0;
        g_survival_global_event_total = 0;
        g_survival_sound_total = 0;
        g_survival_event_time = now;
    }
    if (now < g_survival_sent_time)
        g_survival_sent_time = -1;
    s_survival_state_message message;
    survival_state_build(&message);
    const long since = g_survival_sent_time < 0 ? 0x7fffffff : now - g_survival_sent_time;
    if (since < 2 || (since < 30 && !survival_state_changed(message, g_survival_sent)))
        return;
    s_simulation_world_view_iterator iterator;
    world->iterator_begin(&iterator, 20);
    c_simulation_view *view;
    while (world->iterator_next(&iterator, &view)) {
        if (view->established())
            view->send_message(_network_message_type_test, sizeof(message), &message, false);
    }
    g_survival_sent = message;
    g_survival_sent_time = now;
}

void simulation_survival_state_receive(c_network_channel *channel, long message_storage_size, const void *storage)
{
    if (message_storage_size != (long)sizeof(s_survival_state_message))
        return;
    const s_survival_state_message *message = (const s_survival_state_message *)storage;
    if (message->header.id != k_survival_state_identifier)
        return;
    c_simulation_view *view = simulation_get_remote_view_by_channel(channel);
    if (!view || !view->is_distributed() || !view->get_world() || view->get_world()->is_authority())
        return;
    g_survival_received = *message;
    g_survival_received_pending = true;
}

void simulation_survival_state_apply()
{
    if (!g_survival_received_pending)
        return;
    c_simulation_world *world = survival_state_world();
    if (!world || world->is_authority() || !survival_state_available())
        return;
    g_survival_received_pending = false;
    const s_survival_state_message &message = g_survival_received;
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
    // Announcements: the first state of a game only sets where they start.
    if (message.game_time < g_survival_applied_time) {
        g_survival_events_shown = -1;
        g_survival_global_events_applied = -1;
        g_survival_sounds_applied = -1;
    }
    g_survival_applied_time = message.game_time;
    if (g_survival_events_shown < 0 || message.event_total < g_survival_events_shown)
        g_survival_events_shown = message.event_total;
    long first = message.event_total - k_survival_state_event_count;
    if (first < g_survival_events_shown)
        first = g_survival_events_shown;
    for (long n = first; n < message.event_total; ++n) {
        NETWORK_TRACE("E event=%ld name=%08lx", n, (unsigned long)message.events[n % k_survival_state_event_count]);
        g_survival_showing_host_event = true;
        survival_mode_event_new(message.events[n % k_survival_state_event_count]);
        g_survival_showing_host_event = false;
    }
    g_survival_events_shown = message.event_total;
    if (g_survival_sounds_applied < 0 || message.sound_total < g_survival_sounds_applied)
        g_survival_sounds_applied = message.sound_total;
    long first_sound = message.sound_total - k_survival_state_sound_count;
    if (first_sound < g_survival_sounds_applied)
        first_sound = g_survival_sounds_applied;
    for (long n = first_sound; n < message.sound_total; ++n) {
        const s_survival_state_sound &sound = message.sounds[n % k_survival_state_sound_count];
        NETWORK_TRACE("L sound=%ld op=%ld definition=%08lx", n, sound.op, (unsigned long)sound.definition_index);
        survival_state_apply_sound(sound);
    }
    g_survival_sounds_applied = message.sound_total;
    if (g_survival_global_events_applied < 0 || message.global_event_total < g_survival_global_events_applied)
        g_survival_global_events_applied = message.global_event_total;
    for (long n = g_survival_global_events_applied; n < message.global_event_total; ++n)
        simulation_queue_game_global_event_apply_from_host(message.global_events[n % k_survival_state_event_count]);
    g_survival_global_events_applied = message.global_event_total;
}

bool simulation_survival_state_showing_host_event()
{
    return g_survival_showing_host_event;
}
#endif
