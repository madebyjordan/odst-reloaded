#ifndef PORT_HD_FONT_H
#define PORT_HD_FONT_H

#if __has_include(<stdint.h>)
#include <stdint.h>
#else
// The game compiler uses the XDK headers, which have no stdint.h.
typedef __UINT8_TYPE__ uint8_t;
typedef __UINT32_TYPE__ uint32_t;
typedef __INT32_TYPE__ int32_t;
typedef __UINT64_TYPE__ uint64_t;
#endif
#include "port_abi.h"
#include "../include/port_hd_font_family.h"

#ifdef __cplusplus
extern "C" {
#endif

// A rasterized glyph: its coverage's size in pixels, the coverage's left edge right of the whole pixel the pen is in and
// its top row above the baseline.
typedef struct s_port_hd_glyph {
    int32_t width, height, bearing_x, bearing_y;
} s_port_hd_glyph;

// Zero when HD text is disabled or no HD font loaded.
PORT_MS_ABI int port_hd_font_available(void);
// The font's own spacing, in ems: a glyph's advance (zero when the font has no glyph for the codepoint) and the kerning
// between a pair.
PORT_MS_ABI int port_hd_font_advance(e_port_hd_font_family family, uint32_t codepoint, float *out_advance);
PORT_MS_ABI float port_hd_font_kerning(e_port_hd_font_family family, uint32_t first, uint32_t second);
// The glyph's coverage at ppem_x by ppem_y pixels per em, its pen shift_x of a pixel right of a whole pixel. Coverage is
// tightly packed, top row first. Zero when the font has no glyph or the coverage does not fit alpha_size.
PORT_MS_ABI int port_hd_font_render(e_port_hd_font_family family, float ppem_x, float ppem_y, float shift_x,
                                    uint32_t codepoint, s_port_hd_glyph *out, uint8_t *alpha, uint32_t alpha_size);

#ifdef __cplusplus
}
#endif

#endif
