// blamlibxbox/camera.obj: from the records 0x12a658 0x498d20
// @flags /TP /O2 /J
#include "shell/shell.h"
#include "main/main.h"
#include "camera/camera.h"
#include "game/campaign_metagame.h"
#include "game/players.h"
#include "interface/user_interface_window_manager.h"
#include "interface/c_gui_screen_widget.h"
#include "interface/gui_screens/start_menu/start_menu_string_ids.h"
#include "interface/user_interface_pda.h"
#include "rasterizer/rasterizer_tiling_state_header.h"
#include "tag_files/string_ids.h"
#include "text/font_cache_types.h"

#if defined(HALO3_64BIT)
extern "C" unsigned int port_string_id_translate(unsigned int odst_string_id);
#endif

// ODST 0x82549f20.
bool user_interface_pda_has_live_panel(e_window_index window)
{
    if (!VALID_INDEX(window, k_number_of_windows))
        return false;

    c_font_cache_scope_lock font_lock;
    static const unsigned long panel_names[] = { 0x10532, 0x10564, 0x10559 };
    const bool split_screen = players_get_active_user_count() > 1;
    for (unsigned long panel_name : panel_names)
    {
        panel_name += split_screen;
#if defined(HALO3_64BIT)
        panel_name = port_string_id_translate(panel_name);
#endif
        c_gui_screen_widget *screen = g_window_manager.get_screen_by_name(window, panel_name);
        if (screen && !screen->transitioning_out())
            return true;
    }
    return false;
}

// @address 0x12a658 ?camera_responding_gate@@YAEW4e_controller_index@@@Z
unsigned char camera_responding_gate(e_controller_index controller_index)
{
    c_gui_screen_widget *responding_screen = g_window_manager.get_responding_screen(controller_index, 0);
    c_gui_screen_widget *start_menu = g_window_manager.get_screen_by_name(_console_window, _start_menu_string_start_menu);
    bool inhibited = start_menu && !start_menu->transitioning_out();
    if (responding_screen)
    {
        long name = responding_screen->get_name();
        inhibited |= name != _string_id_observer_camera_list_screen &&
            name != _string_id_observer_camera_list_splitscreen && name != _string_id_saved_film_control_pad;
    }
    inhibited |= campaign_metagame_finished();
    inhibited |= main_has_pending_state_changes() || rasterizer_tiling_get_state_header()->screenshot_active;
    inhibited |= user_interface_pda_has_live_panel((e_window_index)player_get_user_from_controller(controller_index));
    return inhibited;
}

// @address 0x498d20 camera_input_inhibited
extern "C" void camera_input_inhibited(void)
{
    c_gui_screen_widget *screen = g_window_manager.get_screen_by_name(static_cast<e_window_index>(4), 0x10081);
    if (screen != 0) {
        if (screen->transitioning_out() == 0) {
            screen->transition_out_with_transition_type(1, _screen_transition_normal);
        }
    }
}
