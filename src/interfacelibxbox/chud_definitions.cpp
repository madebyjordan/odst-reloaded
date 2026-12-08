// interfacelibxbox/chud_definitions.obj: from the records 0x136268 0x4a3998 0x4a3a30
// @flags /TP /O2 /J /Oc
#include "tag_files/tag_groups.h"
#include "interface/chud/chud_definitions.h"

long s_chud_widget_animation_data::compute_type_duration_msec(long animation_index, bool looping)
{
    int duration_msec = 0;
    int handle = animations[animation_index].animation.index;
    if (handle != -1) {
        s_chud_animation_definition *definition = (s_chud_animation_definition *)tag_get('chad', handle);
        duration_msec = definition->period_msec;
        if (looping && !(definition->flags & 2) && !(definition->flags & 4))
            duration_msec = -1;
        if (!looping && ((definition->flags & 2) || (definition->flags & 4)))
            duration_msec = -1;
    }
    return duration_msec;
}

static __forceinline long chud_animation_state_duration(s_chud_widget_animation_data *anim, long state, bool looping)
{
    switch (state) {
    case 1: return anim->compute_type_duration_msec(0, looping);
    case 2: return anim->compute_type_duration_msec(1, looping);
    case 3: return anim->compute_type_duration_msec(2, looping);
    case 4: return anim->compute_type_duration_msec(3, looping);
    case 5: return anim->compute_type_duration_msec(4, looping);
    case 6: return anim->compute_type_duration_msec(5, looping);
    case 0: return -1;
    }
    return 0;
}
// @address 0x136268 ?compute_state_duration_msec@s_chud_widget_base@@QAAJJ_N@Z
// ODST 0x82143198: every element of the animation block (stride 0x78) contributes; the longest duration wins and a
// looping (-1) duration in any element makes the state open-ended. An empty block yields 0 for every state.
long s_chud_widget_base::compute_state_duration_msec(long state, bool looping)
{
    long result = 0;
    long count = animations.count;
    s_chud_widget_animation_data *elements = (s_chud_widget_animation_data *)animations.address;
    for (long index = 0; index < count; ++index) {
        long duration = chud_animation_state_duration(&elements[index], state, looping);
        if (result == -1)
            continue;
        if (duration == -1)
            result = -1;
        else if (duration > result)
            result = duration;
    }
    return result;
}

// @address 0x4a3a30 chud_animation_interpolate_reals
void chud_animation_interpolate_reals(const float *a, const float *b, float t, float *out, long count)
{
    for (long i = 0; i < count; i++)
        out[i] = a[i] + (b[i] - a[i]) * t;
}
