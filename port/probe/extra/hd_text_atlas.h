#ifndef PORT_PROBE_HD_TEXT_ATLAS_H
#define PORT_PROBE_HD_TEXT_ATLAS_H

#include "port_hd_font_family.h"

struct D3DTexture;
struct s_font_header;
union real_rectangle2d;

// An HD glyph in the atlas: its size in pixels, its left edge right of the whole pixel its pen is in and its top row
// above the baseline.
struct s_port_ui_hd_glyph
{
    int width, height, bearing_x, bearing_y;
};

// HD glyphs are drawn at a pen position to a quarter of a pixel.
const int k_port_hd_pen_phases = 4;
// The game sets its Conduit strikes with open letter-spacing: on average about 75/1000 em more than the font's own
// advances. HD text and key prompt legends keep that tracking.
const float k_port_hd_conduit_tracking = 0.075f;

// The HD font's spacing for a character of a strike, in the strike's pixels: the advance from its pen to the next pen,
// and the kerning from the previous character's.
struct s_port_hd_text_spacing
{
    float advance, kerning;
};

bool port_menu_hd_text_enabled();
bool port_ui_hd_text_enabled();
bool port_ui_hd_text_prepare_atlas();
// The HD font's spacing for `character` of the strike `header`, where HD text draws it. False for text drawn in the
// game's own font, which keeps the strike's own spacing.
bool port_hd_text_spacing(const s_font_header *header, unsigned long previous, unsigned long character,
    s_port_hd_text_spacing *spacing);
int port_hd_hud_slot(const real_rectangle2d &texels);
// The HD glyph of a glyph cache slot drawn in place of the part `retail_texels` of its tile at `position`, in units of
// which a render target pixel is 1 / pixels_x by 1 / pixels_y. On the pixel grid (unrotated screen text) it sits on whole
// pixels, its pen to a quarter of one.
D3DTexture *port_hd_place_glyph(int slot, float pixels_x, float pixels_y, bool pixel_grid, real_rectangle2d *position,
    const real_rectangle2d *retail_texels, real_rectangle2d *hd_uv);
// Allocates the HD and SDF glyph atlases' texture memory; call once at shell start, while the 16 MB each needs below
// 4 GB is still free.
void port_ui_hd_text_reserve_atlases();
// The HD font's codepoint for a strike's character.
unsigned int port_ui_hd_text_codepoint(e_port_hd_font_family family, int strike_size, unsigned int codepoint);
// A glyph at ppem_x by ppem_y pixels per em, its pen `phase` quarters of a pixel right of a whole pixel.
D3DTexture *port_ui_hd_text_glyph(e_port_hd_font_family family, int strike_size, float ppem_x, float ppem_y, int phase,
    unsigned int codepoint, s_port_ui_hd_glyph *out_glyph, real_rectangle2d *uv);
// The size in atlas texels of `uv`, a piece of the HD glyph atlas.
void port_ui_hd_atlas_texels(const real_rectangle2d *uv, float *width, float *height);
// A keyboard and mouse prompt keycap (keycap.h) drawn whole at width x height pixels, from the HD glyph atlas.
D3DTexture *port_ui_hd_keycap_glyph(unsigned int character, unsigned int width, unsigned int height, real_rectangle2d *uv);

#endif
