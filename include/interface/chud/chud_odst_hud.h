#ifndef INTERFACE_CHUD_ODST_HUD_H
#define INTERFACE_CHUD_ODST_HUD_H

#include "game/game_engine_survival.h"

enum e_odst_hud_input
{
    _odst_hud_user_target = 55, _odst_hud_user_bearing, _odst_hud_user_distance,
    _odst_hud_target, _odst_hud_bearing, _odst_hud_distance,
    _odst_hud_set, _odst_hud_round, _odst_hud_wave, _odst_hud_lives,
    _odst_hud_bonus_time, _odst_hud_bonus_score, _odst_hud_multiplier,
    _odst_hud_achievement_current = 68, _odst_hud_achievement_goal = 73, _odst_hud_achievement_icon = 78,
    k_odst_hud_input_count = 83
};

struct s_chud_odst_achievement
{
    long current, goal, icon;
};

inline float chud_odst_achievement_input(const s_chud_odst_achievement (&slots)[5], long input)
{
    const long channel = input - _odst_hud_achievement_current;
    if ((unsigned long)channel >= 15)
        return 0.0f;
    const s_chud_odst_achievement &slot = slots[channel % 5];
    if (input >= _odst_hud_achievement_icon) return (float)slot.icon;
    if (input >= _odst_hud_achievement_goal) return (float)slot.goal;
    return (float)slot.current;
}

struct s_chud_odst_achievement_definition
{
    long achievement, flags, level_name, goal, icon_flags, icon;
};
static_assert(sizeof(s_chud_odst_achievement_definition) == 0x18 &&
    offsetof(s_chud_odst_achievement_definition, icon) == 0x14, "achi, ODST 0x823fe100");

inline unsigned short chud_odst_state_bit(long value)
{
    return (unsigned long)value < 16 ? (unsigned short)(1u << value) : 0;
}

inline unsigned short chud_odst_survival_word(const s_survival_mode_globals &state, long word, bool bonus, long difficulty)
{
    // 0x8213ae94..0x8213af4c indexes the bits with the raw script counters.
    switch (word)
    {
    case 10: return chud_odst_state_bit(state.round) | (bonus ? 0x40 : 0);
    case 11: return chud_odst_state_bit(state.wave);
    case 12: return chud_odst_state_bit(state.lives);
    case 13: return chud_odst_state_bit(difficulty);
    default: return 0;
    }
}

inline float chud_odst_wave_fraction(short current, short total)
{
    return current > 0 && total > 1 ? (float)(current - 1) / (float)(total - 1) : 0.0f;
}
#endif
