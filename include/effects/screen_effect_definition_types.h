#ifndef EFFECTS_SCREEN_EFFECT_DEFINITION_TYPES_H
#define EFFECTS_SCREEN_EFFECT_DEFINITION_TYPES_H

#include <stddef.h>
#include "math/function_definitions.h"
#include "tag_files/tag_types.h"

struct s_light_response_function
{
    c_function_definition definition;
};

// ODST layout (TagTool AreaScreenEffect.ScreenEffectBlock, Halo3ODST 0xe8): 16-bit flags and hidden flags, a delay
// before the lifetime, input and range variables and an object falloff function ahead of the values.
struct s_screen_effect_response
{
    long pad0;                                      // name
    unsigned short flags;
    unsigned short hidden_flags;
    float input_limit;                              // maximum distance
    s_light_response_function input_function;       // distance falloff
    float delay;
    union { float lifespan; float divisor; };
    s_light_response_function scale_function;       // time evolution
    s_light_response_function angle_function;
    long input_variable;
    long range_variable;
    s_light_response_function object_falloff_function;
};

struct render_objects_static_lighting_screen_effect
{
    s_screen_effect_response response;
    float values[14];       // exposure boost .. color floor, as Halo 3
    float odst_values[10];  // tron through HUD fade
    float field_of_view_in;
    float field_of_view_out;
    float screen_shake;
    s_tag_reference screen_shader;
};

struct render_objects_static_lighting_screen_effect_definition
{
    unsigned short global_flags;                    // ODST
    unsigned short global_hidden_flags;             // ODST
    long count;
    TAG_POINTER(render_objects_static_lighting_screen_effect) effects;
    TAG_POINTER(void) effects_definition;
};

typedef char screen_effect_response_lifespan_offset[(offsetof(s_screen_effect_response, lifespan) == 0x24) ? 1 : -1];
static_assert(offsetof(render_objects_static_lighting_screen_effect, field_of_view_in) == 0xcc, "ODST FOV in");
static_assert(offsetof(render_objects_static_lighting_screen_effect, field_of_view_out) == 0xd0, "ODST FOV out");
typedef char screen_effect_size[(sizeof(render_objects_static_lighting_screen_effect) == 0xe8) ? 1 : -1];

#endif
