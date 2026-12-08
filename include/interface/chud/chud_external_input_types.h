#ifndef INTERFACE_CHUD_CHUD_EXTERNAL_INPUT_TYPES_H
#define INTERFACE_CHUD_CHUD_EXTERNAL_INPUT_TYPES_H

// Values consumed by CHUD widget external-input evaluation.
enum e_chud_external_input
{
    _chud_external_input_zero = 0,
    _chud_external_input_one = 1,
    _chud_external_input_time_byte = 2,
    _chud_external_input_time_modulo_100 = 3,
    _chud_external_input_shield_vitality = 4,
    _chud_external_input_recent_shield_vitality = 5,
    _chud_external_input_weapon_rounds_loaded = 6,
    _chud_external_input_weapon_rounds_total = 7,
    _chud_external_input_weapon_heat = 8,
    _chud_external_input_weapon_age = 9,
    _chud_external_input_animation_value = 10,
    _chud_external_input_zoom_level = 11,
    _chud_external_input_selected_grenade = 12,
    _chud_external_input_grenade_count = 13,
    _chud_external_input_weapon_charge = 14,
    _chud_external_input_own_score = 15,
    _chud_external_input_rival_score = 16,
    _chud_external_input_score_to_win = 17,
    _chud_external_input_flag_return_progress = 18,
    _chud_external_input_weapon_lock_fraction = 19,
    _chud_external_input_overshield_vitality_1 = 20,
    _chud_external_input_recent_overshield_vitality_1 = 21,
    _chud_external_input_overshield_vitality_2 = 22,
    _chud_external_input_recent_overshield_vitality_2 = 23,
    _chud_external_input_overshield_vitality_3 = 24,
    _chud_external_input_recent_overshield_vitality_3 = 25,
    _chud_external_input_facing_yaw = 26,
    _chud_external_input_facing_pitch = 27,
    _chud_external_input_target_distance = 28,
    _chud_external_input_target_height = 29,
    _chud_external_input_budget_fraction = 30,
    _chud_external_input_budget_remaining = 31,
    _chud_external_input_saved_film_duration = 32,
    _chud_external_input_saved_film_position = 33,
    _chud_external_input_saved_film_progress = 35,
    _chud_external_input_saved_film_buffered = 36,
    _chud_external_input_saved_film_rate = 37,
    _chud_external_input_metagame_time = 39,
    _chud_external_input_metagame_survival_time = 40,
    _chud_external_input_metagame_score_0 = 41,
    _chud_external_input_metagame_score_1 = 42,
    _chud_external_input_metagame_score_2 = 43,
    _chud_external_input_metagame_score_3 = 44,
    _chud_external_input_metagame_score_scale = 45,
    _chud_external_input_metagame_multiplier = 46,
    _chud_external_input_energy_fraction = 47,
    _chud_external_input_external_count = 48,
    _chud_external_input_external_value_0 = 49,
    _chud_external_input_external_value_1 = 50,
    _chud_external_input_external_value_2 = 51,
    _chud_external_input_metagame_bonus_round_index = 52,

    // Native codes for ODST-only inputs (see chud_external_input_from_odst).
    _chud_external_input_body_vitality = 0x100,
    _chud_external_input_recent_body_vitality = 0x101,
    _chud_external_input_odst_unsupported = 0x102,
};

// ODST ChudRenderExternalInput (retail evaluate_external_input 0x82143450, 0x53 cases) inserts body vitality (4)
// and recent body damage (5) after the four Halo 3 time inputs, so ODST 6..54 are Halo 3 4..52. ODST 55..82 add
// compass target, survival set/round/wave/lives/bonus and achievement inputs.
enum
{
    _chud_external_input_odst_body_vitality = 4,
    _chud_external_input_odst_recent_body_vitality = 5,
    _chud_external_input_odst_first_shifted = 6,
    _chud_external_input_odst_last_shifted = 54,
    k_chud_external_input_odst_count = 0x53,
};

static __forceinline long chud_external_input_from_odst(long input)
{
    if (input < _chud_external_input_odst_body_vitality)
        return input;
    if (input == _chud_external_input_odst_body_vitality)
        return _chud_external_input_body_vitality;
    if (input == _chud_external_input_odst_recent_body_vitality)
        return _chud_external_input_recent_body_vitality;
    if (input <= _chud_external_input_odst_last_shifted)
        return input - 2;
    return _chud_external_input_odst_unsupported;
}

#endif
