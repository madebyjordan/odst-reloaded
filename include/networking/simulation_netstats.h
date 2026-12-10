#ifndef NETWORKING_SIMULATION_NETSTATS_H
#define NETWORKING_SIMULATION_NETSTATS_H

// PC only: how a networked game went, written to the log while it is played (src/networkinglibxbox/simulation_netstats.cpp).
// Every networked Campaign or Firefight game writes, on every machine:
//   "net game ...": at the start, the netcode, this machine's role and the other machines;
//   "net <time> ...": every 10 seconds, how the game kept up, frame hitches, the Firefight wave and lives, and how
//     this machine's view of the game was corrected; then a line for each other machine: ping, jitter, packet loss,
//     bandwidth and throttling;
//   "net snap ...": a predicted player's own character or vehicle put back where the host has it (a rubber band);
//   "net end ...": a summary when the game is over.
// It only reads the game's state: nothing in the simulation changes because of it.

#if !defined(_XBOX) || defined(__clang__)

union real_point3d;

// Once a frame, from simulation_update.
void simulation_netstats_update();

// The game is over (simulation_dispose_from_old_map): its summary.
void simulation_netstats_game_over();

// simulation_apply_position_update is about to apply an update from another machine to an object. `context` and
// `result` are e_simulation_game_position_update_context and _result; `attached` is true when the object is inside
// another one (a passenger), whose updates are ignored.
void simulation_netstats_position_update(long object_index, long context, long result, const real_point3d *position,
    bool attached);

#endif

#endif // NETWORKING_SIMULATION_NETSTATS_H
