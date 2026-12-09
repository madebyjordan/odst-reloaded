#ifndef PORT_PROBE_HD_TEXT_ATLAS_H
#define PORT_PROBE_HD_TEXT_ATLAS_H

#include "port_hd_font_family.h"

struct D3DTexture;
union real_rectangle2d;

struct s_port_ui_hd_glyph
{
    int width, height, bearing_y;
    float ink_center_x;
    int bearing_x;
    float advance;
};

// Where port_hd_place_glyph put an HD text glyph's pen, in the caller's units, with its advance, the font's size and a
// retail pixel. `advance` is 0 for a keycap or a glyph cut by the clip, which keep the retail layout.
struct s_port_hd_glyph_pen
{
    float pen, advance, em, pixel, baseline;
};

float port_ui_retail_glyph_center_x(const unsigned short *pixels, int width, int height);

bool port_menu_hd_text_enabled();
bool port_ui_hd_text_enabled();
bool port_ui_hd_text_prepare_atlas();
int port_hd_hud_slot(const real_rectangle2d &texels);
D3DTexture *port_hd_place_glyph(int slot, float screen_scale, real_rectangle2d *position,
    const real_rectangle2d *retail_texels, real_rectangle2d *hd_uv, s_port_hd_glyph_pen *pen = 0);
// Allocates the HD and SDF glyph atlases' texture memory; call once at shell start, while the 16 MB each needs below
// 4 GB is still free.
void port_ui_hd_text_reserve_atlases();
D3DTexture *port_ui_hd_text_glyph(e_port_hd_font_family family, int strike_size, unsigned int pixel_height, unsigned int codepoint,
    s_port_ui_hd_glyph *out_glyph, real_rectangle2d *uv);
// The size in atlas texels of `uv`, a piece of the HD glyph atlas.
void port_ui_hd_atlas_texels(const real_rectangle2d *uv, float *width, float *height);
// A keyboard and mouse prompt keycap (keycap.h) drawn whole at width x height pixels, from the HD glyph atlas.
D3DTexture *port_ui_hd_keycap_glyph(unsigned int character, unsigned int width, unsigned int height, real_rectangle2d *uv);

#endif
