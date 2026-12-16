#ifndef INTERFACE_USER_INTERFACE_PDA_H
#define INTERFACE_USER_INTERFACE_PDA_H

#include <stddef.h>
#include "math/real_math_types.h"
#include "shell/shell_types.h"
#include "tag_files/tag_types.h"

struct s_pda_model
{
    s_tag_reference model;
    short color_index;
    short padding;
    real_point2d scale;
};
struct s_pda_color
{
    real_rgb_color color;
    float intensity;
};
struct s_pda_definition
{
    long name;
    c_typed_tag_block<s_pda_model> models;
    c_typed_tag_block<s_pda_color> colors;
    s_tag_reference movement_map, height_map;
    float min_height, max_height, falloff_radius;
    real_point2d initial_position;
    real_point3d minimum, maximum;
    real_point3d minimum_camera_offset, minimum_focal_offset;
    real_point3d maximum_camera_offset, maximum_focal_offset;
    float initial_zoom, zoom_speed, movement_speed;
    real_euler_angles2d initial_rotation, minimum_rotation, maximum_rotation; // yaw, pitch in radians
    float rotation_speed;
};
static_assert(sizeof(s_pda_model) == 0x1c && offsetof(s_pda_model, color_index) == 0x10 &&
    offsetof(s_pda_model, scale) == 0x14, "ODST 0x821c4520");
static_assert(sizeof(s_pda_color) == 0x10 && offsetof(s_pda_color, intensity) == 0xc, "ODST 0x821c9e80");
static_assert(sizeof(s_pda_definition) == 0xc0 && offsetof(s_pda_definition, minimum) == 0x50, "ODST 0x8235ec18");
static_assert(offsetof(s_pda_definition, models) == 0x04 && offsetof(s_pda_definition, colors) == 0x10 &&
    offsetof(s_pda_definition, falloff_radius) == 0x44, "ODST model and composite pass");
static_assert(offsetof(s_pda_definition, movement_map.index) == 0x28 &&
    offsetof(s_pda_definition, height_map.index) == 0x38 &&
    offsetof(s_pda_definition, initial_position) == 0x48, "ODST 0x825a1708, 0x825a2c2c, 0x825a0864");
static_assert(offsetof(s_pda_definition, minimum_camera_offset) == 0x68 &&
    offsetof(s_pda_definition, maximum_focal_offset) == 0x8c, "ODST 0x825a28e8");
static_assert(offsetof(s_pda_definition, initial_zoom) == 0x98 &&
    offsetof(s_pda_definition, initial_rotation) == 0xa4, "ODST 0x825a0740");
static_assert(offsetof(s_pda_definition, rotation_speed) == 0xbc, "ODST 0x825a18b8");

struct s_pda_user
{
    unsigned char reserved[0x1c];
    unsigned char input_mask;
    unsigned char padding[3];
};
struct s_pda_player_globals { s_pda_user users[4]; };
static_assert(offsetof(s_pda_user, input_mask) == 0x1c && sizeof(s_pda_user) == 0x20,
    "ODST 0x8254a2c4 input permissions");

struct s_pda_footprint
{
    long created, expires;
    real_point3d position;
};
struct s_pda_marker
{
    long type, label;
    short index;
    short padding;
};
struct s_pda_marker_group
{
    long name, count;
    s_pda_marker markers[32];
};
static_assert(sizeof(s_pda_marker_group) == 0x188, "ODST 0x82541b58 marker group");
struct s_pda_camera_state
{
    bool initialized, moved;
    long definition;
    unsigned long last_update;
    real_point3d center;
    real_vector2d pan_velocity;
    float zoom, zoom_velocity;
    real_euler_angles2d rotation;
    real_vector2d reserved_orbit_velocity; // Preserve the campaign-state checkpoint layout.
};
struct s_pda_player_state
{
    long player_index, selected_beacon;
    bool enabled, nav_enabled, audio_enabled, objectives_enabled;
    bool active, arg_pressed, arg_held, has_spawned;
    unsigned short hero_medals;
    short recording;
    long arg_target, arg_pressed_at, respawn_at;
    s_pda_camera_state camera;
    s_pda_footprint footprints[16];
    bool waypoint_set;
    bool beacon_waypoint_set;
    short beacon_waypoint;
    real_point3d waypoint;
};
static_assert(offsetof(s_pda_player_state, waypoint) == offsetof(s_pda_player_state, waypoint_set) + 4,
    "PDA checkpoint waypoint layout");

struct s_pda_map_state
{
    long definition;
    float footprint_dead_zone;
    s_pda_player_state players[4];
    s_pda_marker_group groups[8];
    bool bonus_timer_visible, bonus_timer_running;
    long bonus_timer, bonus_target, bonus_start_score, bonus_score;
};
extern __declspec(thread) s_pda_map_state *g_odst_map_state;
s_pda_player_state *pda_get_player(long player_index);
bool pda_set_screen(long player_index, bool open);
bool pda_screen_is_open(long player_index);
bool user_interface_pda_is_active(e_window_index window);
bool user_interface_pda_has_live_panel(e_window_index window);
void user_interface_pda_close(e_window_index window);
void user_interface_pda_open(e_controller_index controller, bool restore_last_tab);
void pda_play_arg_sound(long name);
void pda_stop_arg_sound();
void pda_clear_waypoint_events();
bool pda_arg_sound_is_playing();
#if defined(HALO3_64BIT)
void players_queue_pda_zoom(long player_index, bool zoom_in);
#endif

class c_gui_model_widget;
struct s_gui_model_widget_render_data;
struct render_camera;
struct render_projection;
bool pda_assemble_map(c_gui_model_widget &widget, s_gui_model_widget_render_data &model);
void pda_draw_map(const s_gui_model_widget_render_data &model, const rectangle2d &window);
void render_pda_city(const s_pda_definition &definition, const render_camera &camera,
    const render_projection &projection, const rectangle2d &viewport, const rectangle2d &bounds, float opacity);
#endif
