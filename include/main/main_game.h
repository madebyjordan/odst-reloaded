#ifndef MAIN_MAIN_GAME_H
#define MAIN_MAIN_GAME_H

#include <stddef.h>
#include "game/game_options.h"

// Functions defined in src/blamlibxbox/main_game.cpp.

bool main_game_goto_next_level(void);
void main_menu_launch(void);
void main_game_unload_and_prepare_for_next_game(const game_options *options);
void main_game_load_panic();
void main_game_reset_map(bool reset_random_seed);
bool main_game_change_immediate(const game_options *options);
extern "C" void main_menu_update_launch_options(void);
extern "C" void main_game_dispose_from_old_structure_bsp(int flags);
extern "C" void main_game_set_pending_options(const game_options *options);
void main_menu_build_game_options(game_options *options);
void data_mine_insert_single_player_game_options(char const * value);
extern "C" void main_game_initialize_loading_progress(const char *scenario_path);
extern "C" unsigned char main_game_load_scenario(game_options *options);

// The main game globals (main_game.obj's main_game_globals, dynamic initializer 0x707ac8).
struct s_main_game_globals
{
    ~s_main_game_globals() {}
    long state;
    long status;
    char scenario_path[260];
    bool reset_in_progress;                       // March main_game_reset_in_progress() reads +268
    bool game_won;
    // ODST: how the won game advances (game_state_process_pending_changes, ODST 0x82094a2c) and the index of the
    // gpdt map progression entry it goes to. game_won (0x8232e430) sets next level; game_level_advance
    // (0x8232e5f0) sets the other three. The two change flags and the times moved down by 0x10 to make room.
    long level_advance_type;                      // e_main_game_level_advance_type
    long level_advance_index;
    bool game_change_in_progress;
    bool game_unload_pending;
    unsigned long game_change_time;
    long game_change_timer;                       // zeroed with the change flags when a change completes (March main_game_change_update)
    game_options options;
};

// @address 0x95e608 main_game_globals
extern "C" s_main_game_globals main_game_globals;

__forceinline bool main_game_reset_in_progress() { return main_game_globals.reset_in_progress; }

// ODST layout: main_game_set_pending_options (0x82307148) copies the options to +0x128 and sets +0x118 / +0x119 /
// +0x11c; game_state_process_pending_changes (0x82094940) reads +0x110 / +0x114 and clears +0x118 / +0x119 / +0x120.
static_assert(offsetof(s_main_game_globals, reset_in_progress) == 0x10c, "main_game_globals.reset_in_progress");
static_assert(offsetof(s_main_game_globals, game_won) == 0x10d, "main_game_globals.game_won");
static_assert(offsetof(s_main_game_globals, level_advance_type) == 0x110, "main_game_globals.level_advance_type");
static_assert(offsetof(s_main_game_globals, level_advance_index) == 0x114, "main_game_globals.level_advance_index");
static_assert(offsetof(s_main_game_globals, game_change_in_progress) == 0x118, "main_game_globals.game_change_in_progress");
static_assert(offsetof(s_main_game_globals, game_unload_pending) == 0x119, "main_game_globals.game_unload_pending");
static_assert(offsetof(s_main_game_globals, game_change_time) == 0x11c, "main_game_globals.game_change_time");
static_assert(offsetof(s_main_game_globals, game_change_timer) == 0x120, "main_game_globals.game_change_timer");
static_assert(offsetof(s_main_game_globals, options) == 0x128, "main_game_globals.options");
// The options keep Halo 3's tail (see game_options.h), so the size is the port's, not ODST's 0x128 + 0xefc8.
static_assert(sizeof(s_main_game_globals) == 0x128 + sizeof(game_options), "main_game_globals size");

// ODST main_game_globals.level_advance_type. game_level_advance maps the gpdt map progression type (Default 0,
// IsHub 1, ReturnsToHub 2) to goto map (1), return to hub (3) and goto flashback (2).
enum e_main_game_level_advance_type
{
    _main_game_level_advance_next_level = 0,    // main_game_goto_next_level (0x82307520)
    _main_game_level_advance_goto_map = 1,      // main_game_goto_progression_map (0x823076b0)
    _main_game_level_advance_goto_flashback = 2,// main_game_goto_flashback (0x823077b8): saves the hub return state
    _main_game_level_advance_return_to_hub = 3, // main_game_return_to_hub (0x82307938): restores it
};

// ODST: the level transitions that take a gpdt map progression index (game_state_process_pending_changes, 0x82094a58).
bool main_game_goto_progression_map(long map_progression_index);
bool main_game_goto_flashback(long map_progression_index);
bool main_game_return_to_hub(long map_progression_index);


// Shared declarations used by main_game.cpp.
enum e_map_memory_configuration;

struct main_game_callback { void (*dispose)(void); void (*initialize)(e_map_memory_configuration configuration); };

extern "C" const main_game_callback k_main_game_map_memory_callbacks[8];
extern "C" char g_main_game_load_panic_in_progress;
extern "C" long g_main_game_previous_game_mode;

#endif // MAIN_MAIN_GAME_H
