#ifndef INTERFACE_GUI_PREGAME_SETUP_TYPES_H
#define INTERFACE_GUI_PREGAME_SETUP_TYPES_H

#include "game/game_options.h"
#include <stddef.h>
#include "game/player_types.h"
#include "saved_games/saved_film_description.h"

struct s_campaign_setup_data {
    unsigned char valid;
    long campaign_id;
    long map_id;
    long difficulty;
};

// ODST: the Firefight setup (ui game mode 5). Retail keeps it after the campaign record in the game preferences
// (+0x198, global_preferences_get_mode_setup 0x825551b0); apply_pending_setup validates it at 0x82555a58 and
// save_current_setup fills it at 0x8255535c. The port keeps it for the session only (a slot in game_preferences.cpp),
// because the persisted preferences file still has Halo 3's layout.
struct s_survival_setup_data {
    unsigned char valid;
    long campaign_id;
    long map_id;
    short insertion_point;
    long difficulty;
    long metagame_scoring; // apply_pending_setup accepts only 1 (team scoring)
    long primary_skulls;   // always applied as 0
    long secondary_skulls; // masked with the skulls the local profiles found
};
static_assert(offsetof(s_survival_setup_data, campaign_id) == 0x4, "s_survival_setup_data.campaign_id");
static_assert(offsetof(s_survival_setup_data, map_id) == 0x8, "s_survival_setup_data.map_id");
static_assert(offsetof(s_survival_setup_data, insertion_point) == 0xc, "s_survival_setup_data.insertion_point");
static_assert(offsetof(s_survival_setup_data, difficulty) == 0x10, "s_survival_setup_data.difficulty");
static_assert(offsetof(s_survival_setup_data, metagame_scoring) == 0x14, "s_survival_setup_data.metagame_scoring");
static_assert(offsetof(s_survival_setup_data, secondary_skulls) == 0x1c, "s_survival_setup_data.secondary_skulls");
static_assert(sizeof(s_survival_setup_data) == 0x20, "s_survival_setup_data");

struct s_matchmaking_setup_data {
    unsigned char valid;
    unsigned short hopper;
};

struct s_custom_setup_data {
    unsigned char valid;
    c_game_variant variant;
    unsigned char selection_valid;
    long selection;
    s_player_identifier variant_owner;
    char variant_name[256];
    char map_variant_data[0xe408 - 0x378];
    unsigned char selection1_valid;
    long selection1;
    s_player_identifier map_owner;
    char map_name[256];
};

struct s_mapeditor_setup_data {
    unsigned char valid;
    long location;
    char map_variant_data[0xe098 - 8];
    unsigned char selection_valid;
    long selection;
    s_player_identifier map_owner;
    char map_name[256];
};

struct s_theater_setup_data {
    unsigned char valid;
    long location;
    s_player_identifier owner;
    s_saved_film_description film;
    char options_storage[sizeof(game_options)];
    long game_engine_index;
    long game_variant_index;
};

union u_pregame_setup_data {
    s_campaign_setup_data campaign;
    s_survival_setup_data survival;
    s_matchmaking_setup_data matchmaking;
    char custom_storage[sizeof(s_custom_setup_data)];
    __forceinline s_custom_setup_data &custom() { return *(s_custom_setup_data *)custom_storage; }
    s_mapeditor_setup_data mapeditor;
    s_theater_setup_data theater;
};

struct s_pregame_setup_params {
    long mode;
    u_pregame_setup_data data;
};

typedef char pregame_setup_params_size[(sizeof(s_pregame_setup_params) == 0xfa44 + k_game_options_odst_head_growth) ? 1 : -1];

#endif
