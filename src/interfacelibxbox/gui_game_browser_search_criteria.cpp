// interfacelibxbox/gui_game_browser_search_criteria.obj: from the records 0x4e8238
// @flags /TP /O2
// @address 0x4e8238 ?get_current_model_element@c_gui_model_widget@@QAAPAUs_runtime_model_widget_element@@XZ

#include "interface/gui_screens/game_browser/gui_game_browser_search_criteria.h"
#include "interface/gui_model_widget_types.h"
#include "interface/model_widget_definition.h"

long c_gui_model_widget::roster_seat() const
{
    // ODST-only player_image, translated by the mapswap string-id table.
    return m_name == k_odst_roster_model_name && (unsigned long)m_appearance_index < 4 ? m_appearance_index : -1;
}

const s_model_widget_camera *c_gui_model_widget::get_current_model_element()
{
    if (!m_definition.cameras || !m_definition.cameras->elements.count())
        return NULL;
    const c_typed_tag_block<s_model_widget_camera> &cameras = m_definition.cameras->elements;
    long key = m_name;
#if defined(HALO3_64BIT)
    // ODST 0x825a0d68 tries the authored widget name before the model-choice camera.
    for (long i = 0; i < cameras.count(); ++i)
        if (cameras[i].name == key)
            return &cameras[i];
    if (m_name != k_odst_roster_model_name && (unsigned char)m_player_appearance.model_choice < 2)
        key = m_player_appearance.model_choice ? k_model_camera_dervish : k_model_camera_masterchief;
#else
    if (m_name != k_odst_roster_model_name && (unsigned char)m_player_appearance.model_choice < 2)
        key = m_player_appearance.model_choice ? 198 : 197;
#endif
    for (long i = 0; i < cameras.count(); ++i)
        if (cameras[i].name == key)
            return &cameras[i];
    return &cameras[0];
}
