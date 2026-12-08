#ifndef OBJECTS_OBJECT_AI_PROPERTIES_H
#define OBJECTS_OBJECT_AI_PROPERTIES_H

#include <stddef.h>
// Shared tag element: path_obstacle_avoidance reads flags and size;
// actor_moving_ground reads the leap-jump speed at 0x0e.
struct object_ai_properties
{
    long flags;
    long ai_type_name;
    // ODST drops Halo 3's 4 pad bytes here (TagTool GameObject.AiProperty is 0xc for Halo3ODST).
    short size;
    short leap_jump_speed;
};
typedef char object_ai_properties_size[(sizeof(object_ai_properties) == 0x0c) ? 1 : -1];
typedef char object_ai_properties_jump_offset[(offsetof(object_ai_properties, leap_jump_speed) == 0x0a) ? 1 : -1];
#endif
