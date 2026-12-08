#ifndef MAIN_GAME_PREFERENCES_GAME_SETUP_H
#define MAIN_GAME_PREFERENCES_GAME_SETUP_H

struct s_gui_game_setup_storage;

extern "C" s_gui_game_setup_storage *global_preferences_get_game_setup_storage(void);

// ODST: the Firefight setup (ui game mode 5), held for the session (src/blamlibxbox/game_preferences.cpp).
struct s_survival_setup_data;
extern "C" const s_survival_setup_data *global_preferences_get_survival_setup(void);

#endif // MAIN_GAME_PREFERENCES_GAME_SETUP_H
