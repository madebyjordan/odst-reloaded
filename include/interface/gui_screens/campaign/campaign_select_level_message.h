#ifndef INTERFACE_CAMPAIGN_SELECT_LEVEL_MESSAGE_H
#define INTERFACE_CAMPAIGN_SELECT_LEVEL_MESSAGE_H

#include "interface/user_interface_messages.h"

class c_load_campaign_select_level_screen_message : public c_load_screen_message
{
public:
    virtual void apply_initial_state(c_gui_screen_widget *screen) const;
    __forceinline c_load_campaign_select_level_screen_message(e_controller_index controller, e_window_index window, long layered_position,
        long setup_mode, long campaign_id, long map_id)
        : c_load_screen_message(0x100a5, controller, window, layered_position)
    {
        m_campaign_setup_mode = setup_mode;
        m_campaign_id = campaign_id;
        m_map_id = map_id;
    }

    long m_campaign_setup_mode;
    long m_campaign_id;
    long m_map_id;
};

// ODST: the Firefight lobby's arena picker (retail 0x8257f118: a 0x4c-byte message with vtable 0x82057a7c for the
// survival_select_level screen). It adds the session's insertion point at +0x48, so the picker can focus the current arena.
class c_load_survival_select_level_screen_message : public c_load_campaign_select_level_screen_message
{
public:
    virtual void apply_initial_state(c_gui_screen_widget *screen) const;
    __forceinline c_load_survival_select_level_screen_message(long screen_name, e_controller_index controller, e_window_index window,
        long layered_position, long setup_mode, long campaign_id, long map_id, short insertion_point)
        : c_load_campaign_select_level_screen_message(controller, window, layered_position, setup_mode, campaign_id, map_id)
    {
        m_screen_name = screen_name;
        m_insertion_point = insertion_point;
    }

    short m_insertion_point;
};

#endif
