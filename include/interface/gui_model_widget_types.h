#ifndef INTERFACE_GUI_MODEL_WIDGET_TYPES_H
#define INTERFACE_GUI_MODEL_WIDGET_TYPES_H

#include "interface/gui_widget.h"
#include "interface/core_widget_definition.h"
#include "game/player_types.h"
#include <stddef.h>

class c_function_definition;
struct s_model_widget_block;
struct s_model_widget_definition;
struct s_gui_model_widget_render_data : s_gui_widget_render_data
{
    union { long object_index; long pda_definition_index; };
    s_player_appearance player_appearance;
    real_point3d camera_position;
    real_vector3d camera_up;
    real_vector3d camera_forward;
    float field_of_view;
    union { unsigned long tint; float pda_alpha; };
    real_rectangle2d texture_bounds;
    bool render_roster_stage;
    bool render_pda_map;
};

typedef char model_widget_render_tint_offset[(offsetof(s_gui_model_widget_render_data, tint) == 0x78) ? 1 : -1];

// Main-menu string IDs in the isolated ODST namespace used by the cache loader.
enum { k_odst_roster_model_name = 0xb023, k_odst_first_service_tag_glyph = 0x8912 };
#if defined(HALO3_64BIT)
enum { k_model_camera_masterchief = 197, k_model_camera_dervish = 198 };
#endif

inline long gui_service_tag_sprite_frame(wchar_t ch)
{
    if (ch >= L'a' && ch <= L'z')
        ch -= L'a' - L'A';
    return ((ch >= L'A' && ch <= L'Z') || (ch >= L'0' && ch <= L'9')) ? (long)(ch - L' ') : -1;
}

struct s_model_widget_camera;
struct s_runtime_model_widget_definition : s_runtime_core_widget_definition
{
    const s_model_widget_definition *cameras;
    const s_model_widget_definition *globals;
    const s_model_widget_definition *slices;
};

// Model widget state based on c_gui_widget.
// Holds the runtime definition and player appearance.
class c_gui_model_widget : public c_gui_widget
{
public:
    c_gui_model_widget();
#if defined(HALO3_64BIT)
    virtual ~c_gui_model_widget();
#else
    virtual ~c_gui_model_widget() {}
#endif
    virtual void initialize(const s_model_widget_block *definition);
    virtual void post_initialize();
    virtual s_runtime_core_widget_definition *get_core_definition();
    virtual void assemble_render_data(s_gui_widget_render_data *render_data, const rectangle2d *window_bounds,
        e_controller_index local_controller_index, bool apply_translation, bool apply_scale, bool apply_rotation);
    void add_definition_fields(const s_model_widget_definition *definition, bool require_nonzero_bounds);
    const s_model_widget_camera *get_current_model_element();
    long roster_seat() const;
    void reset_player_appearance();
    void set_player_appearance(const s_player_appearance *appearance, long appearance_index);
    bool handle_camera_input(float angle_delta, float position_delta);
    const s_player_appearance *get_player_appearance() const { return &m_player_appearance; }
    static long render(const s_gui_model_widget_render_data *render_data);

    s_runtime_model_widget_definition m_definition;
    s_player_appearance m_player_appearance;
    long m_appearance_index;
    float m_yaw;
    float m_zoom;
#if defined(HALO3_64BIT)
private:
    void delete_authored_object();
    long m_authored_object;
#endif
};

#endif // INTERFACE_GUI_MODEL_WIDGET_TYPES_H
