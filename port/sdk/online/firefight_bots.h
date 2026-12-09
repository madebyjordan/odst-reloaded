// port/sdk/online/firefight_bots.h: bot squadmates for Firefight (firefight_bots.cpp).
//
// A bot is a local player of the host machine, like a split-screen guest: the host's game decides its actions each
// tick and the lockstep sends them to every machine as it does any player's, so clients (other ODST ports included)
// see an ordinary host with extra local players and need no bot code. A bot gets no split-screen view and no HUD.
// Only the host runs the bot code, and it only reads the game: the simulation sees nothing but the bot's buttons.
//
// Called from src/ through include/game/firefight_bots_hooks.h.
#ifndef PORT_ONLINE_FIREFIGHT_BOTS_H
#define PORT_ONLINE_FIREFIGHT_BOTS_H

struct player_action;

#ifdef __cplusplus
extern "C" {
#endif

// Whether local input user `user_index` (0..3) is a bot on this machine.
bool port_ff_bot_user(long user_index);
// How many views to draw for `local_player_count` local players: the bots, which come after the humans in user
// order, get none (user 0 keeps its view in a run where bots drive every player).
long port_ff_bot_view_count(long local_player_count);
// Replaces the action a bot user's controller built (`action`) with the bot's own for this tick.
void port_ff_bot_action(long user_index, long player_index, player_action *action);
// Once a main-loop frame: in a Firefight lobby this machine leads (the Firefight Bots setting), signs bots in on free
// controllers to fill the empty places and out again as people join; out of any party, signs them all out.
void port_ff_bots_tick(void);

#ifdef __cplusplus
}
#endif

#endif // PORT_ONLINE_FIREFIGHT_BOTS_H
