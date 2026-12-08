#ifndef GAME_GAME_OPTIONS_H
#define GAME_GAME_OPTIONS_H

#include <stddef.h>
#include "game/player_masks_types.h"

#include "game/game_types.h"
#include "game/player_types.h"
#include "game/game_variant.h"
#include "game/map_variant.h"

// The armaments each campaign player carries into the next level.
struct s_persistent_campaign_weapon {
    short rounds;
    short loaded_rounds;
    short inventory_rounds;
    short age;
};

struct s_persistent_campaign_player {
    bool valid;
    s_persistent_campaign_weapon primary_weapon;
    s_persistent_campaign_weapon backpack_weapon;
    s_persistent_campaign_weapon secondary_weapon;
    unsigned char grenade_counts[4];
};

struct s_campaign_armaments {
    s_persistent_campaign_player players[4];
};

// The hopper a matchmade game was started from (life_cycle_handler_in_match builds it from the session's hopper
// parameters; the March signature begin_load_map(c_network_session *, const s_game_matchmaking_options *) names it).
struct s_game_matchmaking_options {
    unsigned short hopper_identifier;                       // (copied only for matchmade games)
    unsigned char xlast_index;                              // (in_game rejects >= 32: 1 << k_xlast_index_bits)
    bool is_ranked;                                         // (game_results: hopper_ranked)
    bool is_team_game;                                      // (game_results: hopper_team_based)
    wchar_t hopper_name[32];
    long trueskill_draw_probability;
    float trueskill_beta_performance_variation;
    float trueskill_tau_dynamics_factor;
    long team_count;                                        // (life_cycle_handler_in_game: rejects < 0)
    long player_count;                                      // (life_cycle_handler_in_game: rejects < 0)
};

// The machines taking part (encoded as one 864-bit block "machines" by game_options_encode/decode, copied whole by
// life_cycle_in_game_initialize_options_from_session; name from the Halo Online build).
struct game_machine_options {
    unsigned long valid_machine_mask;
    s_machine_identifier machines[16];
    bool local_machine_exists;
    s_machine_identifier local_machine;
};

// The ODST (atlas, XDK 7978) layout, measured from local/odst/odst_disc1.pe. Every offset up to machine_options is
// ODST's and checked below. From where:
//   0x000..0x13c  unchanged from Halo 3: game_options_initialize_default (ODST 0x8232d0d0) writes game_mode 0,
//                 simulation 4, network type 5, tick rate 6, random data 8, seed 0x10, language 0x14, campaign and
//                 map id 0x1c/0x20, playtest 0x12e, difficulty 0x13c at Halo 3's offsets.
//   0x13c..0x2d0  life_cycle_in_game_initialize_options_from_session (ODST 0x8222daf8, options at r1+0xc30): sth
//                 0x13c/0x13e/0x140, stb 0x142/0x143/0x144, memcpy(0x146, map+0x88, 0x78), memcpy(0x1c0, map+0x100,
//                 0x80), stw 0x240/0x244, memcpy(0x248, map+0x180, 0x80), stb 0x2c8, memcpy(0x2d0, hopper, 0x5c).
//   0x32c, 0x590  the game and map variants: game_options_initialize_default calls their initializers on r31+0x32c
//                 and r31+0x590; c_game_variant is 0x264 bytes, c_map_variant 0xe090 (both unchanged).
//   0xe620        machine options: game_options_verify / game_options_setup_default_players (ori 0xe620).
// ODST is a four-player engine: its machine options hold 4 machines (0x24 bytes) and its players array is
// players[4] of 0x260 bytes each (s_player_configuration grew from 0x110 to 0x248; players data array 4 x 0x738,
// players_initialize ODST 0x823205d0), for sizeof(game_options) == 0xefc8 (memset at ODST 0x8232d0ec).
// That tail is NOT ported yet: it changes every 16-player loop over options->players and the player configuration
// layout (players.cpp and the network player codecs, Phase 2). Until then the tail keeps Halo 3's shape (16 machines,
// players[16] of 0x128) after the ODST machine_options offset, so the struct is 0xf910 here; ODST's 0xefc8 is
// recorded as k_odst_game_options_size. Nothing on the PC reads game_options from ODST data (it is built in memory
// each launch; saved films and saved games are the port's own), so only offsets the ported ODST code uses matter.
struct game_options {
    long game_mode;
    union {
        signed char game_simulation;
        signed char simulation_type;
        signed char simulation;
    };
    signed char game_network_type;
    short game_tick_rate;
    union {
        unsigned char random_data[8];
        unsigned __int64 game_instance;
    };
    unsigned long random_seed;                              // (generate_random_seed returns unsigned long; in_game compares it unsigned)
    long language;
    long determinism_version;
    e_campaign_id campaign_id;
    e_map_id map_id;
    char scenario_path[260];
    short initial_zone_set_index;
    bool load_level_only;
    signed char dump_machine_index;
    bool dump_object_log;
    bool dump_random_seeds;
    union {
        bool playtest_mode;
        bool survival_enabled;
    };
    short game_playback;
    bool record_saved_film;
    long playback_start_in_ticks;
    long playback_length_in_ticks;
    union {
        short campaign_difficulty;
        short campaign_difficulty_level;
    };
    short campaign_insertion_point;                         // ODST: the hub / flashback insertion (CampaignInsertionPoint)
    short campaign_metagame_scoring;
    bool campaign_metagame_enabled;
    bool survival_mode_enabled;                             // ODST: Firefight (CampaignSurvivalEnabled), set for ui game mode 5
    bool odst_campaign_flag_144;                            // ODST: new; the session path clears it (stb r26 at 0x8222e3c0)
    s_campaign_armaments campaign_armaments;                // ODST 0x146 (Halo 3 0x14c), same 120 bytes
    unsigned char odst_alignment_1be[2];                    // (no ODST code touches 0x1be..0x1c0)
    unsigned char odst_campaign_data_1c0[0x80];             // ODST: new; copied from the session map parameter + 0x100
    union {
        long primary_skulls;
        unsigned long active_skulls;
        unsigned long campaign_skulls;
    };                                                      // ODST 0x240 (Halo 3 0x144)
    long secondary_skulls;                                  // ODST 0x244 (Halo 3 0x148)
    unsigned char odst_campaign_data_248[0x80];             // ODST: new; copied from the session map parameter + 0x180
    bool matchmade_game;                                    // ODST 0x2c8 (Halo 3 0x1c4)
    char alignment_2c9[7];
    s_game_matchmaking_options matchmaking_options;         // ODST 0x2d0 (Halo 3 0x1cc)
    c_game_variant game_variant;                            // ODST 0x32c (Halo 3 0x228)
    c_map_variant map_variant;                              // ODST 0x590 (Halo 3 0x490)
    union {
        game_machine_options machine_options;               // ODST 0xe620 (Halo 3 0xe520); Halo 3's 16-machine shape
        struct {                                            // the flat names units not yet switched use
            long machine_valid_mask;
            s_machine_identifier machines[16];
            bool local_machine_exists;
            s_machine_identifier local_machine;
        };
    };
    game_player_options players[16];                        // Halo 3's shape; ODST: players[4] of 0x260 at 0xe648
};

typedef game_options s_game_options;

enum
{
    // What the ODST head (0x13c..0x32c) adds to Halo 3's game_options: the structs that embed one grow by as much.
    k_game_options_odst_head_growth = 0x100,
    k_odst_game_options_size = 0xefc8,                      // memset(options, 0, 0xefc8), ODST 0x8232d0e4
    k_odst_game_options_players_offset = 0xe648,
    k_odst_game_player_options_size = 0x260,
    k_odst_player_configuration_size = 0x248,
};
static_assert(k_odst_game_options_players_offset + k_odst_maximum_players * k_odst_game_player_options_size ==
    k_odst_game_options_size, "ODST game_options ends with players[4]");

// ODST offsets (verified against local/odst/odst_disc1.pe, see above).
static_assert(offsetof(game_options, scenario_path) == 0x24, "game_options.scenario_path");
static_assert(offsetof(game_options, playtest_mode) == 0x12e, "game_options.playtest_mode");
static_assert(offsetof(game_options, record_saved_film) == 0x132, "game_options.record_saved_film");
static_assert(offsetof(game_options, playback_start_in_ticks) == 0x134, "game_options.playback_start_in_ticks");
static_assert(offsetof(game_options, playback_length_in_ticks) == 0x138, "game_options.playback_length_in_ticks");
static_assert(offsetof(game_options, campaign_difficulty) == 0x13c, "game_options.campaign_difficulty");
static_assert(offsetof(game_options, campaign_insertion_point) == 0x13e, "game_options.campaign_insertion_point");
static_assert(offsetof(game_options, campaign_metagame_scoring) == 0x140, "game_options.campaign_metagame_scoring");
static_assert(offsetof(game_options, campaign_metagame_enabled) == 0x142, "game_options.campaign_metagame_enabled");
static_assert(offsetof(game_options, survival_mode_enabled) == 0x143, "game_options.survival_mode_enabled");
static_assert(offsetof(game_options, odst_campaign_flag_144) == 0x144, "game_options.odst_campaign_flag_144");
static_assert(offsetof(game_options, campaign_armaments) == 0x146, "game_options.campaign_armaments");
static_assert(offsetof(game_options, odst_campaign_data_1c0) == 0x1c0, "game_options.odst_campaign_data_1c0");
static_assert(offsetof(game_options, primary_skulls) == 0x240, "game_options.primary_skulls");
static_assert(offsetof(game_options, secondary_skulls) == 0x244, "game_options.secondary_skulls");
static_assert(offsetof(game_options, odst_campaign_data_248) == 0x248, "game_options.odst_campaign_data_248");
static_assert(offsetof(game_options, matchmade_game) == 0x2c8, "game_options.matchmade_game");
static_assert(offsetof(game_options, matchmaking_options) == 0x2d0, "game_options.matchmaking_options");
static_assert(offsetof(game_options, game_variant) == 0x32c, "game_options.game_variant");
static_assert(offsetof(game_options, map_variant) == 0x590, "game_options.map_variant");
static_assert(offsetof(game_options, machine_valid_mask) == 0xe620, "game_options.machine_options");
// Halo 3-shaped tail (not ODST's yet, see above).
static_assert(offsetof(game_options, players) == 0xe690, "game_options.players (Halo 3 shape)");
static_assert(sizeof(game_options) == 0xf910, "game_options (ODST head, Halo 3 tail)");

static_assert(sizeof(s_campaign_armaments) == 120, "s_campaign_armaments");
static_assert(sizeof(s_game_matchmaking_options) == 92, "s_game_matchmaking_options");
static_assert(sizeof(game_machine_options) == 0x6c, "game_machine_options (Halo 3 shape; ODST 4 machines: 0x24)");

// Functions defined in src/blamlibxbox/game_options.cpp that other units call.

struct s_game_engine_base_variant_metadata_view;
struct s_saved_game_item_metadata_packed;

extern "C" int game_options_find_player(const void *identifier, const void *address);
extern "C" bool game_variant_decode(c_game_variant *variant, c_bitstream *packet);
extern "C" void game_variant_set_from(c_game_variant *variant, const c_game_variant *source);
extern "C" void game_engine_variant_set_metadata(void *variant, const s_saved_game_item_metadata_packed *metadata);

#endif // GAME_GAME_OPTIONS_H
