#ifndef SOUND_SOUND_MIX_DEFINITION_H
#define SOUND_SOUND_MIX_DEFINITION_H

#include <stddef.h>
#include "sound/game_sound_definitions.h"

struct s_sound_surround_mix_definition {
    real_decibel front;
    real_decibel rear;
};

struct s_sound_center_mix_definition {
    real_decibel front;
    real_decibel center;
};

// snmx global mix. ODST grew it from Halo 3's 0x48 bytes to 0x4c with a quad route to LFE gain after the stereo
// attenuation: retail 0x822fa930 (reset_platform_sound_mix) reads the solo fade delay/out/in at snmx +0x4c/+0x50/
// +0x54, the left/right bleed (blend) at +0x6c and the remote voice boost (gain) at global +0x48.
struct s_sound_global_mix_configuration {
    real_decibel mono_attenuation;
    real_decibel spatial_attenuation;
    real_decibel front_attenuation;
    s_sound_center_mix_definition center[2];
    real_decibel stereo_attenuation;
    real_decibel quad_route_to_lfe_gain; // ODST
    float solo_player_fade_out_delay;
    float solo_player_fade_out_time;
    float solo_player_fade_in_time;
    float default_looping_fade_time;
    float global_mix_values[4];
    float blend;
    float gain;
};

struct sound_manager_mix_definition {
    // Opaque leading mix settings, untouched by this unit.
    char mix_settings_storage[24];
    s_sound_surround_mix_definition first;
    s_sound_surround_mix_definition ambient;
    s_sound_global_mix_configuration global;
};

static_assert(sizeof(s_sound_global_mix_configuration) == 0x4c, "ODST SoundGlobalMixStruct is 0x4c bytes");
static_assert(offsetof(sound_manager_mix_definition, global) == 0x28, "snmx global mix");
static_assert(offsetof(sound_manager_mix_definition, global.solo_player_fade_out_delay) == 0x4c, "ODST snmx solo fade delay (0x822faa08)");
static_assert(offsetof(sound_manager_mix_definition, global.default_looping_fade_time) == 0x58, "ODST snmx game music fade time");
static_assert(offsetof(sound_manager_mix_definition, global.blend) == 0x6c, "ODST snmx left/right bleed (0x822fa9ac)");
static_assert(offsetof(s_sound_global_mix_configuration, gain) == 0x48, "ODST snmx remote voice boost (0x822fa9fc)");
static_assert(sizeof(sound_manager_mix_definition) == 0x74, "ODST SoundMix is 0x74 bytes");

#endif
