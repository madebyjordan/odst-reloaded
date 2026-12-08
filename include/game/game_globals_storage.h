#ifndef GAME_GAME_GLOBALS_STORAGE_H
#define GAME_GAME_GLOBALS_STORAGE_H

#include <stddef.h>

#include "objects/object_reference_types.h"
#include "game/game_options.h"

struct s_game_globals;

struct game_globals_storage {
    union {
        bool initializing;
        bool initialized;
    };
    union {
        bool map_active;
        bool map_initialized;
        bool active;
    };
    unsigned long active_structure_bsp_mask;
    unsigned long active_designer_zone_mask;
    unsigned long active_cinematic_zone_mask;
    game_options options;
    long prepared_campaign_level;
    unsigned long campaign_progression[32]; // gpdt integers followed by packed boolean words

    union {
        bool in_progress;
        bool game_in_progress;
    };
    union {
        bool game_lost;
        bool lost;
        unsigned char game_lost_state;
    };
    bool odst_unknown_f05e;
    bool campaign_level_prepare_requested;
    long revert_ticks;
    union {
        bool game_finished;
        // game_engine readers explicitly normalize the stored byte.
        unsigned char game_finished_state;
        bool finished;
    };
    bool finish_immediate;
    long finish_ticks;
    long ragdoll_count;
    unsigned char : 8;
    bool game_had_an_update_tick_this_frame;
    unsigned long cluster_pvs[16][8];
    unsigned long cluster_pvs_local[16][8];
    unsigned long cluster_activation[16][8];
    bool scripted_camera_pvs;
    short scripted_type;
    union {
        long scripted_object;
        s_cluster_reference scripted_cluster;
    };
};

typedef game_globals_storage s_game_globals_storage;

// The PC game_options tail still embeds the 16-slot Halo 3 session ABI. Anchor the
// game-state fields to the end of that tail until its networking consumers switch.
enum { k_game_globals_options_tail_delta = sizeof(game_options) - k_odst_game_options_size };
static_assert(offsetof(game_globals_storage, options) == 0x10, "game options");
static_assert(offsetof(game_globals_storage, prepared_campaign_level) == 0xefd8 + k_game_globals_options_tail_delta, "prepared level");
static_assert(offsetof(game_globals_storage, campaign_progression) == 0xefdc + k_game_globals_options_tail_delta, "campaign progression");
static_assert(sizeof(((game_globals_storage *)0)->campaign_progression) == 0x80, "campaign progression copy at 0x8232ce5c");
static_assert(offsetof(game_globals_storage, in_progress) == 0xf05c + k_game_globals_options_tail_delta, "game in progress");
static_assert(offsetof(game_globals_storage, campaign_level_prepare_requested) == 0xf05f + k_game_globals_options_tail_delta, "prepare request");
static_assert(offsetof(game_globals_storage, game_finished_state) == 0xf064 + k_game_globals_options_tail_delta, "game finished");
static_assert(offsetof(game_globals_storage, cluster_activation) == 0xfc38 + k_game_options_odst_head_growth + 0x84, "PC cluster activation");
static_assert(sizeof(game_globals_storage) == 0xfe40 + k_game_options_odst_head_growth + 0x88, "PC game globals allocation");

// Thread-local runtime game state (TLS slot 0x831df680), owned by game.cpp (March 2007 debug name and type).
extern __declspec(thread) game_globals_storage *game_globals;

#endif // GAME_GAME_GLOBALS_STORAGE_H
