#ifndef NETWORKING_SIMULATION_SURVIVAL_STATE_H
#define NETWORKING_SIMULATION_SURVIVAL_STATE_H

// PC only: distributed Firefight's state that has no replicated entity (lives, wave, multipliers, bonus round, score,
// skulls and the HUD's announcements). New clients request compact snapshots with medal pop-ups. Until that
// request, the host sends the original beta format. Both use the beta's variable-size "test" channel message.

class c_network_channel;

enum { k_simulation_survival_state_message_size_max = 1024 };

// Forget all cursors and connections, even when the new game's clock has caught up with the previous game.
void simulation_survival_state_reset();
// The host sends each established view its initial state, changes and a once-a-second refresh.
void simulation_survival_state_send();
// A client, once a simulation update: copies the newest state the host sent into this machine's game.
void simulation_survival_state_apply();
// A client, from the channel message handler: keeps a test message's state when the host's view sent it.
void simulation_survival_state_receive(c_network_channel *channel, long message_storage_size, const void *message);
// The host, from survival_mode_event_new: queues an announcement for the clients to show.
void simulation_survival_state_queue_event(long name);
// Notify only the local output users matching the awarded player's identifier. Scoring stays on the host.
void simulation_survival_state_queue_medal(const unsigned char *identifier, long medal);
void survival_mode_show_host_medal(const unsigned char *identifier, long medal);
void simulation_survival_state_tick_timers();
// The host, from simulation_queue_game_global_event_apply: queues an event that ends the game (won, shut down) for
// the clients to apply (simulation_queue_game_global_event_apply_from_host).
void simulation_survival_state_queue_global_event(long event_type);
void simulation_queue_game_global_event_apply_from_host(long event_type);
// The host, from its scripts' looping sounds (game_sound.cpp, hs_function.cpp): a looping sound the clients start,
// stop, switch to its alternate or scale too. Only sounds attached to no object (music and the like).
enum e_simulation_survival_sound_op
{
    _simulation_survival_sound_start = 1,       // value: scale, extra: effect label
    _simulation_survival_sound_stop,            // extra: fade-out type
    _simulation_survival_sound_alternate,       // extra: on
    _simulation_survival_sound_scale,           // value: scale
};
void simulation_survival_state_queue_sound(long op, long definition_index, float value, long extra);
// survival_mode_event_new: true while a client shows an announcement the host sent.
bool simulation_survival_state_showing_host_event();

#endif
