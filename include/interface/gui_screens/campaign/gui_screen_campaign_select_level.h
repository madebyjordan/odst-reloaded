#ifndef INTERFACE_GUI_SCREENS_CAMPAIGN_GUI_SCREEN_CAMPAIGN_SELECT_LEVEL_H
#define INTERFACE_GUI_SCREENS_CAMPAIGN_GUI_SCREEN_CAMPAIGN_SELECT_LEVEL_H

#include "interface/gui_selected_items_level.h"

// Functions defined in src/interfacelibxbox/gui_screen_campaign_select_level.cpp.

#include "interface/c_gui_screen_widget.h"

class c_gui_screen_campaign_select_level : public c_gui_screen_widget
{
public:
    __forceinline c_gui_screen_campaign_select_level(long name) :
        c_gui_screen_widget(name), m_mode(0), m_campaign_id(-1)
    {
        m_map_id = -1;
        m_insertion_point = 0;
        m_controller = k_no_controller;
        m_can_resume_solo = false;
        m_can_resume_coop = false;
    }
    virtual void initialize();
    virtual void post_initialize();
    virtual bool handle_controller_input_message(const c_controller_input_message *message);
    virtual bool handle_list_item_chosen(const c_controller_input_message *message, long list_name,
        c_gui_list_item_widget *list_item, c_gui_data *data);
    virtual void initialize_datasource();
    virtual bool handle_dialog_result(const c_dialog_result_message *message);
    virtual void update(unsigned long);
    virtual c_gui_bitmap_widget *create_bitmap_widget(const s_runtime_bitmap_widget_definition *definition);
    unsigned long m_mode;
    long m_campaign_id, m_map_id;
    short m_insertion_point; // ODST +0x1aac: the active campaign or Firefight insertion
    e_controller_index m_controller; // ODST +0x1ab0
    bool m_can_resume_solo; // ODST +0x1ab4
    bool m_can_resume_coop; // ODST +0x1ab5
#if defined(HALO3_64BIT)
private:
    short m_insertion_completion_level = -1;
    e_controller_index m_insertion_completion_controller = k_no_controller;
    unsigned short m_insertion_completion_mask = 0;
#endif
};

// ODST: the Firefight arena list (retail 0x8257ba60, vtable 0x82057878): one entry per Firefight insertion (mapinfo
// flag 0x1) of every campaign map, in campaign order and unsorted, each naming its map and insertion (m_extra). An
// arena the controller's profile has not unlocked shows survival_level_locked and is locked. Retail sizes the list for
// 64 maps x 9 insertions; the port reuses the 64-entry level list and stops when it is full (ODST has 10 arenas).
class c_gui_survival_level_datasource : public c_gui_level_subitem_selectable_item_datasource
{
public:
    virtual bool initialize_levels(long controller, long name, long campaign);
};

extern "C" void gui_screen_campaign_select_level_handle_selection(c_gui_screen_campaign_select_level *screen, long controller_index);

#endif // INTERFACE_GUI_SCREENS_CAMPAIGN_GUI_SCREEN_CAMPAIGN_SELECT_LEVEL_H
