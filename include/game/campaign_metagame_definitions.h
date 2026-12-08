#ifndef GAME_CAMPAIGN_METAGAME_DEFINITIONS_H
#define GAME_CAMPAIGN_METAGAME_DEFINITIONS_H
#include <stddef.h>
#include "tag_files/tag_types.h"

struct s_campaign_medal_definition
{
    float multiplier;
    long points, uptime, event_name;
};
static_assert(sizeof(s_campaign_medal_definition) == 0x10, "ODST 0x8239dca0");
struct s_campaign_metagame_definition
{
    union {
        c_typed_tag_block<s_campaign_medal_definition> medals;
        c_typed_tag_block<float> style_multipliers; // Halo 3 retail medal stride
    };
    c_typed_tag_block<float> player_count_multipliers;
    c_typed_tag_block<float> primary_skull_multipliers;
    c_typed_tag_block<float> secondary_skull_multipliers;
    long reserved30;
    long suicide_points;
    long betrayal_points;
    long minimum_kills;
    float window_seconds;

    bool has_medal_scores() const { return medals.address && medals.count() >= 8; }
};
static_assert(sizeof(s_campaign_metagame_definition) == 0x44, "scoring prefix used by unit EMP handling");

struct s_odst_campaign_metagame_definition : s_campaign_metagame_definition
{
    float emp_kill_window;
    float board_kill_windows[2];
    float post_death_medal_delay;
    long weapon_spree_thresholds[2], spree_thresholds[6], multikill_thresholds[9];
};
static_assert(offsetof(s_odst_campaign_metagame_definition, emp_kill_window) == 0x44 &&
    sizeof(s_odst_campaign_metagame_definition) == 0x98, "ODST matg campaign metagame");
typedef char campaign_metagame_suicide_offset[(offsetof(s_campaign_metagame_definition, suicide_points) == 0x34) ? 1 : -1];
typedef char campaign_metagame_window_offset[(offsetof(s_campaign_metagame_definition, window_seconds) == 0x40) ? 1 : -1];
// Scenario time multipliers and the score needed for the map achievement.
struct s_campaign_metagame_time_entry
{
    float time;
    float value;
};
// scnr metagame (TagTool ScenarioMetagameBlock.SurvivalBlock): an ODST Firefight par score per insertion point.
struct s_campaign_metagame_survival_par_score
{
    short insertion_index;
    short unknown2;
    float par_score;
};
// scnr metagame element. ODST grew it from Halo 3's 0x10 bytes to 0x1c with the survival par score block.
struct s_campaign_metagame_time_curve
{
    c_typed_tag_block<s_campaign_metagame_time_entry> entries;
    float score_threshold;
    c_typed_tag_block<s_campaign_metagame_survival_par_score> survival; // ODST
};
static_assert(sizeof(s_campaign_metagame_time_entry) == 8, "scnr metagame time multiplier");
static_assert(offsetof(s_campaign_metagame_time_curve, score_threshold) == 0xc, "scnr metagame par score");
static_assert(sizeof(s_campaign_metagame_survival_par_score) == 8, "ODST scnr metagame survival entry");
static_assert(offsetof(s_campaign_metagame_time_curve, survival) == 0x10, "ODST scnr metagame survival block");
static_assert(sizeof(s_campaign_metagame_time_curve) == 0x1c, "ODST ScenarioMetagameBlock is 0x1c bytes");
#endif
