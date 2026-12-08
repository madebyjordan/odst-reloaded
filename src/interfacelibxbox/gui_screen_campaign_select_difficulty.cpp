// interfacelibxbox/gui_screen_campaign_select_difficulty.obj: from the records 0x46f570 0x4c3388 0x4c33c8 0x4c34f0 0x4c35b0 0x4c3660 0x4c3870
#include "interface/user_interface_clock.h"
#include "interface/user_interface_allocation.h"
#include "interface/gui_screen_campaign_select_difficulty_dependencies.h"
#include "game/odst_campaign_maps.h"
#include "main/game_preferences_types.h"
#include "interface/user_interface_dialog_globals.h"
#include "shell/shell.h"
#include <stddef.h>
#include "interface/c_player_profile.h"
#include "interface/gui_widget_types.h"
#include "interface/user_interface_messages.h"
#include "interface/gui_screens/scoreboard/gui_screen_scoreboard.h"
#include "interface/user_interface_memory.h"
#include "interface/user_interface_session.h"
#include "interface/gui_pregame_setup_manager.h"
#include "bink/bink_playback.h"
#include "saved_games/saved_game_files.h"
#include "saved_games/campaign_autosave.h"
#if defined(HALO3_64BIT)
#include <xtl.h>
#include <stdio.h>
#include "../../port/sdk/kernel/storage.h"
#include "../../port/sdk/xam/xam_profile.h"
#endif
#include "interface/gui_screens/campaign/gui_screen_campaign_select_difficulty.h"
#include "saved_games/content_catalogue.h"
#include "interface/user_interface_error_manager.h"
#include "interface/look_sensitivity_types.h"
#include "interface/controller_inline.h"
#include "tag_files/string_ids.h"
#include "interface/c_gui_bitmap_widget.h"
#if defined(HALO3_64BIT)
#include "interface/c_gui_text_widget.h"
#endif
#include "interface/gui_pregame_setup_manager_types.h"
#include "interface/gui_screen_pregame_lobby_mapeditor_types.h"
#include "interface/gui_widget.h"
#include "interface/c_gui_list_widget.h"
#include "interface/gui_data.h"
#include "interface/c_gui_screen_widget.h"
#include "interface/c_gui_list_item_widget.h"
#include "interface/gui_selected_items_difficulty.h"
#include <string.h>
#include "interface/controller_types.h"
#include "interface/c_controller.h"
#include "interface/gui_game_mode_types.h"
#include "main/levels.h"
#include "networking/logic/network_session_game_setup.h"
#include "networking/logic/network_session_interface.h"
#include "networking/session/network_session_parameter_game_types.h"
#include <new>
// @flags /TP /O2 /Oc
class c_gui_selected_item;
// @address 0x4c3388 ?initialize@c_gui_screen_campaign_select_difficulty@@UAAXXZ

class c_gui_difficulty_category_datasource;

#if defined(HALO3_64BIT)
extern "C" unsigned int port_string_id_translate(unsigned int odst_string_id);
extern c_gui_data *odst_create_matchmaking_playlist_datasource(long name);

enum
{
    _campaign_difficulty_mode_matchmaking_playlist = 3
};

static void campaign_difficulty_set_header_text(c_gui_widget *root, const wchar_t *text)
{
    for (c_gui_widget *child = root ? root->get_children() : 0; child; child = child->get_next())
    {
        e_gui_widget_type type = child->get_type();
        if (type == _gui_list_widget || type == _gui_button_key_widget)
            continue;
        if (type == _gui_text_widget)
        {
            if (child->get_name() != 670)
                static_cast<c_gui_text_widget *>(child)->set_text(text);
        }
        else
        {
            campaign_difficulty_set_header_text(child, text);
        }
    }
}

static void campaign_difficulty_hide_right_bitmaps(c_gui_widget *root, float min_x0)
{
    for (c_gui_widget *child = root ? root->get_children() : 0; child; child = child->get_next())
    {
        e_gui_widget_type type = child->get_type();
        if (type == _gui_list_widget || type == _gui_button_key_widget)
            continue;
        if (type == _gui_bitmap_widget)
        {
            real_rectangle2d bounds = {};
            child->get_authored_bounds(&bounds);
            if (bounds.x0 >= min_x0)
                child->set_visible(false);
        }
        else
        {
            campaign_difficulty_hide_right_bitmaps(child, min_x0);
        }
    }
}
#endif

enum
{
    _campaign_difficulty_odst_string_overwrite_solo_save = 0x3001f,
    _campaign_difficulty_odst_string_overwrite_coop_save = 0x30020
};

static long campaign_difficulty_odst_string_id(long odst_string_id)
{
#if defined(HALO3_64BIT)
    return (long)port_string_id_translate((unsigned int)odst_string_id);
#else
    return odst_string_id;
#endif
}

// ---- record 0x4c34f0 ----

// @address 0x4c3388 ?initialize@c_gui_screen_campaign_select_difficulty@@UAAXXZ
void c_gui_screen_campaign_select_difficulty::initialize()
{
    c_gui_screen_widget::initialize();
    set_initial_focus(626, m_initial_difficulty);
}

// @address 0x4c34f0 ?initialize_datasource@c_gui_screen_campaign_select_difficulty@@UAAXXZ
void c_gui_screen_campaign_select_difficulty::initialize_datasource()
{
    c_gui_screen_widget::initialize_datasource();
#if defined(HALO3_64BIT)
    if (m_mode == _campaign_difficulty_mode_matchmaking_playlist) {
        c_gui_data *playlist_datasource = odst_create_matchmaking_playlist_datasource(626);
        if (playlist_datasource)
            add_datasource(playlist_datasource);
        return;
    }
#endif
    c_gui_difficulty_category_datasource *datasource = new (static_cast<const char *>(0), 0, _ui_allocation_marker_dummy) c_gui_difficulty_category_datasource;
    if (datasource) {
        if (datasource->initialize(626))
            add_datasource(datasource);
        else
            ui_track_delete(datasource);
    }
}

// ---- records 0x4c33c8, 0x4c3660 ----

// @address 0x4c33c8 ?update@c_gui_screen_campaign_select_difficulty@@UAAXK@Z
void c_gui_screen_campaign_select_difficulty::update(unsigned long current_milliseconds)
{
    c_gui_screen_widget::update(current_milliseconds);
    c_gui_data *data = find_data(626, 0);
    c_gui_list_widget *list = (c_gui_list_widget *)get_child_widget(_gui_list_widget, 626);
    c_gui_bitmap_widget *bitmap = (c_gui_bitmap_widget *)get_child_widget(_gui_bitmap_widget, 0x1032d);
    {
        c_gui_list_widget *focused_list = (c_gui_list_widget *)get_child_widget(_gui_list_widget, 626);
        if (focused_list) {
            long datasource = focused_list->get_datasource_name();
            set_text_widget_text_from_datasource(670, datasource, focused_list->get_focused_element_handle(), 670);
        }
    }
#if defined(HALO3_64BIT)
    if (m_mode == _campaign_difficulty_mode_matchmaking_playlist) {
        campaign_difficulty_set_header_text(this, L"PLAYLIST:");
        if (bitmap) {
            real_rectangle2d shield_bounds = {};
            bitmap->get_authored_bounds(&shield_bounds);
            bitmap->set_visible(false);
            if (shield_bounds.x1 > shield_bounds.x0)
                campaign_difficulty_hide_right_bitmaps(this, shield_bounds.x0 - 32.0f);
        }
        return;
    }
#endif
    if (data && bitmap) {
        long frame = -1;
        if (data->get_integer_value(list->get_focused_element_handle(), 0x10327, &frame))
            bitmap->set_sprite_frame(frame);
    }
}

#define GUI_SCREEN_CAMPAIGN_SELECT_DIFFICULTY_GET_LAST_SETUP(setup) do { \
    bool blocked = false; \
    gui_screen_campaign_select_difficulty_check_blocked(&blocked); \
    if (blocked) return; \
    const s_gui_game_setup_storage *source = global_preferences_get_game_setup_storage(); \
    memcpy(&(setup), source, sizeof(setup)); \
} while (0)
#define GUI_SCREEN_CAMPAIGN_SELECT_DIFFICULTY_START_GAME_WHEN_READY(controller_index) do { \
    s_user_interface_networking_globals *state = &g_user_interface_networking_globals; \
    state->start_pending = true; \
    state->start_controller = controller_index; \
    state->start_state = 1; \
} while (0)

// @address 0x46f570 gui_screen_campaign_select_difficulty_check_blocked
extern "C" void gui_screen_campaign_select_difficulty_check_blocked(bool *blocked)
{
    if (blocked)
        *blocked = false;
    if (!g_user_interface_globals.error_posted && bink_is_idle_and_drive_empty()) {
        g_gui_error_manager.post_error_with_custom_message(0x20087, 0, 0, k_any_controller, false, true);
        g_user_interface_globals.error_posted = true;
        if (blocked)
            *blocked = true;
    }
}

#if defined(HALO3_64BIT)
static bool campaign_difficulty_profile_path(e_controller_index controller, const char *name, char (&path)[64])
{
    if (!VALID_INDEX(controller, k_number_of_controllers) || !saved_game_files_controller_can_persist(controller))
        return false;
    const unsigned __int64 xuid = port_profile_user_xuid(controller);
    if (!xuid)
        return false;
    _snprintf(path, sizeof(path), "%08x%08x/%s", (unsigned int)(xuid >> 32), (unsigned int)xuid, name);
    return true;
}

void campaign_difficulty_save_profile_progression(e_controller_index controller, const void *progression)
{
    char path[64];
    if (campaign_difficulty_profile_path(controller, "odst-gpdt.bin", path))
        port_storage_profile_write(path, progression, sizeof(s_network_session_parameter_map::campaign_progression));
}
#endif

static bool campaign_difficulty_read_progression(e_controller_index controller, unsigned char *progression)
{
#if defined(HALO3_64BIT)
    char path[64];
    unsigned int size = 0;
    unsigned char record[sizeof(s_network_session_parameter_map::campaign_progression)];
    if (campaign_difficulty_profile_path(controller, "odst-gpdt.bin", path) &&
        port_storage_profile_read(path, record, sizeof(record), &size) == ERROR_SUCCESS && size == sizeof(record))
    {
        memcpy(progression, record, sizeof(record));
        return true;
    }
#endif
    game_options saved_options;
    if ((unsigned long)controller < 4 && saved_game_files_read_game_options_for_player_count(controller, 1, &saved_options))
    {
        memcpy(progression, saved_options.odst_campaign_data_1c0, sizeof(saved_options.odst_campaign_data_1c0));
        return true;
    }
#if defined(HALO3_64BIT)
    // Existing version-1 profiles can also carry GPDT in their resume record.
    struct s_campaign_profile_v1
    {
        unsigned long version;
        unsigned char before_progression[0xd0];
        unsigned char progression[sizeof(record)];
        unsigned char after_progression[0xd4];
    } legacy;
    static_assert(sizeof(s_campaign_profile_v1) == 0x228, "ODST campaign sidecar version 1");
    if (campaign_difficulty_profile_path(controller, "odst-campaign.bin", path) &&
        port_storage_profile_read(path, &legacy, sizeof(legacy), &size) == ERROR_SUCCESS &&
        size == sizeof(legacy) && legacy.version == 1)
    {
        memcpy(progression, legacy.progression, sizeof(legacy.progression));
        return true;
    }
#endif
    return false;
}

// ODST 0x8257b638
// @address 0x4c3660
void c_gui_screen_campaign_select_difficulty::difficulty_chosen_immediate(e_controller_index controller,
    const unsigned char *campaign_progression)
{
    c_gui_data *data = find_data(626, 0);
    c_gui_list_widget *list = (c_gui_list_widget *)get_child_widget(_gui_list_widget, 626);
    if (data && list) {
#if defined(HALO3_64BIT)
        if (m_mode == _campaign_difficulty_mode_matchmaking_playlist) {
            const c_gui_selected_item *selected = data->get_gui_selected_item(list->get_focused_element_handle());
            if (selected)
                g_pregame_setup_manager.set_selected_item(controller, selected, false, -1);
            transition_out_with_transition_type(0, _screen_transition_normal);
            return;
        }
#endif
        const c_gui_difficulty_selected_item *item = (const c_gui_difficulty_selected_item *)data->get_gui_selected_item(list->get_focused_element_handle());
        if (item) {
            s_gui_game_setup_storage setup;
            s_gui_game_setup_storage::s_campaign_settings &campaign_settings = setup.campaign_settings;
            long difficulty = item->m_difficulty;
            c_player_profile_interface *profile = (unsigned long)controller < 4
                ? controller_get(controller)->get_player_profile_interface() : 0;
            if (profile && difficulty >= 0)
                profile->set_look_sensitivity((e_look_sensitivity)difficulty, true);
            switch (m_mode) {
            case 0:
            case 1: {
                GUI_SCREEN_CAMPAIGN_SELECT_DIFFICULTY_GET_LAST_SETUP(setup);
                const short insertion_point = 0;
                // ODST stores these blocks in the campaign setup. The port's preferences retain the Halo 3 layout.
                s_network_session_parameter_map campaign_map = {};
                if (campaign_progression)
                    memcpy(campaign_map.campaign_progression, campaign_progression, sizeof(campaign_map.campaign_progression));
                else
                    campaign_difficulty_read_progression(controller, campaign_map.campaign_progression);

                campaign_settings.difficulty_level = difficulty;
                campaign_settings.campaign_id = (e_campaign_id)(m_mode == 0 ? k_campaign_intro_campaign_id : m_campaign);
                campaign_settings.map_id = (e_map_id)(m_mode == 0 ? k_campaign_intro_map_id : m_map);
                // The port's persisted campaign insertion follows difficulty.
                memcpy(campaign_settings.remaining_campaign_settings, &insertion_point, sizeof(insertion_point));
                campaign_settings.valid = true;
                global_preferences_set_last_game_setup(&setup);
                if (gui_pregame_setup_manager_initialize_squad_for_mode(_gui_game_mode_campaign)) {
                    // Apply the pending preferences before sending the expanded ODST map payload.
                    s_pregame_setup_params *pending = g_pregame_setup_manager.get_pending_setup();
                    gui_pregame_setup_manager_apply_pending_setup(&g_pregame_setup_manager, pending);
                    pending->mode = -1;
                    e_campaign_id campaign_id;
                    e_map_id map_id;
                    if (network_life_cycle_session_get_map(&campaign_id, &map_id)) {
                        char scenario_path[256];
                        if (levels_get_map_scenario_path(campaign_id, map_id, scenario_path, sizeof(scenario_path)) && scenario_path[0])
                            network_squad_session_set_coop_game_options(campaign_id, map_id, scenario_path, insertion_point,
                                campaign_map.campaign_players, campaign_map.campaign_progression, &campaign_map.hub_return);
                    }
                    GUI_SCREEN_CAMPAIGN_SELECT_DIFFICULTY_START_GAME_WHEN_READY(controller);
                }
                break;
            }
            case 2:
                g_pregame_setup_manager.set_selected_item(controller, (c_gui_selected_item const *)item, false, -1);
                transition_out_with_transition_type(0, _screen_transition_normal);
                break;
            }
        }
    }
}

static __forceinline bool gui_screen_campaign_select_difficulty_handle_device_selection(const c_dialog_result_message *message)
{
    bool handled = false;
    if (message->get_dialog_name() == 0x3001e) {
        if (message->get_dialog_result() == 0)
            content_catalogue_display_device_selection_guide_interface(message->get_controller());
        handled = true;
    }
    return handled;
}

// @address 0x4c35b0 ?handle_dialog_result@c_gui_screen_campaign_select_difficulty@@UAA_NPBVc_dialog_result_message@@@Z
bool c_gui_screen_campaign_select_difficulty::handle_dialog_result(const c_dialog_result_message *message)
{
    const long name = message->get_dialog_name();
    if (name == campaign_difficulty_odst_string_id(_campaign_difficulty_odst_string_overwrite_solo_save) ||
        name == campaign_difficulty_odst_string_id(_campaign_difficulty_odst_string_overwrite_coop_save)) {
        if (message->get_dialog_result() == 0) {
            bool blocked;
            gui_screen_campaign_select_difficulty_check_blocked(&blocked);
            if (blocked)
                return true;
            const long player_count = user_interface_squad_get_player_count();
            const e_controller_index controller = controller_get_first_signed_in_controller();
            unsigned char progression[sizeof(s_network_session_parameter_map::campaign_progression)] = {};
            if (m_mode <= 1 && campaign_difficulty_read_progression(message->get_controller(), progression))
            {
#if defined(HALO3_64BIT)
                campaign_difficulty_save_profile_progression(message->get_controller(), progression);
#endif
            }
            if (player_count == 1)
                saved_game_files_delete_personal_storage(controller);
            else if (player_count > 1)
                saved_game_files_delete_personal_storage_for_player_count(controller, player_count);
            network_squad_session_set_campaign_insertion_point(0);
            difficulty_chosen_immediate(message->get_controller(), progression);
        }
        transition_out_with_transition_type(0, _screen_transition_normal);
        return true;
    }
    return gui_screen_campaign_select_difficulty_handle_device_selection(message);
}

// ---- record 0x4c3870 (CLEAN RECORD shape, accepted callee names) ----

// @address 0x4c3870 ?handle_list_item_chosen@c_gui_screen_campaign_select_difficulty@@UAA_NPBVc_controller_input_message@@JPAVc_gui_list_item_widget@@PAVc_gui_data@@@Z
bool c_gui_screen_campaign_select_difficulty::handle_list_item_chosen(
    const c_controller_input_message *message, long list_name, c_gui_list_item_widget *list_item_widget, c_gui_data *data)
{
    bool choice_handled = false;
    if (list_name == _string_id_difficulty)
    {
#if defined(HALO3_64BIT)
        if (m_mode == _campaign_difficulty_mode_matchmaking_playlist)
        {
            difficulty_chosen_immediate(message->get_controller());
            return true;
        }
#endif
        const e_controller_index controller = controller_get_first_signed_in_controller();
        const long player_count = user_interface_squad_get_player_count();
        bool has_save = false;
        if (network_life_cycle_squad_session_get_ui_game_mode() == _gui_game_mode_campaign &&
            (unsigned long)controller < 4 && player_count >= 1)
        {
            game_options saved_options;
            has_save = saved_game_files_read_game_options_for_player_count(controller, player_count, &saved_options);
        }
        if (has_save)
        {
            void *dialog_storage = user_interface_malloc_tracked(sizeof(c_load_dialog_screen_message), 0, 0);
            if (dialog_storage != 0)
            {
                long dialog_layer = m_name;
                long message_controller = message->get_controller();
                const long dialog_name = campaign_difficulty_odst_string_id(player_count > 1
                    ? _campaign_difficulty_odst_string_overwrite_coop_save : _campaign_difficulty_odst_string_overwrite_solo_save);
                c_load_dialog_screen_message *dialog_message = new (dialog_storage)
                    c_load_dialog_screen_message((e_controller_index)message_controller, get_render_window(), dialog_layer, dialog_name, dialog_layer);
                if (dialog_message != 0)
                {
                    dialog_message->set_parent_screen_index(get_screen_index());
                    ::user_interface_messaging_post(dialog_message);
                }
            }
        }
        else
        {
            difficulty_chosen_immediate(message->get_controller());
        }
        choice_handled = true;
    }
    // match: 0x4c3870: preserves boolean normalization before returning the handled result.
    if (!choice_handled)
        choice_handled = false;
    return choice_handled;
}

typedef char campaign_difficulty_join_error_offset[(offsetof(s_user_interface_networking_globals, last_join_error) == 0xc) ? 1 : -1];
typedef char campaign_difficulty_networking_size[(sizeof(s_user_interface_networking_globals) == 0x90) ? 1 : -1];
typedef char campaign_difficulty_start_request_offset[(offsetof(s_user_interface_networking_globals, start_state) == 0x14) ? 1 : -1];
typedef char campaign_difficulty_start_state_size[(sizeof(s_user_interface_networking_globals) == 0x90) ? 1 : -1];
