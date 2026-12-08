#ifndef GAME_GAME_ENGINE_SURVIVAL_H
#define GAME_GAME_ENGINE_SURVIVAL_H

#include <stddef.h>
#include "tag_files/tag_types.h"

struct s_survival_wave_record
{
    short elapsed_seconds;
    unsigned short skulls;
};

struct s_survival_mode_globals
{
    long lives;
    short set, round, wave;
    float set_multiplier, bonus_multiplier;
    short waves_per_round, rounds_per_set;
    long sets_started, rounds_started, waves_started;
    unsigned long best_primary_skulls;
    union {
        unsigned long best_secondary_skulls;
        s_survival_wave_record history[225];
    };
    unsigned char reserved[4];
};
static_assert(offsetof(s_survival_mode_globals, set_multiplier) == 0xc, "ODST 0x8239e7a4");
static_assert(offsetof(s_survival_mode_globals, waves_per_round) == 0x14, "ODST 0x823f75ac");
static_assert(offsetof(s_survival_mode_globals, waves_started) == 0x20, "ODST 0x823f7828");
static_assert(offsetof(s_survival_mode_globals, history) == 0x28, "ODST 0x823f7844");

struct s_survival_event_definition
{
    unsigned short flags;
    short type;
    long name;
    short audience, display_priority, subpriority, team;
    long display_string, display_medal;
    float display_seconds;
    unsigned char response[0x1c];
    s_tag_reference sounds[13];
};
static_assert(offsetof(s_survival_event_definition, sounds) == 0x38, "smdt event sounds");
static_assert(sizeof(s_survival_event_definition) == 0x108, "smdt event stride");

struct s_survival_globals_definition
{
    float respawn_seconds;
    s_tag_reference strings, countdown_sound, respawn_sound;
    s_tag_block events, armor_customizations;
};
static_assert(offsetof(s_survival_globals_definition, events) == 0x34, "smdt events");
static_assert(sizeof(s_survival_globals_definition) == 0x4c, "smdt");

long survival_mode_get_player_score(long player_index);
void survival_mode_begin_round();
void survival_mode_award_hero(long player_index);
void survival_mode_event_new(long name);
void survival_mode_show_bonus_timer(bool show);
void survival_mode_set_bonus_timer(long ticks);
void survival_mode_set_bonus_target(long score);
#endif
