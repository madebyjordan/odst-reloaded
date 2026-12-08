#ifndef RENDER_RENDER_OBJECTS_H
#define RENDER_RENDER_OBJECTS_H

#include "objects/object_reference_types.h"
#include <stddef.h>
#include "math/real_math_types.h"

// Functions defined in src/graphicslibxbox/render_objects.cpp.

void __tls_set_g_render_object_globals_allocator(void *allocator);
void render_objects_reset_render_state(long unused);

template<long, void (*)(void *), void (*)(void *), void (*)(void *)>
class t_restricted_allocation_manager;
extern t_restricted_allocation_manager<4, static_cast<void (*)(void *)>(0), static_cast<void (*)(void *)>(0),
    &__tls_set_g_render_object_globals_allocator> g_render_object_globals_allocator;

struct render_lighting;

extern "C" bool object_get_render_model_instance_bitfield_visible(long object_index, void **out_address);
extern "C" void render_objects_set_hiz_stencil_state(void *memory);
class c_player_view;
extern "C" void render_objects_render_transparent_pass(c_player_view *view);
extern "C" long render_objects_set_lighting_constants(const render_lighting *lighting, long result, long type);

struct s_mesh_part_counter;
struct s_render_object_info;

extern "C" void render_objects_add_instance_mesh_part(s_mesh_part_counter *counter, s_render_object_info *object_info, unsigned long flags);
extern "C" float render_objects_compute_falloff_weight(float p0, float p1, float p2, float p3);
extern "C" void render_objects_render_object_context(long object_index, long entry_point, long p2, char p3);
extern "C" void render_objects_submit_visible_hierarchy(long first_object, long object_count,
    long context_parameters, unsigned long flags, unsigned long submit_flags);
extern "C" void render_objects_render_shield_impact(const void *user_data, long user_context);

union real_point3d;
struct s_object_render_context;

extern "C" void render_objects_update_element_weights(s_cluster_reference cluster_reference, const real_point3d *point);
extern "C" void render_objects_submit_active_camo_parts(s_object_render_context *context, s_render_object_info *object_info,
    unsigned char transparent, unsigned char lighting_flag);

// Set while the hierarchical-Z stencil pass is in use: render_albedo, player_view_render_opaque_objects and the
// transparency pass set the hi-z stencil state only then.
extern "C" bool g_render_hiz_stencil_enabled;

// ODST screen-effect values (0x60 bytes, the accumulator of 0x82349c30): Halo 3's 14 channels, then ten ODST ones.
// Every channel keeps its strongest weighted contribution except the colour filter, which keeps its weakest
// blend toward white, and the motion-suck direction, which sums each effect's direction scaled by its strength.
struct render_objects_screen_effect_settings
{
    float channels[8];                      // exposure boost, hues, saturation, desaturation, contrast, gammas
    real_rgb_color color_filter;
    real_rgb_color color_floor;
    float tron;                             // +0x38: the depth-render overlay of render_static_lighting
    float motion_suck;                      // +0x3c
    real_vector3d motion_suck_direction;    // +0x40: postprocess_player_view moves the previous view by it
    float horizontal_blur;                  // +0x4c
    float vertical_blur;                    // +0x50
    float vision_mode;                      // +0x54: VISR intensity
    float vision_noise;                     // +0x58
    float hud_fade;                         // +0x5c
};
static_assert(offsetof(render_objects_screen_effect_settings, tron) == 0x38, "ODST 0x8216db74: lfs 0xd8(r1)");
static_assert(offsetof(render_objects_screen_effect_settings, motion_suck_direction) == 0x40, "ODST 0x8216e170");
static_assert(offsetof(render_objects_screen_effect_settings, horizontal_blur) == 0x4c, "ODST 0x8216e498");
static_assert(offsetof(render_objects_screen_effect_settings, vision_mode) == 0x54, "ODST 0x8216dbcc");
static_assert(offsetof(render_objects_screen_effect_settings, hud_fade) == 0x5c, "ODST 0x8216dba8");
static_assert(sizeof(render_objects_screen_effect_settings) == 0x60, "ODST 0x8234a4e8..0x8234a548");

// ODST shader_screen (rmss, TagTool ShaderScreen): these follow its 0x40-byte render method.
struct s_shader_screen_fields
{
    long material;                          // string id
    unsigned char render_layer;             // 0: before the HUD and UI, 1: after them (0x821ca818)
    signed char sorting_order;              // 0x82349f78
    unsigned char flags;                    // bit 0: resolve the screen before drawing (0x821ca834)
    unsigned char pad;
};
static_assert(sizeof(s_shader_screen_fields) == 8, "rmss +0x40..+0x48");
static inline const s_shader_screen_fields *shader_screen_get_fields(const void *definition)
{
    return (const s_shader_screen_fields *)((const char *)definition + 0x40);
}

// An active screen-effect screen_shader (rmss), as ODST 0x82349f38 records it (0x24 bytes).
struct render_objects_screen_shader
{
    long definition_index;                  // the rmss tag
    float weight;                           // the effect's weight: its shader's "alpha" input
    float time;                             // the effect's time fraction: "parent_time"
    long sorting_order;                     // rmss +0x45; the list is kept in ascending order
    long object_index;                      // the attachment's object, for the shader's other inputs
    real_rectangle2d bounds;                // screen bounds; empty means the whole screen
};
static_assert(sizeof(render_objects_screen_shader) == 0x24, "ODST 0x82349fcc: 9 words per entry");

// At most eight per view (0x124 bytes); the ninth and later are dropped.
struct render_objects_screen_shader_list
{
    enum { k_maximum_count = 8 };
    render_objects_screen_shader shaders[k_maximum_count];
    long count;
};
static_assert(offsetof(render_objects_screen_shader_list, count) == 0x120, "ODST 0x82349f4c: lwz 0x120(r3)");

float render_objects_screen_effect_field_of_view(const real_point3d *position, const real_vector3d *forward,
    long user_index, float field_of_view);
// ODST 0x8234a4a8: the view's render-thread screen effects and their active screen shaders (shaders may be null).
void render_objects_compute_screen_effects(const real_point3d *position, const real_vector3d *forward,
    render_objects_screen_effect_settings *values, render_objects_screen_shader_list *shaders, long user_index);
// Halo 3's entry point, kept for the screenshot path (rasterizer_dx9_dynamic_geometry.cpp), whose buffer holds only
// Halo 3's 14 channels: it writes those 0x38 bytes and nothing more.
struct render_objects_static_lighting_screen_effect_settings;
extern "C" void render_objects_compute_screen_effect(const real_point3d *position, const real_vector3d *forward,
    render_objects_static_lighting_screen_effect_settings *values, long user_index);

// ODST 0x821ca760 (render_vision_mode.cpp): draws the list's screen shaders of one render layer, before the HUD and UI
// (pre_ui) or after them, into target (a c_rasterizer::e_surface), resolving the display into resolve_surface for
// those that ask; view_bounds, when given, maps the quad's screen space.
void render_objects_render_screen_shaders(const render_objects_screen_shader_list *shaders, bool pre_ui, long target,
    long resolve_surface, const real_rectangle2d *view_bounds);
// ODST 0x8216e498..0x8216e614 (render_vision_mode.cpp): blends the blurred display over it by the blur channels.
void render_objects_render_screen_effect_blur(const render_objects_screen_effect_settings *values);

extern "C" void *render_objects_get_cluster_element(s_cluster_reference reference, const char **out_name);

extern "C" void render_objects_reset_cached_indices(void);

#endif // RENDER_RENDER_OBJECTS_H
