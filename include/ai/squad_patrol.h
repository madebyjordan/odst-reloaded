#ifndef AI_SQUAD_PATROL_H
#define AI_SQUAD_PATROL_H

struct path_input;

enum e_squad_patrol_phase {
    _patrol_idle = 0,
    _patrol_travel = 1,
    _patrol_search = 2,
    _patrol_pause = 3,
    _patrol_ready_to_move = 4,
    _patrol_combat = 5,
    _patrol_postcombat = 6,
};

void squad_patrol_initialize();
void squad_patrol_initialize_for_new_map();
void squad_patrol_update();
bool squad_patrol_actor_at_point(long actor_index, short point);
bool squad_patrol_get_squad_state(long squad_index, short *phase, short *point);
void squad_patrol_actor_clear(long actor_index);
void squad_patrol_actor_clear_waypoint(long actor_index);
void squad_patrol_actor_set_arrived(long actor_index, bool arrived);
bool squad_patrol_actor_has_arrived(long actor_index);
void squad_patrol_actor_update_waypoint(long actor_index);
void squad_patrol_actor_copy_path_waypoints(long actor_index, path_input *input);
float squad_patrol_clump_throttle_scale(long actor_index, const float *movement_direction_xy);
void squad_patrol_on_squad_emptied(long squad_index);

#endif
