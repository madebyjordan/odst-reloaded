#ifndef INTERFACE_GUI_SCREENS_PREGAME_LOBBY_GUI_SCREEN_PREGAME_LOBBY_CAMPAIGN_H
#define INTERFACE_GUI_SCREENS_PREGAME_LOBBY_GUI_SCREEN_PREGAME_LOBBY_CAMPAIGN_H

#include "interface/gui_screens/pregame_lobby/gui_screen_pregame_lobby.h"
#include "game/player_types.h"
#include <string.h>

// String ids the campaign lobby screen uses, named after their cache string table entries.
enum e_pregame_lobby_campaign_string_id
{
    _pregame_lobby_campaign_string_level = 0x271,
    _pregame_lobby_campaign_string_difficulty = 0x272,
    _pregame_lobby_campaign_string_target = 0x10011,
    _pregame_lobby_campaign_string_in_progress = 0x100b3,
    _pregame_lobby_campaign_string_pregame_selection_enumeration_in_progress_title = 0x100d9,
    _pregame_lobby_campaign_string_pregame_selection_enumeration_in_progress_message = 0x100da,
    _pregame_lobby_campaign_string_lobby_list = 0x102a7,
    _pregame_lobby_campaign_string_title_campaign = 0x102a9,
    _pregame_lobby_campaign_string_header_campaign = 0x102ae,
    _pregame_lobby_campaign_string_start_campaign_new = 0x102b4,
    _pregame_lobby_campaign_string_start_campaign_resume = 0x102b5,
    _pregame_lobby_campaign_string_options_leader_campaign = 0x102bf,
    _pregame_lobby_campaign_string_options_member_campaign = 0x102c4,
    _pregame_lobby_campaign_string_difficulty_image = 0x1032d,
};

// ODST-only names the ODST campaign lobby uses, in ODST's numbering (the cache renumbers the tags' ids into Halo 3's
// by text, and ids Halo 3 does not have get new numbers: port_string_id_translate maps these at run time).
enum e_pregame_lobby_campaign_odst_string_id
{
    _pregame_lobby_odst_string_pregame_players_selection = 0x100b7,
    _pregame_lobby_campaign_odst_string_select_scoring = 0x102f6,
    _pregame_lobby_campaign_odst_string_campaign_select_scoring = 0x100ab,
    _pregame_lobby_campaign_odst_string_select_skulls = 0x102f7,
    _pregame_lobby_campaign_odst_string_campaign_select_skulls = 0x100ad,
    _pregame_lobby_campaign_odst_string_lobby_list = 0x102c3,
    _pregame_lobby_campaign_odst_string_start_campaign_solo_new = 0x102d2,
    _pregame_lobby_campaign_odst_string_start_campaign_solo_resume = 0x102d3,
    _pregame_lobby_campaign_odst_string_start_campaign_coop_new = 0x102d4,
    _pregame_lobby_campaign_odst_string_start_campaign_coop_resume = 0x102d5,
    _pregame_lobby_campaign_odst_string_skulls_background = 0x10349,
    _pregame_lobby_campaign_odst_string_metagame_off = 0x104b6,
    _pregame_lobby_campaign_odst_string_metagame_on_group = 0x104b7,
    _pregame_lobby_campaign_odst_string_metagame_on = 0x104b8,
    _pregame_lobby_campaign_odst_string_metagame_on_group_description = 0x10347,
    _pregame_lobby_campaign_odst_string_metagame_on_description = 0x10348,
    _pregame_lobby_campaign_odst_string_scoring_option = 0x104cf,
    _pregame_lobby_campaign_odst_string_coop_overwrite = 0x10681,
};

struct s_gui_screen_pregame_lobby_campaign_players { s_player_identifier identifiers[16]; };
class c_gui_screen_pregame_lobby_campaign : public c_gui_screen_pregame_lobby
{
public:
    __forceinline c_gui_screen_pregame_lobby_campaign(long name) : c_gui_screen_pregame_lobby(name), m_player_count(NONE)
    {
        memset(&m_players, 0, sizeof(m_players));
        m_saved_game_controller = _controller_index_none;
        m_loading_screen_time = 0;
        m_coop_setup_controller = _controller_index_none;
    }
    virtual bool handle_controller_input_message(const c_controller_input_message *message);
    virtual void update(unsigned long milliseconds);
    virtual long get_lobby_header();
    virtual long get_lobby_title();
    virtual long get_start_status_text(bool is_leader);
    virtual long get_start_button_name();
    virtual long get_gui_game_mode();
    virtual void initialize();
    virtual bool handle_list_item_chosen(const c_controller_input_message *message, long list, c_gui_list_item_widget *list_item_widget, c_gui_data *data);
    virtual bool can_show_postgame_stats();
    long m_player_count;
    s_gui_screen_pregame_lobby_campaign_players m_players;
    e_controller_index m_saved_game_controller;
    unsigned long m_loading_screen_time;
    e_controller_index m_coop_setup_controller;
};
typedef char pregame_lobby_campaign_size[(sizeof(void *) != 4 || sizeof(c_gui_screen_pregame_lobby_campaign) == 0x1b20) ? 1 : -1];

// ODST: the Firefight lobby (screen pregame_lobby_survival, ui game mode 5). Retail allocates 0x3390 bytes with vtable
// 0x82057a90 (allocate_named_screen 0x8251edd4); its methods sit beside the campaign lobby's (0x8257ec70..0x8257f2a8).
// Names it uses that Halo 3 lacks, in ODST's numbering (port_string_id_translate maps them at run time).
enum e_pregame_lobby_survival_odst_string_id
{
    _pregame_lobby_survival_odst_string_survival = 0x10077,
    _pregame_lobby_survival_odst_string_survival_select_difficulty = 0x100a8,
    _pregame_lobby_survival_odst_string_select_skulls_survival = 0x102f8,
    _pregame_lobby_survival_odst_string_survival_select_skulls = 0x100ae,
    _pregame_lobby_survival_odst_string_survival_select_level = 0x100aa,
    _pregame_lobby_survival_odst_string_pregame_lobby_survival = 0x100b1,
    _pregame_lobby_survival_odst_string_title_survival = 0x102c6,
    _pregame_lobby_survival_odst_string_header_survival = 0x102cc,
    _pregame_lobby_survival_odst_string_start_survival_solo = 0x10679,
    _pregame_lobby_survival_odst_string_start_survival_coop = 0x1067a,
};

// An ODST-only string id (e_pregame_lobby_*_odst_string_id) in the loaded cache's numbering.
long pregame_lobby_odst_string_id(unsigned long odst_string_id);

void gui_campaign_update_scoring(c_gui_screen_widget *screen, long scoring);
// The metagame publishes the completed report after collecting its stats.
void gui_campaign_set_postgame_stats(bool valid, bool survival, bool auto_show_pending);

class c_gui_screen_pregame_lobby_survival : public c_gui_screen_pregame_lobby
{
public:
    __forceinline c_gui_screen_pregame_lobby_survival(long name) : c_gui_screen_pregame_lobby(name), m_player_count(NONE) {}
    virtual bool handle_controller_input_message(const c_controller_input_message *message);
    virtual void update(unsigned long milliseconds);
    virtual long get_lobby_header();
    virtual long get_lobby_title();
    virtual long get_start_status_text(bool is_leader);
    virtual long get_start_button_name();
    virtual long get_gui_game_mode();
    virtual void initialize();
    virtual bool handle_list_item_chosen(const c_controller_input_message *message, long list, c_gui_list_item_widget *list_item_widget, c_gui_data *data);
    virtual bool can_show_postgame_stats();
    long m_player_count; // retail +0x3388
};

// Functions defined in src/interfacelibxbox/gui_screen_pregame_lobby_campaign.cpp.

extern "C" bool parse_xml_lobby_campaign_map_name(void *context, wchar_t *output, long capacity);
extern "C" bool parse_xml_lobby_campaign_difficulty(void *context, wchar_t *output, long capacity);
extern "C" bool parse_xml_lobby_campaign_insertion_point(void *context, wchar_t *output, long capacity);
// ODST (0x825a8778, 0x825a8838, 0x825a8908): <metagame-scoring>, <primary-skull-count>, <secondary-skull-count>
extern "C" bool parse_xml_lobby_campaign_metagame_scoring(void *context, wchar_t *output, long capacity);
extern "C" bool parse_xml_lobby_campaign_primary_skull_count(void *context, wchar_t *output, long capacity);
extern "C" bool parse_xml_lobby_campaign_secondary_skull_count(void *context, wchar_t *output, long capacity);
// ODST 0x825a84e0: the Firefight lobby's <lobby-campaign-level> is the arena (the insertion's name)
extern "C" bool parse_xml_lobby_survival_map_name(void *context, wchar_t *output, long capacity);


#endif // INTERFACE_GUI_SCREENS_PREGAME_LOBBY_GUI_SCREEN_PREGAME_LOBBY_CAMPAIGN_H
