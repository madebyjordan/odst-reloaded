// The HD fonts (port/data/fonts), rasterized by stb_truetype on every platform: the outlines unhinted at any size and
// sub-pixel position, with the fonts' own advances and kerning, so text lays out and draws the same on Windows and Linux.
#include "hd_font.h"
#include "det_math.h"
#include "port_config.h"
#include <stddef.h>

#ifdef _WIN32
__declspec(dllimport) char *__cdecl getenv(const char *name);
#else
extern char *getenv(const char *name);
#endif
extern void *malloc(size_t size);
extern void free(void *pointer);

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#define STBTT_ifloor(x) ((int)port_det_floor(x))
#define STBTT_iceil(x) ((int)port_det_ceil(x))
#define STBTT_sqrt(x) port_det_sqrt(x)
#define STBTT_pow(x, y) port_det_pow(x, y)
#define STBTT_fmod(x, y) port_det_fmod(x, y)
#define STBTT_cos(x) port_det_cos(x)
#define STBTT_acos(x) port_det_acos(x)
#define STBTT_fabs(x) port_det_fabs(x)
#define STBTT_malloc(x, u) ((void)(u), malloc(x))
#define STBTT_free(x, u) ((void)(u), free(x))
#define STBTT_assert(x) ((void)0)
#define STBTT_strlen(x) __builtin_strlen(x)
#define STBTT_memcpy __builtin_memcpy
#define STBTT_memset __builtin_memset
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "stb_truetype.h"
#pragma clang diagnostic pop

// The game can be launched directly, including from network shares on Windows.
static const uint8_t conduit[] = {
#embed "../../data/fonts/halo3.otf"
};
static const uint8_t tvnord[] = {
#embed "../../data/fonts/halo3_tvnord.otf"
};
static const uint8_t agency[] = {
#embed "../../data/fonts/halo3_agency.otf"
};

static struct {
    stbtt_fontinfo faces[PORT_HD_FONT_FAMILY_COUNT];
    float units_to_em[PORT_HD_FONT_FAMILY_COUNT]; // 0 for a font that did not load
    int initialized, available;
} g_fonts;

PORT_MS_ABI int port_hd_font_available(void)
{
    const char *guide = getenv("ODST_GUIDE_HD_TEXT");
    if (!port_config_hd_text() && !(guide && guide[0] == '1' && !guide[1]))
        return 0;
    if (!g_fonts.initialized) {
        static const uint8_t *const data[PORT_HD_FONT_FAMILY_COUNT] = { conduit, tvnord, agency };
        for (int i = 0; i < PORT_HD_FONT_FAMILY_COUNT; i++) {
            stbtt_fontinfo *face = &g_fonts.faces[i];
            if (stbtt_InitFont(face, data[i], 0)) {
                g_fonts.units_to_em[i] = stbtt_ScaleForMappingEmToPixels(face, 1.0f);
                g_fonts.available = 1;
            }
        }
        g_fonts.initialized = 1;
    }
    return g_fonts.available;
}

static const stbtt_fontinfo *face_of(e_port_hd_font_family family, float *units_to_em)
{
    if ((unsigned)family >= PORT_HD_FONT_FAMILY_COUNT || !port_hd_font_available() || !g_fonts.units_to_em[family])
        return NULL;
    *units_to_em = g_fonts.units_to_em[family];
    return &g_fonts.faces[family];
}

PORT_MS_ABI int port_hd_font_advance(e_port_hd_font_family family, uint32_t codepoint, float *out_advance)
{
    float units_to_em;
    const stbtt_fontinfo *face = face_of(family, &units_to_em);
    const int glyph = face ? stbtt_FindGlyphIndex(face, (int)codepoint) : 0;
    if (!glyph)
        return 0;
    int advance, left_bearing;
    stbtt_GetGlyphHMetrics(face, glyph, &advance, &left_bearing);
    *out_advance = advance * units_to_em;
    return 1;
}

PORT_MS_ABI float port_hd_font_kerning(e_port_hd_font_family family, uint32_t first, uint32_t second)
{
    float units_to_em;
    const stbtt_fontinfo *face = face_of(family, &units_to_em);
    if (!face || !first || !second || (!face->kern && !face->gpos))
        return 0.0f;
    return stbtt_GetCodepointKernAdvance(face, (int)first, (int)second) * units_to_em;
}

PORT_MS_ABI int port_hd_font_render(e_port_hd_font_family family, float ppem_x, float ppem_y, float shift_x,
                                    uint32_t codepoint, s_port_hd_glyph *out, uint8_t *alpha, uint32_t alpha_size)
{
    float units_to_em;
    const stbtt_fontinfo *face = face_of(family, &units_to_em);
    const int glyph = face && ppem_x > 0.0f && ppem_y > 0.0f ? stbtt_FindGlyphIndex(face, (int)codepoint) : 0;
    if (!glyph)
        return 0;
    const float scale_x = ppem_x * units_to_em, scale_y = ppem_y * units_to_em;
    int x0, y0, x1, y1;
    stbtt_GetGlyphBitmapBoxSubpixel(face, glyph, scale_x, scale_y, shift_x, 0.0f, &x0, &y0, &x1, &y1);
    int width = x1 - x0, height = y1 - y0;
    if (width > 0 && height > 0) {
        if (!alpha || (uint64_t)width * (uint64_t)height > alpha_size)
            return 0;
        stbtt_MakeGlyphBitmapSubpixel(face, alpha, width, height, width, scale_x, scale_y, shift_x, 0.0f, glyph);
    } else {
        width = height = x0 = y0 = 0;
    }
    out->width = width;
    out->height = height;
    out->bearing_x = x0;
    out->bearing_y = -y0;
    return 1;
}
