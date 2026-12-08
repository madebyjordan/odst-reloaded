#ifndef RENDER_RENDER_VISION_MODE_H
#define RENDER_RENDER_VISION_MODE_H

#include <stddef.h>
#include "math/function_definitions.h"
#include "tag_files/tag_types.h"

// ODST VISR (vision mode). Retail keeps it in vision_mode.obj (0x82342c18..0x82343cb8, between players.obj and
// decals.obj) and draws it through the new HUD-camera pass (0x821ca380 / 0x821c9600). The port draws the vision-mode
// branch of that pass directly from c_player_view::render, at the call site retail uses (0x8216e424).

// TagTool VisionMode.PingParametersBlock (Halo3ODST 0x14).
struct s_vision_mode_ping_parameters
{
    float radius;  // world units
    float speed;   // world units per second
    float width;   // world units
    float falloff; // power [0-10]
    float delay;   // seconds
};
static_assert(sizeof(s_vision_mode_ping_parameters) == 0x14, "vmdx ping parameters");

// TagTool VisionMode.PingColorBlock (Halo3ODST 0x38).
struct s_vision_mode_ping_color
{
    c_function_definition default_color;
    c_function_definition ping_color;
    float alpha;
    float default_intensity;
    float ping_intensity;
    float overlapping_dimming_factor;
};
static_assert(sizeof(s_vision_mode_ping_color) == 0x38, "vmdx ping color");

enum e_vision_mode_ping
{
    _vision_mode_ping_on_foot = 0,
    _vision_mode_ping_in_vehicle,
    _vision_mode_ping_flying_camera,
    k_vision_mode_ping_count
};

// The order 0x823431c0 uploads them in, and the classes the HUD-camera object pass writes into the stencil
// (class * 63.75; the environment keeps the 0xfe the stencil is cleared to).
enum e_vision_mode_class
{
    _vision_mode_class_weapon = 0, // neutral units, unheld weapons, equipment, machines, controls
    _vision_mode_class_ally,
    _vision_mode_class_enemy,
    _vision_mode_class_objective,  // terminals and device machines
    _vision_mode_class_environment,
    k_vision_mode_class_count
};

// vmdx (TagTool VisionMode, Halo3ODST 0x188).
struct s_vision_mode_definition
{
    unsigned short flags; // bit 0: first person only
    signed char internal_version;
    unsigned char pad;
    s_vision_mode_ping_parameters ping[k_vision_mode_ping_count];
    s_tag_reference ping_sound;
    s_vision_mode_ping_color colors[k_vision_mode_class_count];
    s_tag_reference mask_bitmap;
    s_tag_reference camera_fx_overlay;
};
static_assert(offsetof(s_vision_mode_definition, ping) == 0x04, "vmdx +0x04 (0x82342cac)");
static_assert(offsetof(s_vision_mode_definition, ping_sound.index) == 0x4c, "vmdx +0x4c (0x82343b30)");
static_assert(offsetof(s_vision_mode_definition, colors) == 0x50, "vmdx +0x50 (0x823436b8)");
static_assert(offsetof(s_vision_mode_definition, mask_bitmap.index) == 0x174, "vmdx +0x174 (0x823438ac)");
static_assert(sizeof(s_vision_mode_definition) == 0x188, "vmdx size");

class c_player_view;
struct render_camera;
struct render_projection;

void render_hud_camera_set_screen_to_world(const render_camera *camera, const render_projection *projection);

// ODST 0x82342e58: the scenario's mission vision mode, else the rasterizer globals' default.
const s_vision_mode_definition *vision_mode_get_definition();

// ODST 0x82343a08 (vision-mode render, intensity from the view's screen effects) with its HUD-camera pass.
void vision_mode_render(c_player_view *view, long user_index, float intensity, float dt);

// The render thread's frame time (g_main_render_timing_data->total), the dt retail passes to 0x82343a08.
float vision_mode_render_frame_time();

#endif // RENDER_RENDER_VISION_MODE_H
