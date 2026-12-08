#ifndef AI_PERCEPTION_MODE_TYPES_H
#define AI_PERCEPTION_MODE_TYPES_H

// The perception mode selects the character's perception properties block element and the awareness gain row of
// get_awareness_delta. ODST added mode 4 (actor_get_perception_mode, 0x820bedd0): an actor whose squad's current
// task has style 3, while nothing more threatening than prop class 3 is around.
enum e_perception_mode {
    _perception_mode_alert = 0,
    _perception_mode_vehicle = 1,
    _perception_mode_focused = 2,
    _perception_mode_idle = 3,
    _perception_mode_task_style = 4,

    k_perception_mode_count
};

#endif // AI_PERCEPTION_MODE_TYPES_H
