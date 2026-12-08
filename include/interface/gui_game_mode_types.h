#ifndef INTERFACE_GUI_GAME_MODE_TYPES_H
#define INTERFACE_GUI_GAME_MODE_TYPES_H

enum e_gui_game_mode
{
    _gui_game_mode_none = -1,
    _gui_game_mode_campaign = 0,
    _gui_game_mode_matchmaking = 1,
    _gui_game_mode_multiplayer = 2,
    _gui_game_mode_mapeditor = 3,
    _gui_game_mode_theater = 4,
    k_gui_game_mode_count = 5,
    // ODST: Firefight. The session's ui-game-mode takes it (life_cycle_in_game_initialize_options_from_session,
    // ODST 0x8222e2d8: cmpwi r31,5 picks the campaign options path with survival_mode_enabled set), while the
    // count stays 5 (global_preferences_get_last_game_setup, ODST 0x825902f4, still compares with 5).
    _gui_game_mode_survival = 5
};

#endif
