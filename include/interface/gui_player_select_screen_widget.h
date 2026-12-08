#ifndef INTERFACE_GUI_PLAYER_SELECT_SCREEN_WIDGET_H
#define INTERFACE_GUI_PLAYER_SELECT_SCREEN_WIDGET_H

#include "interface/gui_screens/player_select/gui_player_select_screen_widget.h"

#if defined(HALO3_64BIT)
// Retail ODST uses this class for both campaign_select_scoring and survival_select_scoring.
class c_gui_screen_select_scoring : public c_gui_screen_widget
{
public:
    explicit c_gui_screen_select_scoring(long name);
    void initialize() override;
    bool handle_list_item_chosen(const c_controller_input_message *message, long list_name,
        c_gui_list_item_widget *item, c_gui_data *data) override;
    bool handle_dialog_result(const c_dialog_result_message *message) override;

private:
    short m_pending_scoring;
};
#endif

#endif // INTERFACE_GUI_PLAYER_SELECT_SCREEN_WIDGET_H
