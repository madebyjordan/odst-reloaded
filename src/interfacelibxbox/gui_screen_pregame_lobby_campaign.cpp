// interfacelibxbox/gui_screen_pregame_lobby_campaign.obj: from the records 0x4c4b58 0x4c4b78 0x4c4b88 0x4c4c10 0x4c4d48 0x4c5068 0x4c50e8 0x4c54e0 0x4c5588 0x4c5618
// @flags /TP /O2 /Oc
#include "game/game_types.h"
#include "interface/session_game_mode_types.h"
#include <stddef.h>
#include "shell/shell.h"
#include "game/player_types.h"
#include "interface/gui_widget_types.h"
#include "interface/gui_game_mode_types.h"
#include "interface/gui_campaign_skulls.h"
#include "memory/static_arrays.h"
#include <string.h>
#include "interface/gui_screens/scoreboard/gui_screen_scoreboard.h"
#include "interface/user_interface_memory.h"
#include "interface/user_interface_session.h"
#include "text/unicode.h"
#include "main/game_preferences.h"
#include "networking/logic/network_banhammer.h"
#include "interface/gui_screens/pregame_lobby/gui_screen_pregame_lobby_campaign.h"
#include "interface/c_controller.h"
#include "interface/c_gui_bitmap_widget.h"
#include "interface/user_interface_allocation.h"
#include "networking/logic/network_session_interface.h"
#include "networking/logic/network_life_cycle.h"
#include <new.h>
#include "interface/user_interface_messages.h"
#include "interface/c_gui_list_item_widget.h"
#include "interface/gui_data.h"
#include "interface/gui_screens/campaign/campaign_select_difficulty_message.h"
#include "interface/gui_screens/campaign/campaign_select_level_message.h"
#include "main/levels_globals.h"
#include "main/levels.h"
#include "interface/gui_selected_items_difficulty.h"
#include "interface/game_tag_parser.h"
#include "interface/gui_widget.h"
#include "interface/c_gui_screen_widget.h"
#include "interface/gui_screens/pregame_lobby/gui_screen_pregame_lobby.h"
#include "interface/gui_screen_pregame_campaign_dependencies.h"
#include <ppcintrinsics.h>
#include "multithreading/synchronized_value.h"
#include "interface/gui_pregame_setup_manager.h"
#include "saved_games/content_catalogue_types.h"
#include "saved_games/content_item_storage.h"
#include "interface/user_interface_clock.h"
#include "interface/c_gui_text_widget.h"
#include "interface/user_interface_global_strings.h"
#include "cseries/cseries_unicode.h"
#include "game/odst_campaign_maps.h"
#include "saved_games/campaign_autosave.h"
#include "tag_files/string_ids.h"

class c_message;
struct s_data_array;

#if defined(HALO3_64BIT)
extern "C" unsigned int port_string_id_translate(unsigned int odst_string_id); // port/data/string_id_map.h
#endif
// An ODST string id (e_pregame_lobby_campaign_odst_string_id) in the loaded cache's numbering.
static long lobby_campaign_odst_string_id(unsigned long odst_string_id)
{
#if defined(HALO3_64BIT)
    return (long)port_string_id_translate((unsigned int)odst_string_id);
#else
    return (long)odst_string_id;
#endif
}

long pregame_lobby_odst_string_id(unsigned long odst_string_id)
{
    return lobby_campaign_odst_string_id(odst_string_id);
}

static long lobby_campaign_bit_count(unsigned long mask)
{
    long count = 0;
    for (; mask != 0; mask &= mask - 1)
        count++;
    return count;
}

// @address 0x4c4b58 ?get_start_status_text@c_gui_screen_pregame_lobby_campaign@@UAAJ_N@Z
// @address 0x4c4b78 ?get_lobby_header@c_gui_screen_pregame_lobby_campaign@@UAAJXZ
// @address 0x4c4b88 ?get_lobby_title@c_gui_screen_pregame_lobby_campaign@@UAAJXZ
// @address 0x4c4c10 ?initialize@c_gui_screen_pregame_lobby_campaign@@UAAXXZ
// @address 0x4c54e0 parse_xml_lobby_campaign_map_name
// @address 0x4c5588 parse_xml_lobby_campaign_difficulty
// @address 0x4c5618 parse_xml_lobby_campaign_insertion_point
// @address 0x4c50e8 ?handle_list_item_chosen@c_gui_screen_pregame_lobby_campaign@@UAA_NPBVc_controller_input_message@@JPAVc_gui_list_item_widget@@PAVc_gui_data@@@Z

long c_gui_screen_pregame_lobby_campaign::get_start_status_text(bool is_leader)
{
    return is_leader ? _pregame_lobby_campaign_string_options_leader_campaign : _pregame_lobby_campaign_string_options_member_campaign;
}

long c_gui_screen_pregame_lobby_campaign::get_lobby_header()
{
    return _pregame_lobby_campaign_string_header_campaign;
}

long c_gui_screen_pregame_lobby_campaign::get_lobby_title()
{
    return _pregame_lobby_campaign_string_title_campaign;
}

// @address 0x42d298 ?get_gui_game_mode@c_gui_screen_pregame_lobby_campaign@@UAAJXZ
long c_gui_screen_pregame_lobby_campaign::get_gui_game_mode()
{
    return _gui_game_mode_campaign;
}

// @address 0x53c54 ??_7c_load_campaign_select_level_screen_message@@6B@
// @address 0x4c4bb8 ??_Gc_load_campaign_select_level_screen_message@@UAAPAXI@Z
// @address 0x4c4bb8 ??_Ec_load_campaign_select_level_screen_message@@UAAPAXI@Z

// ODST 0x8257db90: the list's initial focus is its seventh item (Halo 3: fifth), and the lobby's texts also carry the
// metagame scoring and the two skull counts.
void c_gui_screen_pregame_lobby_campaign::initialize()
{
    c_gui_screen_pregame_lobby::initialize();
    set_initial_focus(_pregame_lobby_campaign_string_lobby_list, 6);
    add_game_tag_parser(new (0, 0, _ui_allocation_marker_dummy)
            c_magic_string_game_tag_parser(L"<lobby-campaign-level", this, parse_xml_lobby_campaign_map_name));
    add_game_tag_parser(new (0, 0, _ui_allocation_marker_dummy)
            c_magic_string_game_tag_parser(L"<lobby-campaign-difficulty", this, parse_xml_lobby_campaign_difficulty));
    add_game_tag_parser(new (0, 0, _ui_allocation_marker_dummy)
            c_magic_string_game_tag_parser(L"<metagame-scoring", this, parse_xml_lobby_campaign_metagame_scoring));
    add_game_tag_parser(new (0, 0, _ui_allocation_marker_dummy) c_magic_string_game_tag_parser(
        L"<primary-skull-count", this, parse_xml_lobby_campaign_primary_skull_count));
    add_game_tag_parser(new (0, 0, _ui_allocation_marker_dummy) c_magic_string_game_tag_parser(
        L"<secondary-skull-count", this, parse_xml_lobby_campaign_secondary_skull_count));
    add_game_tag_parser(new (0, 0, _ui_allocation_marker_dummy) c_magic_string_game_tag_parser(
        L"<lobby-campaign-insertion", this, parse_xml_lobby_campaign_insertion_point));
}

extern "C" {
bool parse_xml_lobby_campaign_map_name(void *context, wchar_t *output, long capacity)
{
    c_static_wchar_string<1024> string;
    e_campaign_id campaign_id;
    e_map_id map_id;
    levels_map_datum level;

    if (network_life_cycle_session_get_map(&campaign_id, &map_id) &&
        levels_try_and_get_datum(g_level_globals.map_levels, map_id, (s_datum *)&level))
    {
        string.set(level.display_name);
    }
    string.copy_to(output, capacity);
    return true;
}

bool parse_xml_lobby_campaign_difficulty(void *context, wchar_t *output, long capacity)
{
    c_static_wchar_string<1024> string;
    c_static_wchar_string<1024> title;
    c_static_wchar_string<1024> description;

    if (c_gui_difficulty_selected_item::find_title_and_description(
            user_interface_game_settings_get_campaign_difficulty(),
            &title,
            &description))
    {
        string.set(title.m_string);
    }
    string.copy_to(output, capacity);
    return true;
}

bool parse_xml_lobby_campaign_insertion_point(void *context, wchar_t *output, long capacity)
{
    e_map_id map_id;
    e_campaign_id campaign_id;
    levels_insertion_datum list;
    bool result = false;

    if (network_life_cycle_session_get_map(&campaign_id, &map_id))
    {
        short index = (short)network_banhammer_find_cheaters_in_current_session();
        if (levels_try_and_get_insertion(map_id, &list) && index >= 0 && index < list.insertion_count)
        {
            ustrnzcpy(output, list.names[index], capacity);
            result = true;
        }
    }
    return result;
}

// ODST 0x825a8778: the scoring's global string (off, team, free for all); nothing for another value
bool parse_xml_lobby_campaign_metagame_scoring(void *context, wchar_t *output, long capacity)
{
    wchar_t text[1024];
    text[0] = 0;
    long name = -1;
    switch (network_life_cycle_session_get_game_variant()) // the campaign-metagame-scoring parameter
    {
    case 0: name = lobby_campaign_odst_string_id(_pregame_lobby_campaign_odst_string_metagame_off); break;
    case 1: name = lobby_campaign_odst_string_id(_pregame_lobby_campaign_odst_string_metagame_on_group); break;
    case 2: name = lobby_campaign_odst_string_id(_pregame_lobby_campaign_odst_string_metagame_on); break;
    }
    bool result = user_interface_global_string_get(name, (unsigned short *)text) != 0;
    if (result && capacity > 0)
        ustrnzcpy(output, text, capacity);
    return result;
}

// ODST 0x825a8838 / 0x825a8908: how many skulls of each set are on
bool parse_xml_lobby_campaign_primary_skull_count(void *context, wchar_t *output, long capacity)
{
    usnzprintf(output, capacity, L"%d", lobby_campaign_bit_count((unsigned long)network_life_cycle_session_get_primary_skulls()));
    return true;
}

bool parse_xml_lobby_campaign_secondary_skull_count(void *context, wchar_t *output, long capacity)
{
    // the campaign-active-secondary-skulls parameter (network_session_interface.cpp)
    usnzprintf(output, capacity, L"%d",
        lobby_campaign_bit_count((unsigned long)network_life_cycle_session_get_global_map_precache_status()));
    return true;
}
}

// ODST 0x825a80e0: the scoring description under the list (team or free-for-all scoring), hidden with scoring off
void gui_campaign_update_scoring(c_gui_screen_widget *screen, long scoring)
{
    c_gui_text_widget *text = (c_gui_text_widget *)screen->get_child_widget(_gui_text_widget,
        lobby_campaign_odst_string_id(_pregame_lobby_campaign_odst_string_scoring_option));
    if (!text)
        return;
    long description = -1;
    if (scoring == 1)
        description = _pregame_lobby_campaign_odst_string_metagame_on_group_description;
    else if (scoring == 2)
        description = _pregame_lobby_campaign_odst_string_metagame_on_description;
    if (description != -1)
    {
        text->set_text_from_string_id(screen, lobby_campaign_odst_string_id(description));
        text->set_visible(true);
    }
    else
        text->set_visible(false);
}

// ODST 0x825a81a0 packs active skulls into the row, with primary frames 0-8 and secondary frames 9-15.
void gui_campaign_update_skull_bitmaps(c_gui_widget *widget, unsigned long primary_skulls, unsigned long secondary_skulls)
{
    c_gui_bitmap_widget *background = widget->get_child_bitmap_widget(
        lobby_campaign_odst_string_id(_pregame_lobby_campaign_odst_string_skulls_background));
    if (background)
        background->set_visible((primary_skulls & 0x1ff) != 0 || (secondary_skulls & 0x7f) != 0);

    // The cache loader maps skull_01 through skull_14 to these Halo 3 IDs.
    const long first_skull_name = 0x10491;
    const long last_skull_name = 0x1049e;
    long name = first_skull_name;
    for (long skull = 0; skull < 9 && name <= last_skull_name; skull++)
    {
        if ((primary_skulls & (1u << skull)) == 0)
            continue;
        c_gui_bitmap_widget *icon = widget->get_child_bitmap_widget(name++);
        if (icon)
        {
            icon->set_sprite_frame(skull);
            icon->set_visible(true);
        }
    }
    for (long skull = 0; skull < 7 && name <= last_skull_name; skull++)
    {
        if ((secondary_skulls & (1u << skull)) == 0)
            continue;
        c_gui_bitmap_widget *icon = widget->get_child_bitmap_widget(name++);
        if (icon)
        {
            icon->set_sprite_frame(9 + skull);
            icon->set_visible(true);
        }
    }
    for (; name <= last_skull_name; name++)
    {
        c_gui_bitmap_widget *icon = widget->get_child_bitmap_widget(name);
        if (icon)
            icon->set_visible(false);
    }
}

static bool lobby_open_settings(c_gui_screen_widget *screen, const c_controller_input_message *message,
    c_gui_list_item_widget *chosen, c_gui_data *data, long action_name, long screen_name)
{
    long action;
    if (!data->get_string_id_value(chosen->get_element_handle(), _pregame_lobby_string_name, &action) ||
        action != lobby_campaign_odst_string_id(action_name) || !network_life_cycle_squad_local_peer_is_leader())
        return false;

    void *memory = user_interface_malloc_tracked(sizeof(c_load_screen_message), 0, 0);
    if (memory) {
        c_load_screen_message *load = new (memory) c_load_screen_message(lobby_campaign_odst_string_id(screen_name),
            message->m_controller, screen->get_render_window(), screen->get_name());
        load->set_parent_screen_index(screen->get_screen_index());
        ::user_interface_messaging_post(load);
    }
    return true;
}

bool c_gui_screen_pregame_lobby_campaign::handle_list_item_chosen(
    const c_controller_input_message *message, long list, c_gui_list_item_widget *chosen, c_gui_data *data)
{
    bool handled = false;
    if (list == _pregame_lobby_campaign_string_lobby_list)
    {
        long action = -1;
        if (data->get_string_id_value(chosen->get_element_handle(), _pregame_lobby_campaign_string_target, &action))
        {
            switch (action)
            {
            case _pregame_lobby_campaign_string_level:
            {
                e_campaign_id campaign_id = (e_campaign_id)k_campaign_intro_campaign_id;
                e_map_id map_id = (e_map_id)k_campaign_intro_map_id; // ODST 0x8257e408 (Halo 3: 005_intro)
                network_life_cycle_session_get_map(&campaign_id, &map_id);
                c_load_campaign_select_level_screen_message *load = (c_load_campaign_select_level_screen_message *)user_interface_malloc_tracked(
                    sizeof(c_load_campaign_select_level_screen_message), 0, 0);
                if (load)
                {
                    long name = m_name;
                    e_controller_index controller = message->m_controller;
                    e_window_index window = get_render_window();
                    new (load) c_load_campaign_select_level_screen_message(controller, window, name, 1, campaign_id, map_id);
                    load->set_parent_screen_index(m_screen_index);
                    ::user_interface_messaging_post(load);
                }
                handled = true;
                break;
            }
            case _pregame_lobby_campaign_string_difficulty:
            {
                c_load_campaign_select_difficulty_screen_message *load = (c_load_campaign_select_difficulty_screen_message *)user_interface_malloc_tracked(
                    sizeof(c_load_campaign_select_difficulty_screen_message), 0, 0);
                if (load)
                {
                    long name = m_name;
                    e_controller_index controller = message->m_controller;
                    e_campaign_difficulty_level difficulty = user_interface_game_settings_get_campaign_difficulty();
                    e_window_index window = get_render_window();
                    new (load) c_load_campaign_select_difficulty_screen_message(
                        controller, window, name, 2, _campaign_id_pre_game_fallback, _map_id_none, difficulty);
                    load->set_parent_screen_index(m_screen_index);
                    ::user_interface_messaging_post(load);
                }
                handled = true;
                break;
            }
            }
        }
        if (!handled)
            handled = lobby_open_settings(this, message, chosen, data, _pregame_lobby_campaign_odst_string_select_scoring,
                _pregame_lobby_campaign_odst_string_campaign_select_scoring);
        if (!handled)
            handled = lobby_open_settings(this, message, chosen, data, _pregame_lobby_campaign_odst_string_select_skulls,
                _pregame_lobby_campaign_odst_string_campaign_select_skulls);
    }
    if (!handled)
    {
        handled = c_gui_screen_pregame_lobby::handle_list_item_chosen(message, list, chosen, data);
    }
    return handled;
}


struct s_campaign_lobby_postgame_stats
{
    bool valid;
    bool survival;
    bool auto_show_pending;
};

static s_campaign_lobby_postgame_stats g_campaign_lobby_postgame_stats;

void gui_campaign_set_postgame_stats(bool valid, bool survival, bool auto_show_pending)
{
    g_campaign_lobby_postgame_stats.valid = valid;
    g_campaign_lobby_postgame_stats.survival = survival;
    g_campaign_lobby_postgame_stats.auto_show_pending = valid && auto_show_pending;
}

// ODST 0x8239e9a0 and 0x82559968: the frontend loads the report in the console window.
static void lobby_campaign_show_postgame_stats()
{
    const long screen_name = lobby_campaign_odst_string_id(g_campaign_lobby_postgame_stats.survival ? 0x100c9 : 0x100c8);
    void *memory = user_interface_malloc_tracked(sizeof(c_load_screen_message), 0, 0);
    if (memory)
        user_interface_messaging_post(new (memory) c_load_screen_message(screen_name, k_any_controller, _console_window, _string_id_top_most));
}

static bool lobby_campaign_is_back_press(const c_controller_input_message *message)
{
    return message->m_event_type == _event_type_button_press && message->m_component == _controller_component_button_back;
}

// ODST 0x8257e5e0: consume BACK even when the report is unavailable or the squad is counting down.
bool c_gui_screen_pregame_lobby_campaign::handle_controller_input_message(const c_controller_input_message *message)
{
    if (!lobby_campaign_is_back_press(message))
        return c_gui_screen_pregame_lobby::handle_controller_input_message(message);
    if (!user_interface_squad_in_or_after_countdown() && can_show_postgame_stats())
        lobby_campaign_show_postgame_stats();
    return true;
}

// ODST 0x8257ec70
bool c_gui_screen_pregame_lobby_campaign::can_show_postgame_stats()
{
    return g_campaign_lobby_postgame_stats.valid && !g_campaign_lobby_postgame_stats.survival;
}

// @address 0x4c5068 ?get_start_button_name@c_gui_screen_pregame_lobby_campaign@@UAAJXZ
long c_gui_screen_pregame_lobby_campaign::get_start_button_name()
{
    const long player_count = user_interface_squad_get_player_count();
    const e_controller_index controller = controller_get_first_signed_in_controller();
    const bool has_controller = (unsigned long)controller < 4;

    if (player_count == 1)
    {
        const bool resume = has_controller && saved_game_files_get_personal_storage_content_item(controller, false) != -1;
        return lobby_campaign_odst_string_id(resume ? _pregame_lobby_campaign_odst_string_start_campaign_solo_resume
                                                   : _pregame_lobby_campaign_odst_string_start_campaign_solo_new);
    }
    if (player_count > 1)
    {
        const bool resume = has_controller && user_interface_networking_has_matching_saved_game(controller);
        return lobby_campaign_odst_string_id(resume ? _pregame_lobby_campaign_odst_string_start_campaign_coop_resume
                                                   : _pregame_lobby_campaign_odst_string_start_campaign_coop_new);
    }
    return 0;
}

static __forceinline unsigned long gui_screen_pregame_lobby_campaign_milliseconds()
{
    unsigned long result = g_user_interface_globals.milliseconds.peek();
    return result;
}

static __forceinline bool gui_screen_pregame_lobby_campaign_content_ready(const c_content_catalogue *catalogue)
{
    return ((catalogue->m_flags.value >> 1) & 1) != 0;
}
// match: 0x4c4d48: without it the intrinsic memcpy lowers late, reordering the r3/r5 call setup and swapping r27/r28 colors across update
#pragma function(memcpy)
// @address 0x4c4d48 ?update@c_gui_screen_pregame_lobby_campaign@@UAAXK@Z
void c_gui_screen_pregame_lobby_campaign::update(unsigned long milliseconds)
{
    e_controller_index controller = _controller_index_none;
    c_gui_screen_pregame_lobby::update(milliseconds);
    if (user_interface_squad_exists() && user_interface_get_session_game_mode() == _session_game_mode_pregame)
    {
        c_gui_bitmap_widget *difficulty =
            static_cast<c_gui_bitmap_widget *>(get_child_widget(_gui_bitmap_widget, _pregame_lobby_campaign_string_difficulty_image));
        if (difficulty)
            difficulty->set_sprite_frame(user_interface_game_settings_get_campaign_difficulty());
        long player_count = user_interface_squad_get_player_count();
        s_gui_screen_pregame_lobby_campaign_players players = {};
        for (long player_index = 0; player_index < 16; ++player_index)
        {
            if (user_interface_squad_is_player_valid(player_index))
            {
                const s_player_identifier *identifier = user_interface_squad_get_player_identifier(player_index);
                players.identifiers[player_index] = *identifier;
            }
        }
        const bool players_changed = player_count != m_player_count || memcmp(&players, &m_players, sizeof(players)) != 0;
        if (player_count == 1 && m_player_count != -1 && players_changed)
        {
            global_preferences_get_mode_setup(&g_pregame_setup_manager, _gui_game_mode_campaign);
            controller = user_interface_networking_get_saved_game_controller();
            if (controller == _controller_index_none)
            {
                m_saved_game_controller = _controller_index_none;
                __lwsync();
                _InterlockedExchange(&g_user_interface_globals.active_controller.value, -1);
            }
        }
        e_controller_index coop_controller = _controller_index_none;
        if (player_count > 1 && network_life_cycle_squad_local_peer_is_leader())
        {
            coop_controller = controller_get_first_signed_in_controller();
            if ((unsigned long)coop_controller < 4 && (players_changed || coop_controller != m_coop_setup_controller))
                gui_pregame_setup_manager_sync_coop_campaign(coop_controller, player_count);
        }
        if (player_count != 1)
            m_saved_game_controller = _controller_index_none;
        m_coop_setup_controller = coop_controller;
        m_player_count = player_count;
        memcpy(&m_players, &players, sizeof(m_players));
    }
    bool loading = false;
    bool was_loading = m_loading_screen_time != 0;
    if ((unsigned long)controller <= 3)
        m_saved_game_controller = controller;
    long saved_controller = m_saved_game_controller;
    if (m_saved_game_controller >= 0 && saved_controller < 4)
    {
        const c_content_catalogue *catalogue = &g_content_catalogue_globals.catalogues[saved_controller];
        if (content_catalogue_has_storage_device(catalogue))
        {
            if (gui_screen_pregame_lobby_campaign_content_ready(catalogue))
            {
                user_interface_initialize_coop_game_settings(this, (e_controller_index)saved_controller);
                m_saved_game_controller = _controller_index_none;
            }
            else
                loading = true;
        }
    }
    if (loading)
    {
        if (!was_loading)
        {
            e_controller_index loading_controller = m_saved_game_controller;
            void *memory = user_interface_malloc_tracked(sizeof(c_load_in_progress_screen_message), 0, 0);
            if (memory)
            {
                c_load_in_progress_screen_message *message = new (memory) c_load_in_progress_screen_message(
                    loading_controller, get_render_window(), _pregame_lobby_campaign_string_pregame_selection_enumeration_in_progress_title,
                    _pregame_lobby_campaign_string_pregame_selection_enumeration_in_progress_message);
                if (message)
                {
                    message->m_parent_screen_index = m_screen_index;
                    ::user_interface_messaging_post((c_message const *)message);
                    m_loading_screen_time = gui_screen_pregame_lobby_campaign_milliseconds();
                }
            }
            __lwsync();
            _InterlockedExchange(&g_user_interface_globals.active_controller.value, -1);
        }
    }
    else if (was_loading)
    {
        c_gui_screen_widget *screen = static_cast<c_gui_screen_widget *>(get_child_widget(_gui_screen_widget, _pregame_lobby_campaign_string_in_progress));
        if (screen && !screen->transitioning_out() && gui_screen_pregame_lobby_campaign_milliseconds() - m_loading_screen_time >= 3000)
        {
            screen->transition_out_with_transition_type(0, _screen_transition_normal);
            m_loading_screen_time = 0;
        }
    }
    // ODST (0x8257e11c..0x8257e1b0): the scoring description, the skull icons, and the note that a co-op game
    // overwrites the joiner's co-op progress, which only a member of a co-op lobby (more than one player) sees
    gui_campaign_update_scoring(this, network_life_cycle_session_get_game_variant());
    gui_campaign_update_skull_bitmaps(this, (unsigned long)network_life_cycle_session_get_primary_skulls(),
        (unsigned long)network_life_cycle_session_get_global_map_precache_status());
    c_gui_widget *coop_overwrite =
        get_child_widget(_gui_text_widget, lobby_campaign_odst_string_id(_pregame_lobby_campaign_odst_string_coop_overwrite));
    if (coop_overwrite)
        coop_overwrite->set_visible(!network_life_cycle_squad_local_peer_is_leader() && user_interface_squad_get_player_count() > 1);
}

// ---- ODST Firefight lobby (pregame_lobby_survival) ----

bool c_gui_screen_pregame_lobby_survival::handle_controller_input_message(const c_controller_input_message *message)
{
    if (!lobby_campaign_is_back_press(message))
        return c_gui_screen_pregame_lobby::handle_controller_input_message(message);
    if (!user_interface_squad_in_or_after_countdown() && can_show_postgame_stats())
        lobby_campaign_show_postgame_stats();
    return true;
}

// ODST 0x8257ecc0
bool c_gui_screen_pregame_lobby_survival::can_show_postgame_stats()
{
    return g_campaign_lobby_postgame_stats.valid && g_campaign_lobby_postgame_stats.survival;
}

long c_gui_screen_pregame_lobby_survival::get_lobby_header()
{
    return lobby_campaign_odst_string_id(_pregame_lobby_survival_odst_string_header_survival); // ODST 0x8257eca0
}

long c_gui_screen_pregame_lobby_survival::get_lobby_title()
{
    return lobby_campaign_odst_string_id(_pregame_lobby_survival_odst_string_title_survival); // ODST 0x8257ecb0
}

// ODST has no start-status virtual; the port's base lobby still asks, so the Firefight lobby shows the campaign texts.
long c_gui_screen_pregame_lobby_survival::get_start_status_text(bool is_leader)
{
    return is_leader ? _pregame_lobby_campaign_string_options_leader_campaign : _pregame_lobby_campaign_string_options_member_campaign;
}

// ODST 0x8257ef98: English displays START FIREFIGHT for both localized string IDs.
long c_gui_screen_pregame_lobby_survival::get_start_button_name()
{
    return lobby_campaign_odst_string_id(user_interface_squad_get_player_count() > 1
        ? _pregame_lobby_survival_odst_string_start_survival_coop : _pregame_lobby_survival_odst_string_start_survival_solo);
}

// ODST 0x82479dd8
long c_gui_screen_pregame_lobby_survival::get_gui_game_mode()
{
    return _gui_game_mode_survival;
}

// ODST 0x8257ecf0: the list starts on its sixth item, and the texts carry the arena, the difficulty, the secondary
// skull count and the scoring (retail registers no primary-skull or insertion parser here).
void c_gui_screen_pregame_lobby_survival::initialize()
{
    c_gui_screen_pregame_lobby::initialize();
    set_initial_focus(_pregame_lobby_campaign_string_lobby_list, 5);
    add_game_tag_parser(new (0, 0, _ui_allocation_marker_dummy)
            c_magic_string_game_tag_parser(L"<lobby-campaign-level", this, parse_xml_lobby_survival_map_name));
    add_game_tag_parser(new (0, 0, _ui_allocation_marker_dummy)
            c_magic_string_game_tag_parser(L"<lobby-campaign-difficulty", this, parse_xml_lobby_campaign_difficulty));
    add_game_tag_parser(new (0, 0, _ui_allocation_marker_dummy) c_magic_string_game_tag_parser(
        L"<secondary-skull-count", this, parse_xml_lobby_campaign_secondary_skull_count));
    add_game_tag_parser(new (0, 0, _ui_allocation_marker_dummy)
            c_magic_string_game_tag_parser(L"<metagame-scoring", this, parse_xml_lobby_campaign_metagame_scoring));
}

extern "C" {
// ODST 0x825a84e0: the arena is the session map's insertion name; a map without insertions shows its own name
bool parse_xml_lobby_survival_map_name(void *context, wchar_t *output, long capacity)
{
    e_campaign_id campaign_id;
    e_map_id map_id;
    if (!network_life_cycle_session_get_map(&campaign_id, &map_id))
        return false;
    levels_insertion_datum insertion;
    if (levels_try_and_get_insertion(map_id, &insertion))
    {
        short index = (short)network_banhammer_find_cheaters_in_current_session(); // the campaign insertion point
        if (index < 0 || index >= k_levels_maximum_insertion_points)
            return false;
        ustrnzcpy(output, insertion.names[index], capacity);
        return true;
    }
    levels_map_datum level;
    if (!levels_try_and_get_datum(g_level_globals.map_levels, map_id, (s_datum *)&level))
        return false;
    ustrnzcpy(output, level.display_name, capacity);
    return true;
}
}

// ODST 0x8257f008: LEVEL opens the arena picker (survival_select_level) and DIFFICULTY the Firefight difficulty
// picker. The leader can open survival_select_skulls.
bool c_gui_screen_pregame_lobby_survival::handle_list_item_chosen(
    const c_controller_input_message *message, long list, c_gui_list_item_widget *chosen, c_gui_data *data)
{
    bool handled = false;
    if (list == _pregame_lobby_campaign_string_lobby_list)
    {
        long action = -1;
        if (data->get_string_id_value(chosen->get_element_handle(), _pregame_lobby_campaign_string_target, &action))
        {
            switch (action)
            {
            case _pregame_lobby_campaign_string_level:
            {
                e_campaign_id campaign_id = (e_campaign_id)k_campaign_intro_campaign_id;
                e_map_id map_id = (e_map_id)k_campaign_intro_map_id;
                short insertion_point = (short)network_banhammer_find_cheaters_in_current_session(); // the insertion point
                network_life_cycle_session_get_map(&campaign_id, &map_id);
                void *memory = user_interface_malloc_tracked(sizeof(c_load_survival_select_level_screen_message), 0, 0);
                if (memory)
                {
                    c_load_survival_select_level_screen_message *load = new (memory) c_load_survival_select_level_screen_message(
                        lobby_campaign_odst_string_id(_pregame_lobby_survival_odst_string_survival_select_level), message->m_controller,
                        get_render_window(), m_name, 1, campaign_id, map_id, insertion_point);
                    load->set_parent_screen_index(m_screen_index);
                    ::user_interface_messaging_post(load);
                }
                handled = true;
                break;
            }
            case _pregame_lobby_campaign_string_difficulty:
            {
                void *memory = user_interface_malloc_tracked(sizeof(c_load_campaign_select_difficulty_screen_message), 0, 0);
                if (memory)
                {
                    c_load_campaign_select_difficulty_screen_message *load = new (memory) c_load_campaign_select_difficulty_screen_message(
                        lobby_campaign_odst_string_id(_pregame_lobby_survival_odst_string_survival_select_difficulty),
                        message->m_controller, get_render_window(), m_name, 2, k_campaign_intro_campaign_id, _map_id_none,
                        user_interface_game_settings_get_campaign_difficulty());
                    load->set_parent_screen_index(m_screen_index);
                    ::user_interface_messaging_post(load);
                }
                handled = true;
                break;
            }
            }
        }
        if (!handled)
            handled = lobby_open_settings(this, message, chosen, data, _pregame_lobby_survival_odst_string_select_skulls_survival,
                _pregame_lobby_survival_odst_string_survival_select_skulls);
    }
    if (!handled)
        handled = c_gui_screen_pregame_lobby::handle_list_item_chosen(message, list, chosen, data);
    return handled;
}

// ODST 0x8257ee58: the difficulty icon, the squad's setup when its size changes (a solo lobby reloads the stored
// Firefight setup; a co-op leader keeps it to what the local profiles unlocked), then scoring and skulls.
void c_gui_screen_pregame_lobby_survival::update(unsigned long milliseconds)
{
    c_gui_screen_pregame_lobby::update(milliseconds);
    if (user_interface_squad_exists() && user_interface_get_session_game_mode() == _session_game_mode_pregame)
    {
        c_gui_bitmap_widget *difficulty =
            static_cast<c_gui_bitmap_widget *>(get_child_widget(_gui_bitmap_widget, _pregame_lobby_campaign_string_difficulty_image));
        long player_count = user_interface_squad_get_player_count();
        if (difficulty)
            difficulty->set_sprite_frame(user_interface_game_settings_get_campaign_difficulty());
        if (player_count != m_player_count)
        {
            if (player_count == 1)
                global_preferences_get_mode_setup(&g_pregame_setup_manager, _gui_game_mode_survival);
            else if (player_count > 1 && network_life_cycle_squad_local_peer_is_leader())
                gui_pregame_setup_manager_survival_validate_squad_setup();
        }
        m_player_count = player_count;
    }
    gui_campaign_update_scoring(this, network_life_cycle_session_get_game_variant());
    gui_campaign_update_skull_bitmaps(this, (unsigned long)network_life_cycle_session_get_primary_skulls(),
        (unsigned long)network_life_cycle_session_get_global_map_precache_status());

    if (can_show_postgame_stats() && g_campaign_lobby_postgame_stats.auto_show_pending)
    {
        lobby_campaign_show_postgame_stats();
        g_campaign_lobby_postgame_stats.auto_show_pending = false;
    }
}
