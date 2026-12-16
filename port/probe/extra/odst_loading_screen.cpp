// port/probe/extra: Halo 3: ODST's retail loading screen (the animated New Mombasa vector display), in place of Halo 3's
// blue ring. Decompiled from ODST Disc 1 (odst_disc1.pe): the draw 0x821aeb00 / 0x821b79f8 / 0x821ba0a8, the loader
// 0x821aea30 / 0x821b77e8 / 0x821baab0 / 0x821bade0 / 0x821bac90, the progress 0x821aedc8 / 0x823400e8, the completion
// test 0x821aec00, the reset 0x821aefe0 and the animation driver 0x821bbdb8.
//
// No retail bytes live here or anywhere in git. At startup the screen's data is read from the user's disc: the
// 0x225fe-byte movie (VA 0x82793fc8), its audio cues (0x8284e918) and the embedded Xenos shader functions, from
// d:\odst_disc1.pe (an expanded image, port/tools/xex2pe) or else d:\default.xex (port_xex_read_image). Without them
// (another disc, an unknown build, ODST_LOADING_SCREEN=0), or with a shader pack that has no translations of
// those functions,
// Halo 3's ring loading screen stays.
//
// The movie is a chunk stream ([u8 type][be16 size]...), big-endian and kept so: every field is read through the
// accessors below, and every pointer field holds a byte offset into the movie (retail relocates them in place, which a
// 64-bit host cannot fit in 4 bytes). Chunks: 0/2/0x14 group / text nodes, 1 path-shape instances, 2 rounded
// rectangles, 3 path shapes, 9 animation clips, 0x15 fonts (RLE A8 glyph strips), 0x16 bitmaps (RLE A8), 0x17 bitmap
// instances, 0x18 sounds. The screen is authored in a 1280x720 space; the projection fills the render target's height
// and centers the width (wider screens show bars, narrower ones crop the sides as ODST's 4:3 mode does).
//
#include <xtl.h>
#include <xaudio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "audio/port_audio.h"
#include "audio/xma_decoder.h"
#include "math/real_math_types.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_main_globals.h"
#include "main/main_render_loading_types.h"
#include "multithreading/thread_tls.h"
#include "main/odst_loading_screen.h"

extern "C" void rasterizer_set_alpha_test_enabled(unsigned char enable, int value);
extern "C" void rasterizer_set_device_alpha_blend_mode(D3DDevice *device, long alpha_blend_mode);
extern "C" int port_xex_read_image(unsigned int virtual_address, void *buffer, unsigned int size);
extern "C" int port_vk_shader_pack_has_microcode(const void *object); // port/sdk/d3d/vulkan_device.cpp
extern "C" c_rasterizer::e_stencil_mode g_rasterizer_stencil_mode;

namespace {

typedef unsigned char byte;

// ---- the retail image ----
const unsigned int k_image_base = 0x82000000u;
const unsigned int k_movie_address = 0x82793fc8u;
const unsigned int k_movie_size = 0x225feu;
const unsigned int k_sound_cues_address = 0x8284e918u;
const unsigned int k_shader_first = 0x8284f388u;
const unsigned int k_shader_end = 0x828507dcu;

// The 9 shared shader slots (0x821af0c0). Slot 1 is Bink. Slots 2..7 belong to the loading screen.
// The text and copy shaders (0 and 8) and Bink's vertex shader are identical in both titles.
const unsigned int k_pixel_shaders[9] = { 0x8284f850u, 0x8284f988u, 0x8284fc20u, 0x82850148u, 0x82850360u, 0x82850430u,
    0x8284ff48u, 0x82850550u, 0x828506b8u };
const unsigned int k_vertex_shaders[9] = { 0x8284f388u, 0x8284f388u, 0x8284f4a0u, 0x8284f5e0u, 0x8284f4a0u, 0x8284f4a0u,
    0x8284f4a0u, 0x8284f4a0u, 0x8284f760u };
const long k_first_loading_slot = 2, k_last_loading_slot = 7;

// The movie's nodes and clips the code names (offsets into the movie).
const unsigned int k_root_node = 0x14b1c;
const unsigned int k_clock_text_node = 0x18542;
const unsigned int k_dim_quarter_nodes[2] = { 0x14b73, 0x15083 };
const unsigned int k_dim_half_nodes[2] = { 0x15593, 0x158a5 };
const unsigned int k_dim_tenths_nodes[2] = { 0x15bb7, 0x15e72 };
const unsigned int k_blurred_nodes[3] = { 0x15083, 0x158a5, 0x15e72 };
const unsigned int k_clip_intro_audio = 0xc1fe, k_clip_intro = 0x502f, k_clip_ambience = 0xee5e, k_clip_title = 0x763,
                   k_clip_main = 0x56b0, k_clip_outro = 0x6afe, k_clip_outro_2 = 0x10b50;
const unsigned int k_clip_loops[9] = { 0x18d1, 0x8da, 0xa21, 0x4977, 0x7b42, 0x69fb, 0x6309, 0xfc86, 0xec6b };
const unsigned int k_clips_a[6] = { 0x28e0, 0x1b37, 0x81be, 0x8ce4, 0x9fd2, 0xacb3 }; // 0x8284e8ec
const unsigned int k_clips_b[5] = { 0x3e9b, 0x4079, 0x3c25, 0xe3e0, 0x46f1 };        // 0x8284e904

// The cull rectangle 0x8284e8dc: the authored screen (x0, x1, y0, y1).
const float k_cull[4] = { 0.0f, 1280.0f, 0.0f, 720.0f };
const float k_virtual_width = 1280.0f, k_virtual_height = 720.0f;

// ODST surface 21 (the resolve target of the background blur) is Halo 3's 20 (ODST's surface table inserts 8).
const c_rasterizer::e_surface k_surface_blur = (c_rasterizer::e_surface)20;

struct s_vertex { float x, y, u, v; };

struct s_clip_instance { unsigned int clip; long start; long last_frame; long mode; }; // 0x829b2e00, 16 bytes each
const long k_maximum_clips = 16;

struct s_texture_entry { unsigned int chunk; D3DTexture *texture; };
const long k_maximum_textures = 16;

struct s_globals {
    bool attempted, available, resources_ready, textures_filled, retail_bink;
    byte *movie;                       // k_movie_size bytes, then the clock string (64)
    byte *shader_data;                 // k_shader_end - k_shader_first bytes, 4-aligned
    D3DPixelShader *pixel_shaders[9];  // retained loading resources for slots 2..7
    D3DVertexShader *vertex_shaders[9];
    D3DVertexDeclaration *declaration; // 0x828c66cc
    D3DVertexBuffer *quad_buffer;      // 0x828c66dc
    D3DBaseTexture *noise_texture;     // 0x828c66e8: 32x32x32 A8
    s_texture_entry textures[k_maximum_textures];
    long texture_count;
    unsigned int fonts[8];             // 0x828c66b0
    long font_count;                   // 0x828c66bc
    float projection[16];              // 0x829b2dc0, per frame
    float content_x0, content_scale, target_width, target_height;
    float alpha;                       // 0x828c66d8
    float z_value;                     // 0x828c66ec
    long stencil_depth;                // 0x828c66d0
    long z_depth;                      // 0x828c66c8
    float time;                        // 0x831c0218
    unsigned int seed;                 // 0x828faf38
    long state;                        // 0x828c66e0
    long clip_a, clip_b;               // 0x828c669c, 0x828c6698
    s_clip_instance clips[k_maximum_clips];
    long clip_count;                   // 0x828c66a0
    long clip_time;                    // 0x828c66e4
    byte sound_cues[80][20];           // big-endian clip VA, sound VA, frame, loop count, pitch in cents
    bool sound_cues_loaded;
    IXAudioSourceVoice *voices[4];     // 0x828c6688
    unsigned long last_elapsed;        // loading globals +0x24
    float rate;                        // loading globals +0x28
};
s_globals g_odst;

// ---- movie access (big-endian) ----
inline unsigned int be16(const byte *p) { return ((unsigned int)p[0] << 8) | p[1]; }
inline unsigned int be32(const byte *p)
{
    return ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) | ((unsigned int)p[2] << 8) | p[3];
}
inline void put16(byte *p, unsigned int v) { p[0] = (byte)(v >> 8); p[1] = (byte)v; }
inline void put32(byte *p, unsigned int v) { p[0] = (byte)(v >> 24); p[1] = (byte)(v >> 16); p[2] = (byte)(v >> 8); p[3] = (byte)v; }
inline float bits_float(unsigned int bits) { float f; memcpy(&f, &bits, 4); return f; }
inline unsigned int float_bits(float f) { unsigned int bits; memcpy(&bits, &f, 4); return bits; }

// 0x821741f8 half_to_real
float half_to_real(unsigned int half)
{
    unsigned int exponent = (half >> 10) & 0x1f, sign = (half >> 15) & 1, mantissa = half & 0x3ff;
    if (exponent == 0x1f)
        return bits_float(mantissa == 0 ? (sign << 31) | 0x7f800000u : (mantissa & 1) | (sign << 31) | 0x7fc00000u);
    if (exponent == 0) {
        if (mantissa == 0)
            return bits_float(sign << 31);
        do {
            mantissa <<= 1;
            exponent--;
        } while (!(mantissa & 0x400));
        exponent++;
    }
    mantissa &= ~0x400u;
    return bits_float((((sign << 18) | mantissa) << 13) | ((exponent + 0x70) << 23));
}

// 0x821b7218 real_to_half
unsigned int real_to_half(float value)
{
    unsigned int bits = float_bits(value);
    unsigned int sign = (bits >> 16) & 0x8000;
    int exponent = (int)((bits >> 23) & 0xff) - 0x70;
    unsigned int mantissa = bits & 0x7fffff;
    if (exponent <= 0) {
        if (exponent < -10)
            return 0;
        int shifted = (int)(mantissa | 0x800000) >> (1 - exponent);
        if (shifted & 0x1000)
            shifted += 0x2000;
        return ((unsigned int)(shifted >> 13) | sign) & 0xffff;
    }
    if (exponent == 0x8f)
        return mantissa == 0 ? (sign | 0x7c00) : ((mantissa & 1) | sign | 0x7c02);
    if (mantissa & 0x1000) {
        mantissa += 0x2000;
        if (mantissa & 0x800000) {
            mantissa = 0;
            exponent++;
        }
    }
    if (exponent > 0x1e)
        return sign | 0x7c00;
    return ((mantissa >> 13) | ((unsigned int)exponent << 10) | sign) & 0xffff;
}

inline byte *movie(unsigned int offset) { return g_odst.movie + offset; }
inline unsigned int offset_of(const byte *p) { return (unsigned int)(p - g_odst.movie); }
inline float half_at(const byte *p, int offset) { return half_to_real(be16(p + offset)); }
inline float float_at(const byte *p, int offset) { return bits_float(be32(p + offset)); }
// A pointer field (child, sibling, shape, clip target): an offset, 0xffffffff for none.
inline byte *link_at(const byte *p, int offset)
{
    unsigned int value = be32(p + offset);
    return value == 0xffffffffu || value >= k_movie_size ? NULL : movie(value);
}

// ---- matrices (row vectors, D3DX order) ----
void matrix_identity(float *m)
{
    memset(m, 0, 16 * sizeof(float));
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

void matrix_multiply(float *out, const float *a, const float *b)
{
    float r[16];
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            r[i * 4 + j] = a[i * 4 + 0] * b[0 * 4 + j] + a[i * 4 + 1] * b[1 * 4 + j] + a[i * 4 + 2] * b[2 * 4 + j] +
                           a[i * 4 + 3] * b[3 * 4 + j];
    memcpy(out, r, sizeof(r));
}

void matrix_translation(float *m, float x, float y)
{
    matrix_identity(m);
    m[12] = x;
    m[13] = y;
}

// ---- device helpers ----
inline D3DDevice *device() { return c_rasterizer::get_device(); }

void set_shaders(long slot) // 0x82198f20 chud_draw_set_shaders
{
    D3DDevice_SetPixelShader(device(), g_rasterizer_shared_shader_cache.pixel_shaders[slot]);
    D3DDevice_SetVertexShader(device(), g_rasterizer_shared_shader_cache.vertex_shaders[slot]);
}

void set_pixel_constant(unsigned int reg, const float *value) { D3DDevice_SetPixelShaderConstantF(device(), reg, value, 1); }
void set_vertex_constant(unsigned int reg, const float *value) { D3DDevice_SetVertexShaderConstantF(device(), reg, value, 1); }

// 0x821ba878: PS c0 = the ARGB color, linear (2.2), its alpha scaled by the node alpha and 1/32.
void set_color(unsigned int argb)
{
    const float k_inverse_255 = 0.003921568859368563f;
    float color[4];
    for (int i = 0; i < 3; i++) {
        float channel = (float)((argb >> (16 - 8 * i)) & 0xff) * k_inverse_255;
        if (channel > 1.0f)
            channel = 1.0f;
        else if (!(channel >= 0.0f))
            channel = 0.0f;
        color[i] = (float)pow((double)channel, 2.200000047683716);
    }
    color[3] = (float)(argb >> 24) * k_inverse_255 * g_odst.alpha * 0.03125f;
    set_pixel_constant(0, color);
}

// 0x821ba980: VS c0..c3 = world * projection.
void set_world(const float *world)
{
    float m[16];
    matrix_multiply(m, world, g_odst.projection);
    D3DDevice_SetVertexShaderConstantF(device(), 0, m, 4);
}

void draw_up(D3DPRIMITIVETYPE type, const s_vertex *vertices, unsigned int count)
{
    if (count != 0)
        D3DDevice_DrawVerticesUP(device(), type, count, vertices, sizeof(s_vertex));
}

// 0x821b94d0: a textured fan quad (x, y, w, h) with (u, v, du, dv).
void draw_quad(float x, float y, float w, float h, float u, float v, float du, float dv)
{
    s_vertex q[4] = {
        { x, y, u, v }, { x + w, y, u + du, v }, { x + w, y + h, u + du, v + dv }, { x, y + h, u, v + dv },
    };
    draw_up(D3DPT_TRIANGLEFAN, q, 4);
}

// A full-screen quad that samples a surface resolved from the render target: the authored screen's texture
// coordinates mapped onto where it lies in the target (retail's 4:3 path adjusts them the same way).
void draw_screen_quad(float x, float y, float w, float h, float du)
{
    const float u0 = g_odst.content_x0 / g_odst.target_width;
    const float uw = k_virtual_width * g_odst.content_scale / g_odst.target_width;
    draw_quad(x, y, w, h, u0, 0.0f, du * uw, 1.0f);
}

// 0x821b9670 / 0x821b8ba8: the stroke z layering. Each stroke draws at the next z, z-greater with writes, so its
// overlapping segment and join quads blend once per pixel.
void begin_stroke_depth()
{
    D3DDevice_SetRenderState_ZEnable(device(), 1);
    D3DDevice_SetRenderState_ZWriteEnable(device(), 1);
    D3DDevice_SetRenderState_ZFunc(device(), D3DCMP_GREATER);
    g_odst.z_depth++;
    g_odst.z_value += 0.001f;
    const float z[4] = { g_odst.z_value, 0.0f, 0.0f, 0.0f };
    set_vertex_constant(5, z);
}

void end_stroke_depth()
{
    g_odst.z_depth--;
    D3DDevice_SetRenderState_ZEnable(device(), 0);
    D3DDevice_SetRenderState_ZWriteEnable(device(), 0);
    D3DDevice_SetRenderState_ZFunc(device(), D3DCMP_ALWAYS);
}

// ---- strokes (0x821b7408 begin, 0x821b74d0 add, 0x821b7610 end, 0x821b8c08 segment, 0x821b8fe0 join) ----
struct s_stroke {
    const float *matrix;
    float points[0x800][2];
    long count;
    float width;
    float feather;
};
s_stroke g_stroke;

inline bool small_finite(float value, float limit)
{
    // the retail test: not inf/nan, and |value| < limit
    return (float_bits(value) & 0x7f800000u) != 0x7f800000u && fabsf(value) < limit;
}

void stroke_begin(s_stroke *stroke, unsigned int color, const float *matrix, float width)
{
    stroke->matrix = matrix;
    stroke->count = 0;
    stroke->feather = 0.8999999761581421f;
    const float scale_x = sqrtf(matrix[0] * matrix[0] + matrix[4] * matrix[4]);
    const float scale_y = sqrtf(matrix[1] * matrix[1] + matrix[5] * matrix[5]);
    float w = (scale_x + scale_y) * 0.5f * width;
    stroke->width = w;
    if (w < 1.0f) {
        stroke->width = 1.0f;
        const unsigned int alpha = (unsigned int)(long long)((float)(color >> 24) * w);
        color = (color & 0x00ffffffu) | ((alpha & 0xff) << 24);
    }
    set_color(color);
}

void stroke_add(s_stroke *stroke, float x, float y)
{
    const float *m = stroke->matrix;
    const float px = m[4] * y + m[0] * x + m[12];
    const float py = m[1] * x + m[5] * y + m[13];
    long count = stroke->count;
    if (count == 0x800)
        return;
    if (count > 0) {
        if (fabsf(stroke->points[count - 1][0] - px) < 1.0f && fabsf(stroke->points[count - 1][1] - py) < 1.0f)
            return;
    }
    if (count >= 2) {
        const float ax = stroke->points[count - 2][0], ay = stroke->points[count - 2][1];
        const float bx = stroke->points[count - 1][0], by = stroke->points[count - 1][1];
        const float dx1 = px - bx, dy1 = py - by, dx0 = bx - ax, dy0 = by - ay;
        const float cross = dy1 * dx0 - dx1 * dy0;
        const float sine_squared = (cross * cross) / ((dx1 * dx1 + dy1 * dy1) * (dx0 * dx0 + dy0 * dy0));
        if (sine_squared < 0.009999999776482582f) {
            // collinear: the new point replaces the last
            stroke->points[count - 1][0] = px;
            stroke->points[count - 1][1] = py;
            return;
        }
    }
    stroke->points[count][0] = px;
    stroke->points[count][1] = py;
    stroke->count = count + 1;
}

void draw_segment(const float *p0, const float *p1, float width, float feather)
{
    const float x0 = p0[0], y0 = p0[1], x1 = p1[0], y1 = p1[1];
    const float dx = x1 - x0, dy = y1 - y0;
    if (small_finite(dx, 0.001f) && small_finite(dy, 0.001f))
        return;
    float w = width - 1.0f;
    if (!(w >= 0.10000000149011612f))
        w = 0.10000000149011612f;
    if (!(feather < w * 20.0f))
        feather = w * 20.0f;
    const float half = w * 0.5f;
    const float min_x = x0 < x1 ? x0 : x1, max_x = x0 > x1 ? x0 : x1;
    const float min_y = y0 < y1 ? y0 : y1, max_y = y0 > y1 ? y0 : y1;
    if (k_cull[0] > half + max_x || k_cull[1] < min_x - half || k_cull[2] > max_y + half || k_cull[3] < min_y - half)
        return;
    const float length = sqrtf(dx * dx + dy * dy);
    const float k = 2.0f / ((feather * 2.0f + w) * length);
    const float inverse = 1.0f / length;
    const float cross = y1 * x0 - y0 * x1;
    const float e0[4] = { (y0 - y1) * k, dx * k, cross * k + 1.0f, 1.0f };
    const float d0[4] = { dx * inverse, dy * inverse, ((x0 * x0 + y0 * y0) - x0 * x1 - y0 * y1) * inverse + 0.05000000074505806f, 1.0f };
    const float e1[4] = { (y1 - y0) * k, (x0 - x1) * k, (y0 * x1 - y1 * x0) * k + 1.0f, 1.0f };
    const float d1[4] = { (x0 - x1) * inverse, (y0 - y1) * inverse,
        ((x1 * x1 + y1 * y1) - x0 * x1 - y0 * y1) * inverse + 0.05000000074505806f, 1.0f };
    const float params[4] = { w, feather, half + feather, feather / (half + feather) };
    set_pixel_constant(1, e0);
    set_pixel_constant(2, d0);
    set_pixel_constant(3, e1);
    set_pixel_constant(4, d1);
    set_pixel_constant(5, params);
    const float pad = w * 2.0f;
    const float qx = min_x - pad - feather, qy = min_y - pad - feather;
    const float rect[4] = { qx, qy, max_x + pad + feather - qx, max_y + pad + feather - qy };
    set_vertex_constant(4, rect);
    D3DDevice_DrawVertices(device(), D3DPT_TRIANGLESTRIP, 0, 4);
}

void draw_join(const float *a, const float *b, const float *c, float width, float feather)
{
    const float ax = a[0], ay = a[1], bx = b[0], by = b[1], cx = c[0], cy = c[1];
    const float d1x = bx - ax, d1y = by - ay, d2x = cx - bx, d2y = cy - by;
    if (small_finite(d1x, 0.001f) && small_finite(d1y, 0.001f))
        return;
    if (small_finite(d2x, 0.001f) && small_finite(d2y, 0.001f))
        return;
    float w = width - 1.0f;
    if (!(w >= 0.10000000149011612f))
        w = 0.10000000149011612f;
    if (!(feather < w * 20.0f))
        feather = w * 20.0f;
    if (k_cull[0] > bx + w || k_cull[1] < bx - w || k_cull[2] > by + w || k_cull[3] < by - w)
        return;
    const float l1 = sqrtf(d1x * d1x + d1y * d1y), l2 = sqrtf(d2x * d2x + d2y * d2y);
    const float sine = (d2y * d1x - d2x * d1y) / (l1 * l2);
    if (fabsf(sine) < 0.009999999776482582f)
        return;
    const float i1 = 1.0f / l1, i2 = 1.0f / l2;
    const float span = feather * 2.0f + w;
    const float k1 = 2.0f / (span * l1), k2 = 2.0f / (span * l2);
    const float b2 = by * by + bx * bx;
    const float along1 = 0.05000000074505806f - (b2 - ax * bx - by * ay) * i1;
    const float along2 = 0.05000000074505806f - (b2 - cx * bx - cy * by) * i2;
    float e0[4], e1[4];
    if (sine > 0.0f) {
        e0[0] = (ay - by) * k1; e0[1] = d1x * k1; e0[2] = (by * ax - ay * bx) * k1 + 1.0f; e0[3] = 1.0f;
        e1[0] = (by - cy) * k2; e1[1] = d2x * k2; e1[2] = (cy * bx - by * cx) * k2 + 1.0f; e1[3] = 1.0f;
    } else {
        e0[0] = (by - ay) * k1; e0[1] = (ax - bx) * k1; e0[2] = (ay * bx - by * ax) * k1 + 1.0f; e0[3] = 1.0f;
        e1[0] = (cy - by) * k2; e1[1] = (bx - cx) * k2; e1[2] = (by * cx - cy * bx) * k2 + 1.0f; e1[3] = 1.0f;
    }
    const float half = w * 0.5f + feather;
    const float d0[4] = { (bx - ax) * i1, (by - ay) * i1, along1, 1.0f };
    const float d1[4] = { -(d2x * i2), (by - cy) * i2, along2, 1.0f };
    const float params[4] = { w, feather, half, feather / half };
    set_pixel_constant(1, e0);
    set_pixel_constant(2, d0);
    set_pixel_constant(3, e1);
    set_pixel_constant(4, d1);
    set_pixel_constant(5, params);
    const float pad = w * 2.0f;
    const float qx = bx - pad - feather, qy = by - pad - feather;
    const float rect[4] = { qx, qy, pad + bx + feather - qx, by + pad + feather - qy };
    set_vertex_constant(4, rect);
    D3DDevice_DrawVertices(device(), D3DPT_TRIANGLESTRIP, 0, 4);
}

void stroke_end(s_stroke *stroke, bool closed)
{
    if (closed) {
        while (stroke->count > 1 && fabsf(stroke->points[stroke->count - 1][0] - stroke->points[0][0]) < 1.0f &&
               fabsf(stroke->points[stroke->count - 1][1] - stroke->points[0][1]) < 1.0f)
            stroke->count--;
    }
    D3DDevice_SetPixelShader(device(), g_rasterizer_shared_shader_cache.pixel_shaders[3]);
    D3DDevice_SetVertexShader(device(), g_rasterizer_shared_shader_cache.vertex_shaders[3]);
    D3DDevice_SetStreamSource_Inline(device(), 0, g_odst.quad_buffer, 0, sizeof(s_vertex));
    const long count = stroke->count;
    for (long i = 0; i < count - 1; i++) {
        draw_segment(stroke->points[i], stroke->points[i + 1], stroke->width, stroke->feather);
        if (i != 0)
            draw_join(stroke->points[i - 1], stroke->points[i], stroke->points[i + 1], stroke->width, stroke->feather);
    }
    if (closed && count > 1) {
        draw_segment(stroke->points[count - 1], stroke->points[0], stroke->width, stroke->feather);
        if (count > 2) {
            draw_join(stroke->points[count - 2], stroke->points[count - 1], stroke->points[0], stroke->width, stroke->feather);
            draw_join(stroke->points[count - 1], stroke->points[0], stroke->points[1], stroke->width, stroke->feather);
        }
    }
    D3DDevice_SetStreamSource_Inline(device(), 0, NULL, 0, 0);
}

// ---- fills: fan (0x821bc4c0) and anti-aliased fringe strip (0x821bc800 / 0x821b72e8) ----
const long k_maximum_fill_vertices = 8192;
s_vertex g_fill_vertices[k_maximum_fill_vertices];

struct s_fan { long count; s_vertex *vertices; long capacity; };
struct s_fringe { float center_x, center_y; long count; s_vertex *vertices; long capacity; };

void fan_add(s_fan *fan, float x, float y)
{
    if (fan->count >= fan->capacity)
        return;
    s_vertex *v = &fan->vertices[fan->count++];
    v->x = x;
    v->y = y;
    v->u = 1.0f;
    v->v = 0.0f;
}

void fringe_add(s_fringe *fringe, float x, float y)
{
    if (fringe->count + 2 > fringe->capacity)
        return;
    s_vertex *v = &fringe->vertices[fringe->count++];
    v->x = x;
    v->y = y;
    v->u = 1.0f;
    v->v = 0.0f;
    const float dx = x - fringe->center_x, dy = y - fringe->center_y;
    const float length = sqrtf(dx * dx + dy * dy);
    float nx = 0.0f, ny = 0.0f;
    if (!small_finite(length, 0.001f)) {
        nx = 1.0f / length * dx;
        ny = 1.0f / length * dy;
    }
    v = &fringe->vertices[fringe->count++];
    v->x = nx * 0.8999999761581421f + x;
    v->y = ny * 0.8999999761581421f + y;
    v->u = 0.0f;
    v->v = 0.0f;
}

void fringe_close(s_fringe *fringe)
{
    if (fringe->count >= 2 && fringe->count + 2 <= fringe->capacity) {
        fringe->vertices[fringe->count] = fringe->vertices[0];
        fringe->vertices[fringe->count + 1] = fringe->vertices[1];
        fringe->count += 2;
    }
}

// 0x821b7f08: the subdivisions of a cubic from its chord, 2..10.
long curve_steps(const float *from, const float *to)
{
    const float dx = to[0] - from[0], dy = to[1] - from[1];
    const float extent = fabsf(dx) > fabsf(dy) ? fabsf(dx) : fabsf(dy);
    long steps = (long)extent;
    if (steps >= 10)
        return 10;
    return steps < 2 ? 2 : steps;
}

void cubic_point(const float *p0, const float *p1, const float *p2, const float *p3, float t, float *out)
{
    const float s = 1.0f - t;
    const float b0 = s * s * s, b1 = s * s * t * 3.0f, b2 = s * t * t * 3.0f, b3 = t * t * t;
    out[0] = p0[0] * b0 + p3[0] * b3 + p1[0] * b1 + p2[0] * b2;
    out[1] = p0[1] * b0 + p3[1] * b3 + p1[1] * b1 + p2[1] * b2;
}

// The path walker shared by the fan (0x821bc4c0), the fringe (0x821bc800) and the stroke (0x821bcb08): a path is
// [u8 type][be16 size][be16 segments][half x, y start][u8 closed] then segments [u8 kind][be16 size]...:
// 5 line to (x @3, y @5), 6 polyline (count @3, points @5), 7 cubic (@3 @7 @b), 8 cubics (count @3 in points).
enum e_path_sink { _sink_fan, _sink_fringe, _sink_stroke };
struct s_path_sink { e_path_sink kind; s_fan *fan; s_fringe *fringe; s_stroke *stroke; };

void sink_point(const s_path_sink *sink, float x, float y)
{
    switch (sink->kind) {
    case _sink_fan: fan_add(sink->fan, x, y); break;
    case _sink_fringe: fringe_add(sink->fringe, x, y); break;
    case _sink_stroke: stroke_add(sink->stroke, x, y); break;
    }
}

void sink_cubic(const s_path_sink *sink, const float *p0, const float *p1, const float *p2, const float *p3)
{
    const long steps = curve_steps(p0, p3);
    for (long i = 0; i < steps; i++) {
        float point[2];
        cubic_point(p0, p1, p2, p3, (float)i / (float)(steps - 1), point);
        sink_point(sink, point[0], point[1]);
    }
}

void walk_path(const byte *path, const s_path_sink *sink)
{
    float current[2] = { half_at(path, 5), half_at(path, 7) };
    sink_point(sink, current[0], current[1]);
    const unsigned int segment_count = be16(path + 3);
    const byte *segment = path + 0xa;
    for (unsigned int s = 0; s < segment_count; s++) {
        switch (segment[0]) {
        case 5:
            current[0] = half_at(segment, 3);
            current[1] = half_at(segment, 5);
            sink_point(sink, current[0], current[1]);
            break;
        case 6: {
            const unsigned int count = be16(segment + 3);
            for (unsigned int i = 0; i < count; i++) {
                current[0] = half_at(segment, 5 + 4 * i);
                current[1] = half_at(segment, 7 + 4 * i);
                sink_point(sink, current[0], current[1]);
            }
            break;
        }
        case 7: {
            const float p1[2] = { half_at(segment, 3), half_at(segment, 5) };
            const float p2[2] = { half_at(segment, 7), half_at(segment, 9) };
            const float p3[2] = { half_at(segment, 0xb), half_at(segment, 0xd) };
            sink_cubic(sink, current, p1, p2, p3);
            current[0] = p3[0];
            current[1] = p3[1];
            break;
        }
        case 8: {
            const unsigned int count = be16(segment + 3);
            const byte *point = segment + 5;
            for (unsigned int i = 0; i < count; i += 3, point += 0xc) {
                const float p1[2] = { half_at(point, 0), half_at(point, 2) };
                const float p2[2] = { half_at(point, 4), half_at(point, 6) };
                const float p3[2] = { half_at(point, 8), half_at(point, 0xa) };
                sink_cubic(sink, current, p1, p2, p3);
                current[0] = p3[0];
                current[1] = p3[1];
            }
            break;
        }
        }
        segment += be16(segment + 1);
    }
}

// 0x821b7f68: the fan's vertex count (as retail counts it, the start point and every curve sample).
long path_vertex_count(const byte *path)
{
    long count = 1;
    float current[2] = { half_at(path, 5), half_at(path, 7) };
    const unsigned int segment_count = be16(path + 3);
    const byte *segment = path + 0xa;
    for (unsigned int s = 0; s < segment_count; s++) {
        switch (segment[0]) {
        case 5:
            current[0] = half_at(segment, 3);
            current[1] = half_at(segment, 5);
            count++;
            break;
        case 6: {
            const unsigned int n = be16(segment + 3);
            const byte *last = segment + 4 * n + 1;
            current[0] = half_at(last, 0);
            current[1] = half_at(last, 2);
            count += n;
            break;
        }
        case 7: {
            const float to[2] = { half_at(segment, 0xb), half_at(segment, 0xd) };
            count += curve_steps(current, to);
            current[0] = to[0];
            current[1] = to[1];
            break;
        }
        case 8: {
            const unsigned int n = be16(segment + 3);
            const byte *point = segment + 0xd;
            for (unsigned int i = 0; n != 0 && i < (n - 1) / 3 + 1; i++, point += 0xc) {
                const float to[2] = { half_at(point, 0), half_at(point, 2) };
                count += curve_steps(current, to);
                current[0] = to[0];
                current[1] = to[1];
            }
            break;
        }
        }
        segment += be16(segment + 1);
    }
    return count;
}

// 0x821bd960 / 0x821bda58 / 0x821bdb10: an elliptic arc, steps points from `from` (the end excluded).
void sink_arc(const s_path_sink *sink, float cx, float cy, float rx, float ry, float from, float to, long steps)
{
    const float step = (to - from) / (float)steps;
    float angle = from;
    for (long i = 0; i < steps; i++, angle += step) {
        const float s = (float)sin((double)angle), c = (float)cos((double)angle);
        sink_point(sink, c * rx + cx, s * ry + cy);
    }
}

// 0x821bcdb0 / 0x821bcfb8 / 0x821bd160: a rounded rectangle (w, h) with corner radii (rx, ry).
void walk_rounded_rectangle(const s_path_sink *sink, float w, float h, float rx, float ry, long steps)
{
    const float k_pi = 3.1415927410125732f, k_three_halves_pi = 4.71238899230957f, k_two_pi = 6.2831854820251465f,
                k_half_pi = 1.5707963705062866f;
    sink_point(sink, 0.0f, ry);
    sink_arc(sink, rx, ry, rx, ry, k_pi, k_three_halves_pi, steps);
    sink_point(sink, w - rx, 0.0f);
    sink_arc(sink, w - rx, ry, rx, ry, k_three_halves_pi, k_two_pi, steps);
    sink_point(sink, w, h - ry);
    sink_arc(sink, w - rx, h - ry, rx, ry, 0.0f, k_half_pi, steps);
    sink_point(sink, rx, h);
    sink_arc(sink, rx, h - ry, rx, ry, k_half_pi, k_pi, steps);
}

const float k_identity[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };

// 0x821b98d0: a path-shape instance (node type 1): fill (color @0x2a) then stroke (color @0x26, width @0x24).
void draw_shape_instance(const byte *node, const float *world)
{
    const byte *shape = link_at(node, 0x2f);
    if (shape == NULL)
        return;
    const unsigned int path_count = be16(shape + 3);
    if (be32(node + 0x2a) & 0xff000000u) {
        set_shaders(4);
        set_color(be32(node + 0x2a));
        const byte *path = shape + 0xd;
        for (unsigned int p = 0; p < path_count; p++, path += be16(path + 1)) {
            const long count = path_vertex_count(path);
            if (count <= 2)
                continue;
            s_fan fan = { 0, g_fill_vertices, k_maximum_fill_vertices };
            s_path_sink sink = { _sink_fan, &fan, NULL, NULL };
            walk_path(path, &sink);
            draw_up(D3DPT_TRIANGLEFAN, fan.vertices, (unsigned int)fan.count);
            s_fringe fringe = { half_at(shape, 9) * 0.5f + half_at(shape, 5), half_at(shape, 0xb) * 0.5f + half_at(shape, 7),
                0, g_fill_vertices, k_maximum_fill_vertices };
            sink.kind = _sink_fringe;
            sink.fringe = &fringe;
            walk_path(path, &sink);
            fringe_close(&fringe);
            draw_up(D3DPT_TRIANGLESTRIP, fringe.vertices, (unsigned int)fringe.count);
        }
    }
    if (be32(node + 0x26) & 0xff000000u) {
        set_world(k_identity);
        begin_stroke_depth();
        const byte *path = shape + 0xd;
        for (unsigned int p = 0; p < path_count; p++, path += be16(path + 1)) {
            stroke_begin(&g_stroke, be32(node + 0x26), world, half_at(node, 0x24));
            s_path_sink sink = { _sink_stroke, NULL, NULL, &g_stroke };
            walk_path(path, &sink);
            stroke_end(&g_stroke, path[9] != 0);
        }
        end_stroke_depth();
    }
}

// 0x821b9b10: a rounded rectangle (node type 2): radii @0x2f / @0x31, steps per corner from a 0.5 pixel chord error.
void draw_rounded_rectangle(const byte *node, const float *world)
{
    const float rx = half_at(node, 0x2f), ry = half_at(node, 0x31);
    const float radius = (fabsf(rx) + fabsf(ry)) * 0.5f;
    const float angle = (float)acos((double)((radius - 0.5f) / radius));
    // fctidz of a NaN or infinite count (a radius under half a pixel) leaves 0 in the low word: no corner steps
    const float turns = -6.2831854820251465f / angle;
    const long full = (float_bits(turns) & 0x7f800000u) == 0x7f800000u ? 0 : (long)(long long)turns;
    const long steps = (long)((unsigned long)(3 - full) >> 2);
    const long corner_vertices = (steps + 1) * 4;
    const float w = half_at(node, 7), h = half_at(node, 9);
    if (be32(node + 0x2a) & 0xff000000u) {
        set_color(be32(node + 0x2a));
        set_shaders(4);
        s_fan fan = { 0, g_fill_vertices, corner_vertices < k_maximum_fill_vertices ? corner_vertices : k_maximum_fill_vertices };
        s_path_sink sink = { _sink_fan, &fan, NULL, NULL };
        walk_rounded_rectangle(&sink, w, h, rx, ry, steps);
        draw_up(D3DPT_TRIANGLEFAN, fan.vertices, (unsigned int)fan.count);
        // Retail centers the fringe on the raw half bits of the size (u16 converted as an integer, then halved), so
        // the fringe of a rounded rectangle leans toward the top left; kept.
        s_fringe fringe = { (float)be16(node + 7) * 0.5f, (float)be16(node + 9) * 0.5f, 0, g_fill_vertices,
            k_maximum_fill_vertices };
        sink.kind = _sink_fringe;
        sink.fringe = &fringe;
        walk_rounded_rectangle(&sink, w, h, rx, ry, steps);
        fringe_close(&fringe);
        draw_up(D3DPT_TRIANGLESTRIP, fringe.vertices, (unsigned int)fringe.count);
    }
    if (be32(node + 0x26) & 0xff000000u) {
        set_world(k_identity);
        set_shaders(3);
        begin_stroke_depth();
        stroke_begin(&g_stroke, be32(node + 0x26), world, half_at(node, 0x24));
        s_path_sink sink = { _sink_stroke, NULL, NULL, &g_stroke };
        walk_rounded_rectangle(&sink, w, h, rx, ry, steps);
        stroke_end(&g_stroke, true);
        end_stroke_depth();
    }
}

// ---- text (0x821babf0 font pick, 0x821b9718 glyph, 0x821b9d90 draw) ----
const byte *font_for_size(float size)
{
    if (g_odst.font_count == 0)
        return NULL;
    long best = 0;
    float best_error = fabsf(half_at(movie(g_odst.fonts[0]), 3) - size);
    for (long i = 1; i < g_odst.font_count; i++) {
        const float error = fabsf(half_at(movie(g_odst.fonts[i]), 3) - size);
        if (error < best_error) {
            best_error = error;
            best = i;
        }
    }
    return movie(g_odst.fonts[best]);
}

struct s_glyph { float u, v, du, dv, advance; };

void font_glyph(const byte *font, byte character, s_glyph *glyph)
{
    glyph->dv = 1.0f;
    glyph->u = glyph->v = glyph->du = glyph->advance = 0.0f;
    const unsigned int count = be16(font + 5);
    const byte *table = font + 0x17;
    for (unsigned int i = 0; i < count; i++) {
        const byte *entry = table + 5 * i;
        if ((signed char)entry[0] == (signed char)character) {
            const float width = (float)(long)be16(font + 0xb);
            glyph->u = half_at(entry, 1) / width;
            glyph->advance = half_at(entry, 3);
            glyph->du = glyph->advance / width;
            return;
        }
    }
}

D3DTexture *texture_for_chunk(unsigned int chunk)
{
    for (long i = 0; i < g_odst.texture_count; i++)
        if (g_odst.textures[i].chunk == chunk)
            return g_odst.textures[i].texture;
    return NULL;
}

void draw_text(float x, float size, const byte *text, long length)
{
    if (length == 0)
        return;
    const byte *font = font_for_size(size);
    if (font == NULL)
        return;
    D3DDevice_SetSamplerState_MagFilter(device(), 0, D3DTEXF_LINEAR);
    D3DDevice_SetSamplerState_MinFilter(device(), 0, D3DTEXF_LINEAR);
    D3DDevice_SetTexture(device(), 0, (D3DBaseTexture *)texture_for_chunk(offset_of(font)), 0x80000000u);
    set_shaders(5);
    const float scale = size / half_at(font, 3);
    const float height = (float)(long)be16(font + 0xd) * scale;
    static s_vertex quads[4 * 256];
    long n = 0;
    for (long i = 0; i < length && i < 256; i++) {
        s_glyph g;
        font_glyph(font, text[i], &g);
        const float advance = g.advance * scale;
        s_vertex *q = &quads[n];
        q[0].x = x; q[0].y = 0.0f; q[0].u = g.u; q[0].v = g.v;
        q[1].x = advance + x; q[1].y = 0.0f; q[1].u = g.u + g.du; q[1].v = g.v;
        q[2].x = advance + x; q[2].y = height; q[2].u = g.u + g.du; q[2].v = g.v + g.dv;
        q[3].x = x; q[3].y = height; q[3].u = g.u; q[3].v = g.v + g.dv;
        x += advance;
        n += 4;
    }
    draw_up(D3DPT_QUADLIST, quads, (unsigned int)n);
    D3DDevice_SetTexture(device(), 0, NULL, 0x80000000u);
}

// 0x821b9f48: a bitmap instance (node type 0x17): bitmap @0x2f, color @0x33, placement halves @0x37..@0x3d.
void draw_bitmap(const byte *node)
{
    set_shaders(5);
    set_color(be32(node + 0x33));
    const byte *bitmap = link_at(node, 0x2f);
    D3DDevice_SetTexture(device(), 0, bitmap ? (D3DBaseTexture *)texture_for_chunk(offset_of(bitmap)) : NULL,
        0x80000000u);
    c_rasterizer::set_sampler_address_mode(0, c_rasterizer::_sampler_address_wrap, c_rasterizer::_sampler_address_wrap,
        c_rasterizer::_sampler_address_wrap);
    const float scale_u = half_at(node, 0x3b), scale_v = half_at(node, 0x3d);
    const float inverse_u = 1.0f / scale_u, inverse_v = 1.0f / scale_v;
    const float offset_u = half_at(node, 0x37) / scale_u, offset_v = half_at(node, 0x39) / scale_v;
    const float u0 = inverse_u * -0.5f + 0.5f - offset_u, u1 = inverse_u * 0.5f + 0.5f - offset_u;
    const float v0 = inverse_v * -0.5f + 0.5f - offset_v, v1 = inverse_v * 0.5f + 0.5f - offset_v;
    draw_quad(0.0f, 0.0f, half_at(node, 7), half_at(node, 9), u0, v0, u1 - u0, v1 - v0);
    D3DDevice_SetTexture(device(), 0, NULL, 0x80000000u);
    c_rasterizer::set_sampler_address_mode(0, c_rasterizer::_sampler_address_border, c_rasterizer::_sampler_address_border,
        c_rasterizer::_sampler_address_border);
}

// ---- node transforms (0x821b84e0, 0x821b8158, 0x821bdd38) ----
void node_local_matrix(float *out, const byte *node)
{
    const float sx = half_at(node, 0x13), sy = half_at(node, 0x15), rotation = half_at(node, 0x1f);
    const float tx = float_at(node, 0x17), ty = float_at(node, 0x1b);
    if (sx != 1.0f || sy != 1.0f || rotation != 0.0f || tx != 0.0f || ty != 0.0f) {
        const float w = half_at(node, 7), h = half_at(node, 9);
        float m[16];
        matrix_translation(out, w * -0.5f, h * -0.5f);
        if (sx != 1.0f || sy != 1.0f) {
            matrix_identity(m);
            m[0] = sx;
            m[5] = sy;
            matrix_multiply(out, out, m);
        }
        if (rotation != 0.0f) {
            const float radians = rotation * 0.01745329238474369f;
            const float s = (float)sin((double)radians), c = (float)cos((double)radians);
            matrix_identity(m);
            m[0] = c; m[1] = s; m[4] = -s; m[5] = c;
            matrix_multiply(out, out, m);
        }
        if (tx != 0.0f || ty != 0.0f) {
            matrix_translation(m, tx, ty);
            matrix_multiply(out, out, m);
        }
        matrix_translation(m, w * 0.5f, h * 0.5f);
        matrix_multiply(out, out, m);
    } else {
        matrix_identity(out);
    }
    if (node[0] == 1) {
        const byte *shape = link_at(node, 0x2f);
        if (shape == NULL)
            return;
        const float pad = half_at(node, 0x24), w = half_at(node, 7), h = half_at(node, 9);
        const float x0 = half_at(shape, 5), y0 = half_at(shape, 7), sw = half_at(shape, 9), sh = half_at(shape, 0xb);
        const byte mode = node[0x2e];
        float fit_x = 1.0f, fit_y = 1.0f, shift_x = 0.0f, shift_y = 0.0f;
        if (mode != 0 && sw != 0.0f && sh != 0.0f) {
            float aw = w - pad, ah = h - pad;
            if (!(aw > 0.0f))
                aw = 0.0f;
            if (!(ah > 0.0f))
                ah = 0.0f;
            shift_x = pad * 0.5f - x0;
            shift_y = pad * 0.5f - y0;
            bool degenerate = false;
            if (sw > aw * 0.001f)
                fit_x = aw / sw;
            else
                degenerate = true;
            if (sh > ah * 0.001f)
                fit_y = ah / sh;
            else
                degenerate = true;
            if (mode == 1 || degenerate) {
                if (fit_x > fit_y) fit_y = fit_x; else fit_x = fit_y;
            } else {
                if (fit_y > fit_x) fit_y = fit_x; else fit_x = fit_y;
            }
        }
        float fit[16];
        matrix_identity(fit);
        fit[0] = fit_x;
        fit[5] = fit_y;
        fit[12] = -x0 * fit_x + x0 + shift_x;
        fit[13] = -y0 * fit_y + y0 + shift_y;
        matrix_multiply(out, fit, out);
    }
}

// 0x821b7df8 / 0x821b97f0: a mask node's stencil push and pop.
void stencil_push(float w, float h)
{
    D3DDevice_SetRenderState_StencilPass(device(), D3DSTENCILOP_INCR);
    D3DDevice_SetRenderState_StencilEnable(device(), 1);
    D3DDevice_SetRenderState_StencilMask(device(), 0xff);
    D3DDevice_SetRenderState_StencilWriteMask(device(), 0xff);
    D3DDevice_SetRenderState_ColorWriteEnable(device(), 0);
    set_shaders(4);
    draw_quad(0.0f, 0.0f, w, h, 0.0f, 0.0f, 1.0f, 1.0f);
    D3DDevice_SetRenderState_StencilRef(device(), (DWORD)++g_odst.stencil_depth);
    D3DDevice_SetRenderState_ColorWriteEnable(device(), 0xf);
    D3DDevice_SetRenderState_StencilPass(device(), D3DSTENCILOP_KEEP);
    D3DDevice_SetRenderState_StencilFunc(device(), D3DCMP_EQUAL);
}

void stencil_pop(float w, float h)
{
    D3DDevice_SetRenderState_StencilPass(device(), D3DSTENCILOP_DECR);
    D3DDevice_SetRenderState_ColorWriteEnable(device(), 0);
    set_shaders(4);
    draw_quad(0.0f, 0.0f, w, h, 0.0f, 0.0f, 1.0f, 1.0f);
    g_odst.stencil_depth--;
    D3DDevice_SetRenderState_ColorWriteEnable(device(), 0xf);
    D3DDevice_SetRenderState_StencilRef(device(), (DWORD)g_odst.stencil_depth);
    D3DDevice_SetRenderState_StencilEnable(device(), 0);
}

bool node_is(const byte *node, const unsigned int *offsets, long count)
{
    const unsigned int offset = offset_of(node);
    for (long i = 0; i < count; i++)
        if (offsets[i] == offset)
            return true;
    return false;
}

void set_blend_alpha()
{
    if (c_rasterizer::get_current_alpha_blend_mode() != c_rasterizer::_alpha_blend_alpha_blend) {
        c_rasterizer::set_current_alpha_blend_mode(c_rasterizer::_alpha_blend_alpha_blend);
        D3DDevice_SetRenderState_AlphaBlendEnable(device(), 1);
        D3DDevice_SetRenderState_BlendOp(device(), D3DBLENDOP_ADD);
        D3DDevice_SetRenderState_SrcBlend(device(), D3DBLEND_SRCALPHA);
        D3DDevice_SetRenderState_DestBlend(device(), D3DBLEND_INVSRCALPHA);
    }
}

void set_scissor_content()
{
    // retail 0x821b9598 scissors its 4:3 crop; here the authored screen's place in the target, when it is narrower
    const float x0 = g_odst.content_x0, x1 = g_odst.content_x0 + k_virtual_width * g_odst.content_scale;
    if (x0 <= 0.0f && x1 >= g_odst.target_width)
        return;
    rectangle2d bounds;
    bounds.x0 = (short)(x0 < 0.0f ? 0.0f : x0);
    bounds.y0 = 0;
    bounds.x1 = (short)(x1 > g_odst.target_width ? g_odst.target_width : x1);
    bounds.y1 = (short)g_odst.target_height;
    c_rasterizer::set_scissor_rect(&bounds);
}

// 0x821ba0a8: a node and its children.
void draw_node(const byte *node, const float *parent, float alpha)
{
    float local[16], placed[16], world[16];
    node_local_matrix(local, node);
    float position[16];
    matrix_translation(position, half_at(node, 3), half_at(node, 5));
    matrix_multiply(placed, local, position);
    matrix_multiply(world, placed, parent);
    set_world(world);

    float node_alpha = half_at(node, 0x21) * alpha;
    if (node_is(node, k_dim_quarter_nodes, 2))
        node_alpha *= 0.25f;
    else if (node_is(node, k_dim_half_nodes, 2))
        node_alpha *= 0.5f;
    else if (node_is(node, k_dim_tenths_nodes, 2))
        node_alpha *= 0.30000001192092896f;

    if (!small_finite(node_alpha, 0.001f)) {
        if (node_alpha != alpha)
            g_odst.alpha = node_alpha;
        const bool mask = node[0x23] != 0;
        if (mask)
            stencil_push(half_at(node, 7), half_at(node, 9));
        const byte type = node[0];
        float corners[4];
        if (type != 1) {
            corners[0] = 0.0f; corners[1] = half_at(node, 7); corners[2] = 0.0f; corners[3] = half_at(node, 9);
        } else {
            const byte *shape = link_at(node, 0x2f);
            if (shape) {
                corners[0] = half_at(shape, 5); corners[1] = half_at(shape, 9) + corners[0];
                corners[2] = half_at(shape, 7); corners[3] = half_at(shape, 0xb) + corners[2];
            } else {
                corners[0] = corners[1] = corners[2] = corners[3] = 0.0f;
            }
        }
        // real_rectangle2d_enclose_points of the untransformed corners, against the authored screen
        const float min_x = corners[0] < corners[1] ? corners[0] : corners[1];
        const float max_x = corners[0] > corners[1] ? corners[0] : corners[1];
        const float min_y = corners[2] < corners[3] ? corners[2] : corners[3];
        const float max_y = corners[2] > corners[3] ? corners[2] : corners[3];
        const bool visible = !(k_cull[0] > max_x) && !(k_cull[1] < min_x) && !(k_cull[2] > max_y) && !(k_cull[3] < min_y);
        if (visible) {
            if (type == 1) {
                draw_shape_instance(node, world);
            } else if (type == 2) {
                draw_rounded_rectangle(node, world);
            } else if (type == 0x14) {
                set_color(be32(node + 0x26));
                unsigned int text_offset = be32(node + 0x2d);
                long length = (long)be16(node + 0x2b);
                const byte *text;
                if (text_offset == 0 || text_offset >= k_movie_size + 64) {
                    length = (long)be16(node + 0x31);
                    text = node + 0x33;
                } else {
                    text = movie(text_offset);
                }
                const float size = half_at(node, 0x24);
                float x = 0.0f;
                const byte justification = node[0x2a];
                if (justification != 0) {
                    const byte *font = font_for_size(size);
                    if (font) {
                        const float scale = size / half_at(font, 3);
                        float width = 0.0f;
                        for (long i = 0; i < length; i++) {
                            s_glyph g;
                            font_glyph(font, text[i], &g);
                            width += g.advance * scale;
                        }
                        x = justification == 1 ? half_at(node, 7) - width : (half_at(node, 7) - width) * 0.5f;
                    }
                }
                draw_text(x, size, text, length);
            } else if (type == 0x17) {
                draw_bitmap(node);
            }
        }
        for (const byte *child = link_at(node, 0xb); child != NULL; child = link_at(child, 0xf))
            draw_node(child, world, node_alpha);
        if (node_alpha != alpha)
            g_odst.alpha = alpha;
        if (mask)
            stencil_pop(half_at(node, 7), half_at(node, 9));
    }

    if (node_is(node, k_blurred_nodes, 3)) {
        // the background layers end blurred: separable passes through ODST surface 21.
        // Retail 0x8205bc40 seeds c0 = (0, 0, 1/3, 1/3) for the 3-tap box blur. At custom
        // resolutions taller than 640p, repeat passes with stride <= sqrt(2) px to match
        // retail 640p blur variance cleanly without triple-ghosting thin vector lines.
        if (c_rasterizer::get_current_alpha_blend_mode() != c_rasterizer::_alpha_blend_opaque) {
            c_rasterizer::set_current_alpha_blend_mode(c_rasterizer::_alpha_blend_opaque);
            D3DDevice_SetRenderState_AlphaBlendEnable(device(), 0);
        }
        // Halo 3's get_surface_height() returns description.width; get_surface_width() returns description.height.
        const float blur_w = (float)c_rasterizer::get_surface_height(k_surface_blur);
        const float blur_h = (float)c_rasterizer::get_surface_width(k_surface_blur);
        const float scale = blur_h > 640.0f ? blur_h / 640.0f : 1.0f;
        long reps = scale > 1.0f ? (long)ceilf(scale * scale * 0.5f) : 1;
        if (reps < 1) reps = 1;
        if (reps > 8) reps = 8;
        const float step = scale > 1.0f ? scale / sqrtf((float)reps) : 1.0f;
        const float weight = 1.0f / 3.0f;
        for (long r = 0; r < reps; r++) {
            for (long pass = 0; pass < 2; pass++) {
                c_rasterizer::resolve_surface(k_surface_blur, 0, NULL, 0, 0);
                c_rasterizer::set_render_target(0, c_rasterizer::_surface_display);
                set_scissor_content();
                set_shaders(7);
                c_rasterizer::set_aliased_surface_as_texture(0, k_surface_blur);
                float offsets[4] = { 0.0f, 0.0f, weight, weight };
                if (pass == 0)
                    offsets[0] = step / blur_w;
                else
                    offsets[1] = step / blur_h;
                set_pixel_constant(0, offsets);
                const float half_pixel = -0.5f / g_odst.content_scale;
                draw_screen_quad(half_pixel, half_pixel, k_virtual_width, k_virtual_height, 1.0f);
            }
        }
        if (c_rasterizer::get_current_alpha_blend_mode() != c_rasterizer::_alpha_blend_alpha_blend) {
            c_rasterizer::set_current_alpha_blend_mode(c_rasterizer::_alpha_blend_alpha_blend);
            rasterizer_set_device_alpha_blend_mode(device(), c_rasterizer::_alpha_blend_alpha_blend);
        }
    }
}

// ---- animation (0x821bb1a0 start, 0x821bb250 stop, 0x821bb300 time, 0x821bb360 finished, 0x821bb3c0 advance) ----
float property_get(const byte *node, byte property) // 0x821bb500
{
    switch (property) {
    case 0: return half_at(node, 0x13);
    case 1: return half_at(node, 0x15);
    case 2: return float_at(node, 0x17);
    case 3: return float_at(node, 0x1b);
    case 4: return half_at(node, 0x1f);
    case 5: return half_at(node, 0x21);
    }
    return 0.0f;
}

void property_set(byte *node, byte property, float value) // 0x821bbbe8
{
    switch (property) {
    case 0: put16(node + 0x13, real_to_half(value)); break;
    case 1: put16(node + 0x15, real_to_half(value)); break;
    case 2: put32(node + 0x17, float_bits(value)); break;
    case 3: put32(node + 0x1b, float_bits(value)); break;
    case 4: put16(node + 0x1f, real_to_half(value)); break;
    case 5: put16(node + 0x21, real_to_half(value)); break;
    }
}

// 0x821bbb20: the 4-byte properties (two halves: position @3, size @7, child @0xb, @5).
int raw_property_offset(byte property)
{
    switch (property) {
    case 6: case 7: return 3;
    case 8: return 7;
    case 9: return 0xb;
    case 11: return 5;
    }
    return -1;
}

void raw_property_set(byte *node, byte property, const byte *value)
{
    const int offset = raw_property_offset(property);
    if (offset >= 0)
        memcpy(node + offset, value, 4);
}

// 0x821bb5e0: the eased parameter of a CSS-style cubic-bezier (0,0) p1 p2 (1,1) at x = t.
float bezier_ease(float t, const float *p1, const float *p2)
{
    const float ax = p1[0] * 3.0f, bx = p2[0] * 3.0f;
    const float c2 = 3.0f - bx, c1 = (bx - ax) * 2.0f;
    float high = 1.0f, low = 0.0f, s = 0.0f;
    do {
        const float s2 = s * s, r = 1.0f - s;
        const float slope = (r * r) * ax + (r * s) * c1 + s2 * c2;
        const float x = s2 * s + ((r * r) * ax * s + (s2 * r) * bx);
        if (x > t)
            high = s;
        else
            low = s;
        const float error = x - t;
        if (fabsf(error) < fabsf(slope) * 0.001f)
            break;
        if (fabsf(slope) > 9.999999747378752e-05f) {
            const float next = s - error / slope;
            if (next >= high)
                s = (high + s) * 0.5f;
            else if (next <= low)
                s = (low + s) * 0.5f;
            else
                s = next;
        } else {
            s = (high + low) * 0.5f;
        }
    } while (high - low > 9.999999747378752e-06f);
    const float r = 1.0f - s, ay = p1[1] * 3.0f, by = p2[1] * 3.0f;
    return s * s * s + by * s * s * r + ay * s * (r * r);
}

// 0x821bba70: a key's value: 0xd/0xf/0x11 a half, 0xe/0x10/0x12 four raw bytes, 0x13 a text.
void key_apply(byte *target, byte property, const byte *key)
{
    switch (key[0]) {
    case 0xd: case 0xf: case 0x11:
        property_set(target, property, half_at(key, 5));
        break;
    case 0xe: case 0x10: case 0x12:
        raw_property_set(target, property, key + 5);
        break;
    case 0x13:
        put32(target + 0x2d, offset_of(key + 7));
        put16(target + 0x2b, be16(key + 5));
        break;
    }
}

// 0x821bb880: between two keys (easing from the second's bezier points when it is 0xf / 0x10).
void key_interpolate(byte *target, byte property, float t, const byte *key, const byte *next)
{
    if (next[0] == 0xf || next[0] == 0x10) {
        const int at = next[0] == 0xf ? 7 : 9;
        const float p1[2] = { half_at(next, at), half_at(next, at + 2) };
        const float p2[2] = { half_at(next, at + 4), half_at(next, at + 6) };
        t = bezier_ease(t, p1, p2);
    }
    switch (next[0]) {
    case 0xd: case 0xf:
        property_set(target, property, half_at(key, 5) * (1.0f - t) + half_at(next, 5) * t);
        break;
    case 0xe: case 0x10: {
        byte value[4];
        put16(value, real_to_half(half_at(key, 5) * (1.0f - t) + half_at(next, 5) * t));
        put16(value + 2, real_to_half(half_at(key, 7) * (1.0f - t) + half_at(next, 7) * t));
        raw_property_set(target, property, value);
        break;
    }
    case 0x11: case 0x12: case 0x13:
        key_apply(target, property, key);
        break;
    }
}

// 0x821bbcd0: a track at a frame. Track: [u8 0xa float / 0xb raw][be16 size][be32 target][u8 property][4 saved]
// [be16 keys][keys: [u8 kind][be16 size][be16 frame]...].
void track_apply(byte *track, long frame)
{
    const unsigned int key_count = be16(track + 0xc);
    if (key_count == 0)
        return;
    byte *target = link_at(track, 3);
    if (target == NULL)
        return;
    const byte property = track[7];
    const byte *key = track + 0xe;
    if (frame <= (long)be16(key + 3)) {
        key_apply(target, property, key);
        return;
    }
    for (unsigned int i = 0; i + 1 < key_count; i++) {
        const byte *next = key + be16(key + 1);
        if (frame > (long)be16(key + 3) && frame <= (long)be16(next + 3)) {
            const long from = (long)be16(key + 3);
            key_interpolate(target, property, (float)(frame - from) / (float)((long)be16(next + 3) - from), key, next);
            return;
        }
        key = next;
    }
    key_apply(target, property, key);
}

// A clip: [u8 9][be16 size][be16 frames][be16 tracks][tracks...].
template<typename t_visit> void clip_tracks(byte *clip, t_visit visit)
{
    byte *track = clip + 7;
    const unsigned int count = be16(clip + 5);
    for (unsigned int i = 0; i < count; i++, track += be16(track + 1))
        visit(track);
}

void clip_save(byte *clip) // 0x821bb730
{
    clip_tracks(clip, [](byte *track) {
        byte *target = link_at(track, 3);
        if (target == NULL)
            return;
        if (track[0] == 0xa) {
            put32(track + 8, float_bits(property_get(target, track[7])));
        } else if (track[0] == 0xb) {
            const int offset = raw_property_offset(track[7]);
            if (offset >= 0)
                memcpy(track + 8, target + offset, 4);
        }
    });
}

void clip_restore(byte *clip) // 0x821bb7f8
{
    clip_tracks(clip, [](byte *track) {
        byte *target = link_at(track, 3);
        if (target == NULL)
            return;
        if (track[0] == 0xa)
            property_set(target, track[7], bits_float(be32(track + 8)));
        else if (track[0] == 0xb)
            raw_property_set(target, track[7], track + 8);
    });
}

void clip_start(unsigned int clip_offset, bool loop)
{
    if (g_odst.clip_count >= k_maximum_clips)
        return;
    byte *clip = movie(clip_offset);
    clip_save(clip);
    s_clip_instance *instance = &g_odst.clips[g_odst.clip_count];
    instance->clip = clip_offset;
    instance->start = g_odst.clip_time;
    instance->last_frame = 0;
    instance->mode = loop ? 1 : 0;
    clip_tracks(clip, [](byte *track) { track_apply(track, 0); });
    g_odst.clip_count++;
}

void clip_stop(unsigned int clip_offset)
{
    for (long i = 0; i < g_odst.clip_count; i++) {
        if (g_odst.clips[i].clip == clip_offset) {
            clip_restore(movie(clip_offset));
            for (long j = i; j + 1 < g_odst.clip_count; j++)
                g_odst.clips[j] = g_odst.clips[j + 1];
            g_odst.clip_count--;
            return;
        }
    }
}

long clip_elapsed(unsigned int clip_offset)
{
    for (long i = 0; i < g_odst.clip_count; i++)
        if (g_odst.clips[i].clip == clip_offset)
            return g_odst.clip_time - g_odst.clips[i].start;
    return 0;
}

bool clip_finished(unsigned int clip_offset)
{
    for (long i = 0; i < g_odst.clip_count; i++)
        if (g_odst.clips[i].clip == clip_offset)
            return g_odst.clips[i].mode == 2;
    return true;
}

// ---- loading-screen audio ----

void release_loading_voices()
{
    for (auto &voice : g_odst.voices) {
        if (!voice)
            continue;
        voice->Stop(XAUDIOSTOP_IMMEDIATE);
        voice->FlushSourceBuffers();
        voice->Release();
        voice = NULL;
    }
}

// 0x821aea30 / 0x821aedc8: four identical XMA voices routed to the mastering voice's front pair.
void start_loading_voices()
{
    release_loading_voices();
    if (!g_odst.sound_cues_loaded || port_audio_disabled())
        return;
    XAUDIOSOURCEVOICEINIT init = {};
    init.Format.SampleType = XAUDIOSAMPLETYPE_XMA;
    init.Format.NumStreams = 1;
    init.Format.Stream[0].SampleRate = 44100;
    init.Format.Stream[0].ChannelCount = 2;
    init.Format.Stream[0].DecodeBufferSize = 0xff;
    init.MaxOutputVoiceCount = 2;
    init.MaxPacketCount = 1;
    init.MaxPitchShift = 3.0f;
    for (auto &voice : g_odst.voices) {
        if (FAILED(XAudioCreateSourceVoice(&init, &voice))) {
            release_loading_voices();
            return;
        }
        voice->SetVolume(0.0f);
        voice->Discontinuity();
        voice->Start(0);
    }
}

// 0x821bc3f8: the sequence applies a common linear gain to every voice.
void set_loading_volume(float volume)
{
    volume = volume < 0.0f ? 0.0f : volume > 1.0f ? 1.0f : volume;
    for (auto *voice : g_odst.voices)
        if (voice)
            voice->SetVolume(volume);
}

void play_sound_cue(const byte *cue)
{
    const unsigned int k_sound_header_size = 0x11;
    const unsigned int offset = be32(cue + 4) - k_movie_address;
    if (offset > k_movie_size - k_sound_header_size)
        return;
    byte *sound = movie(offset);
    const unsigned int size = be16(sound + 1);
    const unsigned int bytes = be16(sound + 0xf);
    const float pitch = float_at(cue, 16) * (1.0f / 1200.0f);
    if (sound[0] != 0x18 || size > k_movie_size - offset || size < k_sound_header_size + bytes ||
        bytes == 0 || bytes % XMA_PACKET_BYTES != 0 || !small_finite(pitch, 4.0f))
        return;

    // 0x821bac90 copies the inline data to XMA memory. The PC mixer can read it in place for the voice's lifetime.
    XAUDIOPACKET packet = {};
    packet.pBuffer = sound + k_sound_header_size;
    packet.BufferSize = bytes;
    packet.LoopCount = be32(cue + 12);
    packet.XMALoop[0].LoopStart = be32(sound + 3);
    packet.XMALoop[0].LoopEnd = be32(sound + 7);
    for (auto *voice : g_odst.voices) {
        XAUDIOSOURCESTATE state = 0;
        if (SUCCEEDED(voice->GetVoiceState(&state)) && (state & XAUDIOSOURCESTATE_READYPACKET)) {
            voice->SetPitch(pitch);
            if (SUCCEEDED(voice->SubmitPacket(&packet, XAUDIOSUBMITPACKET_DISCONTINUITY)))
                voice->Start(0);
            return;
        }
    }
}

// 0x821bc2c8: scan in table order, with an exclusive previous frame and an inclusive current frame.
void play_clip_sounds(unsigned int clip, long previous_frame, long frame)
{
    if (!g_odst.voices[0] || frame <= previous_frame)
        return;
    for (const auto &cue : g_odst.sound_cues) {
        const long cue_frame = (int)be32(cue + 8);
        if (be32(cue) == k_movie_address + clip && previous_frame < cue_frame && cue_frame <= frame)
            play_sound_cue(cue);
    }
}

void clips_advance(long milliseconds)
{
    g_odst.clip_time += milliseconds;
    for (long i = 0; i < g_odst.clip_count; i++) {
        s_clip_instance *instance = &g_odst.clips[i];
        byte *clip = movie(instance->clip);
        long frame = (g_odst.clip_time - instance->start) * 60 / 1000;
        if (instance->mode == 0) {
            clip_tracks(clip, [frame](byte *track) { track_apply(track, frame); });
            if (frame > (long)be16(clip + 3))
                instance->mode = 2;
        } else if (instance->mode == 1) {
            const long frames = (long)be16(clip + 3);
            if (frames != 0)
                frame -= frame / frames * frames;
            clip_tracks(clip, [frame](byte *track) { track_apply(track, frame); });
        }
        play_clip_sounds(instance->clip, instance->last_frame, frame);
        instance->last_frame = frame;
    }
}

unsigned int random_next()
{
    g_odst.seed = g_odst.seed * 0x19660du + 0x3c6ef35fu;
    return g_odst.seed >> 16;
}

// 0x821bbdb8: the screen's sequence, then the clips, then the clock.
void sequence_update(long milliseconds)
{
    switch (g_odst.state) {
    case 0:
        clip_start(k_clip_intro_audio, false);
        clip_start(k_clip_intro, false);
        for (long i = 0; i < 9; i++)
            clip_start(k_clip_loops[i], true);
        g_odst.state = 1;
        break;
    case 1:
        set_loading_volume((float)clip_elapsed(k_clip_intro_audio) * 0.001f);
        if (clip_finished(k_clip_intro_audio)) {
            clip_stop(k_clip_intro_audio);
            clip_start(k_clip_ambience, true);
            g_odst.state = 2;
        }
        break;
    case 2:
        if (clip_finished(k_clip_intro)) {
            g_odst.state = 3;
            clip_start(k_clip_title, false);
        }
        break;
    case 3:
        if (clip_finished(k_clip_title)) {
            clip_stop(k_clip_title);
            clip_start(k_clip_main, true);
            g_odst.clip_a = -1;
            g_odst.clip_b = -1;
            g_odst.state = 4;
        }
        break;
    case 4: {
        bool pick_a = g_odst.clip_a == -1;
        if (!pick_a) {
            const unsigned int clip = k_clips_a[g_odst.clip_a];
            const long rest = clip_elapsed(clip) - (long)be16(movie(clip) + 3) * 1000 / 60;
            if (clip_finished(clip) && rest >= 0 && rest > 2000) {
                clip_stop(clip);
                pick_a = true;
            }
        }
        if (pick_a) {
            long index = 0;
            for (long tries = 0; tries < 100; tries++) {
                index = (long)(short)((random_next() * 3) >> 15);
                if (index != g_odst.clip_a)
                    break;
            }
            g_odst.clip_a = index;
            clip_start(k_clips_a[index], false);
        }
        bool pick_b = false;
        if (g_odst.clip_b == -1) {
            clip_stop(k_clip_intro);
            pick_b = true;
        } else {
            const unsigned int clip = k_clips_b[g_odst.clip_b];
            if (clip_finished(clip)) {
                const long rest = clip_elapsed(clip) - (long)be16(movie(clip) + 3) * 1000 / 60;
                if (rest >= 0 && rest > 5000) {
                    clip_stop(clip);
                    pick_b = true;
                }
            }
        }
        if (pick_b) {
            long index = 0;
            for (long tries = 0; tries < 100; tries++) {
                index = (long)(short)((random_next() * 5) >> 16);
                if (index != g_odst.clip_b)
                    break;
            }
            g_odst.clip_b = index;
            clip_start(k_clips_b[index], false);
        }
        break;
    }
    case 5:
        set_loading_volume(1.0f - (float)clip_elapsed(k_clip_outro) * 0.0005f);
        break;
    }
    clips_advance(milliseconds);

    // the clock text node shows the local time, hh:mm:ss:cc
    SYSTEMTIME now;
    GetLocalTime(&now);
    // "%02d:%02d:%02d:%02d" (each field is under 100)
    char *clock = (char *)movie(k_movie_size + 2);
    const unsigned int fields[4] = { now.wHour, now.wMinute, now.wSecond, (unsigned int)(now.wMilliseconds / 10) };
    for (int i = 0; i < 4; i++) {
        clock[i * 3 + 0] = (char)('0' + fields[i] / 10 % 10);
        clock[i * 3 + 1] = (char)('0' + fields[i] % 10);
        clock[i * 3 + 2] = i < 3 ? ':' : '\0';
    }
    put32(movie(k_clock_text_node + 0x2d), k_movie_size + 2);
    put16(movie(k_clock_text_node + 0x2b), 11);
}

// ---- loading the disc's data ----
bool read_from_pe(unsigned int address, void *buffer, unsigned int size)
{
    HANDLE file = CreateFileA("d:\\odst_disc1.pe", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    bool ok = SetFilePointer(file, (LONG)(address - k_image_base), NULL, FILE_BEGIN) != INVALID_SET_FILE_POINTER;
    DWORD done = 0;
    ok = ok && ReadFile(file, buffer, size, &done, NULL) && done == size;
    CloseHandle(file);
    return ok;
}

bool read_image(unsigned int address, void *buffer, unsigned int size)
{
    return read_from_pe(address, buffer, size) || port_xex_read_image(address, buffer, size) != 0;
}

bool validate_movie()
{
    unsigned int offset = 0;
    while (offset + 3 <= k_movie_size) {
        const unsigned int size = be16(g_odst.movie + offset + 1);
        if (size < 3 || g_odst.movie[offset] > 0x18)
            return false;
        offset += size;
    }
    return offset == k_movie_size && g_odst.movie[0] == 0x16 && g_odst.movie[k_root_node] == 0 &&
           g_odst.movie[k_clock_text_node] == 0x14;
}

bool load_shared_shaders()
{
    g_odst.shader_data = (byte *)calloc(1, k_shader_end - k_shader_first);
    if (!g_odst.shader_data || !read_image(k_shader_first, g_odst.shader_data, k_shader_end - k_shader_first))
        return false;
    for (long i = 0; i < 9; i++) {
        const byte *ps = g_odst.shader_data + (k_pixel_shaders[i] - k_shader_first);
        const byte *vs = g_odst.shader_data + (k_vertex_shaders[i] - k_shader_first);
        if (be32(ps) != 0x102a1100u || be32(vs) != 0x102a1101u)
            return false;
        if ((unsigned long long)be32(ps + 4) + be32(ps + 8) > k_shader_end - k_pixel_shaders[i] ||
            (unsigned long long)be32(vs + 4) + be32(vs + 8) > k_shader_end - k_vertex_shaders[i])
            return false;
    }
    return true;
}

bool load_movie()
{
    const char *setting = getenv("ODST_LOADING_SCREEN");
    if (setting != NULL && setting[0] == '0')
        return false;
    g_odst.movie = (byte *)calloc(1, k_movie_size + 128);
    if (!g_odst.movie || !read_image(k_movie_address, g_odst.movie, k_movie_size) || !validate_movie()) {
        free(g_odst.movie);
        g_odst.movie = NULL;
        return false;
    }
    g_odst.sound_cues_loaded = read_image(k_sound_cues_address, g_odst.sound_cues, sizeof(g_odst.sound_cues));
    return true;
}

// 0x821bb0d8: a byte-RLE image into level 0 (even byte: a pixel; odd byte b: the next byte b >> 1 times).
void rle_decode(D3DTexture *texture, const byte *source, const byte *end, unsigned int width, unsigned int height)
{
    D3DLOCKED_RECT locked;
    D3DTexture_LockRect(texture, 0, &locked, NULL, 0);
    byte *row = (byte *)locked.pBits;
    unsigned int x = 0, y = 0, run = 0;
    byte value = 0;
    while (y < height) {
        if (run > 0) {
            row[x] = value;
            run--;
        } else {
            if (source >= end)
                break;
            const byte b = *source;
            if (b & 1) {
                if (source + 1 >= end)
                    break;
                value = source[1];
                run = b >> 1;
                source += 2;
                continue; // retail does not advance the column here
            }
            row[x] = b;
            source++;
        }
        if (++x == width) {
            row += locked.Pitch;
            x = 0;
            y++;
        }
    }
    D3DTexture_UnlockRect(texture, 0);
}

D3DTexture *create_a8(unsigned int width, unsigned int height)
{
    return (D3DTexture *)D3DDevice_CreateTexture(width, height, 1, 1, 0, (D3DFORMAT)0x4900002, (D3DPOOL)0, (D3DRESOURCETYPE)3);
}

// 0x821b77e8 / 0x821baab0 / 0x821bade0 (resources) and 0x821bac90 (their contents).
void create_resources()
{
    static const D3DVERTEXELEMENT9 k_elements[] = {
        { 0, 0, (DWORD)0x2c23a5, 0, 0, 0 }, // FLOAT2 POSITION
        { 0, 8, (DWORD)0x2c23a5, 0, 5, 0 }, // FLOAT2 TEXCOORD
        { 0xff, 0, (DWORD)0xffffffff, 0, 0, 0 },
    };
    g_odst.declaration = D3DDevice_CreateVertexDeclaration(k_elements);
    g_odst.quad_buffer = D3DDevice_CreateVertexBuffer(4 * sizeof(s_vertex), 0, (D3DPOOL)0);
    if (g_odst.quad_buffer) {
        static const s_vertex k_quad[4] = { { 0, 1, 1, 0 }, { 0, 0, 1, 0 }, { 1, 1, 1, 0 }, { 1, 0, 1, 0 } };
        void *data = D3DVertexBuffer_Lock(g_odst.quad_buffer, 0, 0, 0);
        if (data)
            memcpy(data, k_quad, sizeof(k_quad));
        D3DVertexBuffer_Unlock(g_odst.quad_buffer);
    }
    g_odst.noise_texture = D3DDevice_CreateTexture(32, 32, 32, 1, 0, (D3DFORMAT)0x4900002, (D3DPOOL)0, (D3DRESOURCETYPE)17);

    // fonts (0x15) and bitmaps (0x16)
    unsigned int offset = 0;
    while (offset < k_movie_size) {
        const byte *chunk = movie(offset);
        if ((chunk[0] == 0x15 || chunk[0] == 0x16) && g_odst.texture_count < k_maximum_textures) {
            const bool font = chunk[0] == 0x15;
            const unsigned int width = be16(chunk + (font ? 0xb : 3)), height = be16(chunk + (font ? 0xd : 5));
            s_texture_entry *entry = &g_odst.textures[g_odst.texture_count++];
            entry->chunk = offset;
            entry->texture = width && height ? create_a8(width, height) : NULL;
            if (font && g_odst.font_count < 8)
                g_odst.fonts[g_odst.font_count++] = offset;
        }
        offset += be16(chunk + 1);
    }
    g_odst.resources_ready = true;
}

void fill_resources()
{
    for (long i = 0; i < g_odst.texture_count; i++) {
        const s_texture_entry *entry = &g_odst.textures[i];
        if (entry->texture == NULL)
            continue;
        const byte *chunk = movie(entry->chunk);
        const byte *end = chunk + be16(chunk + 1);
        if (chunk[0] == 0x15)
            rle_decode(entry->texture, chunk + 0x17 + 5 * be16(chunk + 5), end, be16(chunk + 0xb), be16(chunk + 0xd));
        else
            rle_decode(entry->texture, chunk + 0xf, end, be16(chunk + 3), be16(chunk + 5));
    }
    if (g_odst.noise_texture) {
        D3DLOCKED_BOX box;
        D3DVolumeTexture_LockBox((D3DVolumeTexture *)g_odst.noise_texture, 0, &box, NULL, 0);
        byte *slice = (byte *)box.pBits;
        for (long z = 0; z < 32; z++, slice += box.SlicePitch) {
            byte *row = slice;
            for (long y = 0; y < 32; y++, row += box.RowPitch)
                for (long x = 0; x < 32; x++)
                    row[x] = (byte)((random_next() * 255) >> 16);
        }
        // (UnlockBox is a no-op on the console, and the SDK has none)
    }
    g_odst.textures_filled = true;
}

// The projection 0x829b2dc0 for the current target: the authored 1280x720 fills the height, centered.
void update_projection()
{
    // Note: in Halo 3's rasterizer_render_targets.cpp, get_surface_height() returns description.width
    // and get_surface_width() returns description.height.
    const long width = c_rasterizer::get_surface_height(c_rasterizer::_surface_display);
    const long height = c_rasterizer::get_surface_width(c_rasterizer::_surface_display);
    g_odst.target_width = width > 0 ? (float)width : k_virtual_width;
    g_odst.target_height = height > 0 ? (float)height : k_virtual_height;
    g_odst.content_scale = g_odst.target_height / k_virtual_height;
    g_odst.content_x0 = (g_odst.target_width - k_virtual_width * g_odst.content_scale) * 0.5f;
    float *p = g_odst.projection;
    matrix_identity(p);
    p[0] = 2.0f * g_odst.content_scale / g_odst.target_width;
    p[5] = -2.0f / k_virtual_height;
    p[12] = 2.0f * g_odst.content_x0 / g_odst.target_width - 1.0f;
    p[13] = 1.0f;
}

// 0x821b79f8: the screen.
void draw_screen(float progress, float fade)
{
    update_projection();
    g_odst.z_value = 0.0f;
    D3DDevice_SetVertexDeclaration(device(), g_odst.declaration);
    D3DDevice_SetRenderState_ZEnable(device(), 0);
    D3DDevice_SetRenderState_ZWriteEnable(device(), 0);
    D3DDevice_SetRenderState_CullMode(device(), 0); // D3DCULL_NONE
    set_blend_alpha();
    rasterizer_set_alpha_test_enabled(0, 0);
    c_rasterizer::set_separate_alpha_blend_mode(c_rasterizer::_separate_alpha_blend_off);
    c_rasterizer::set_sampler_address_mode(0, c_rasterizer::_sampler_address_border, c_rasterizer::_sampler_address_border,
        c_rasterizer::_sampler_address_border);
    set_scissor_content();
    g_odst.alpha = fade;
    set_color(0xffffffffu);
    draw_node(movie(k_root_node), k_identity, fade);
    set_world(k_identity);

    // the noise grain over the screen
    set_color(0x1133aa33u);
    float params[4] = { fade, 0.0f, g_odst.time, progress };
    set_pixel_constant(1, params);
    g_odst.time += 0.001f;
    if (g_odst.time > 1.0f)
        g_odst.time -= 1.0f;
    c_rasterizer::set_sampler_address_mode(0, c_rasterizer::_sampler_address_mirror, c_rasterizer::_sampler_address_mirror,
        c_rasterizer::_sampler_address_mirror);
    set_shaders(2);
    if (c_rasterizer::get_current_alpha_blend_mode() != c_rasterizer::_alpha_blend_additive) {
        c_rasterizer::set_current_alpha_blend_mode(c_rasterizer::_alpha_blend_additive);
        rasterizer_set_device_alpha_blend_mode(device(), c_rasterizer::_alpha_blend_additive);
    }
    D3DDevice_SetTexture(device(), 0, g_odst.noise_texture, 0x80000000u);
    draw_quad(0.0f, 0.0f, k_virtual_width, k_virtual_height, 0.0f, 0.0f, 1.0f, 1.0f);

    // the progress glow: 32 widening copies of the revealed part of the blurred background
    set_shaders(6);
    c_rasterizer::set_aliased_surface_as_texture(1, k_surface_blur);
    for (long i = 0; i < 32; i++) {
        const float weight = i > 1 ? 1.0f - (float)(i - 1) * 0.032258063554763794f : 1.0f;
        params[0] = weight * fade * 0.5f;
        set_pixel_constant(1, params);
        const float grow_y = (float)i * 2.5f, grow_x = grow_y * progress;
        draw_screen_quad(-grow_x, -grow_y, grow_x + progress * k_virtual_width, grow_y * 2.0f + k_virtual_height, progress);
    }
    D3DDevice_SetTexture(device(), 0, NULL, 0x80000000u);
    D3DDevice_SetTexture(device(), 1, NULL, 0x40000000u);
    c_rasterizer::set_scissor_rect(NULL);
}

} // namespace

// ---- the game's side ----
// c_rasterizer: the friend that resets the state caches the screen bypasses (0x821aefe0 writes them invalid).
void odst_loading_screen_invalidate_state_caches()
{
    c_rasterizer::g_current_alpha_blend_mode = (c_rasterizer::e_alpha_blend_mode)c_rasterizer::k_number_of_alpha_blend_modes;
    c_rasterizer::g_current_separate_alpha_blend_mode = (c_rasterizer::e_separate_alpha_blend_mode)5;
    c_rasterizer::g_current_z_buffer_mode = (c_rasterizer::e_z_buffer_mode)8;
    g_rasterizer_stencil_mode = c_rasterizer::k_number_of_stencil_modes;
}

bool odst_loading_screen_available()
{
    return g_odst.available;
}

bool odst_bink_uses_retail_shader()
{
    return g_odst.retail_bink;
}

void odst_loading_screen_initialize_shared_shaders()
{
    if (!g_odst.attempted) {
        g_odst.attempted = true;
        if (!load_shared_shaders()) {
            free(g_odst.shader_data);
            g_odst.shader_data = NULL;
        }
        g_odst.available = g_odst.shader_data && load_movie();
    }
    if (!g_odst.shader_data)
        return;
    D3DPixelShader *bink = D3DDevice_CreatePixelShader((const DWORD *)(g_odst.shader_data + (k_pixel_shaders[1] - k_shader_first)));
    g_odst.retail_bink = bink && port_vk_shader_pack_has_microcode(bink);
    if (g_odst.retail_bink) {
        D3DPixelShader *&slot = g_rasterizer_shared_shader_cache.pixel_shaders[1];
        if (slot)
            D3DResource_Release((D3DResource *)slot);
        slot = bink;
    } else if (bink) {
        D3DResource_Release((D3DResource *)bink);
    }
    if (!g_odst.available)
        return;
    // All six pairs, or none: a shader pack without translations of these functions (one built from Halo 3's
    // executable alone) would draw nothing, so then Halo 3's ring loading screen stays.
    D3DPixelShader *pixel_shaders[9] = {};
    D3DVertexShader *vertex_shaders[9] = {};
    bool complete = true;
    for (long slot = k_first_loading_slot; slot <= k_last_loading_slot; slot++) {
        pixel_shaders[slot] = D3DDevice_CreatePixelShader(
            (const DWORD *)(g_odst.shader_data + (k_pixel_shaders[slot] - k_shader_first)));
        vertex_shaders[slot] = D3DDevice_CreateVertexShader(
            (const DWORD *)(g_odst.shader_data + (k_vertex_shaders[slot] - k_shader_first)));
        complete = complete && pixel_shaders[slot] != NULL && vertex_shaders[slot] != NULL &&
                   port_vk_shader_pack_has_microcode(pixel_shaders[slot]) &&
                   port_vk_shader_pack_has_microcode(vertex_shaders[slot]);
    }
    for (long slot = k_first_loading_slot; slot <= k_last_loading_slot; slot++) {
        D3DPixelShader **pixel_shader = &g_rasterizer_shared_shader_cache.pixel_shaders[slot];
        D3DVertexShader **vertex_shader = &g_rasterizer_shared_shader_cache.vertex_shaders[slot];
        if (complete) {
            if (*pixel_shader)
                D3DResource_Release((D3DResource *)*pixel_shader);
            if (*vertex_shader)
                D3DResource_Release((D3DResource *)*vertex_shader);
            *pixel_shader = pixel_shaders[slot];
            *vertex_shader = vertex_shaders[slot];
        } else {
            if (pixel_shaders[slot])
                D3DResource_Release((D3DResource *)pixel_shaders[slot]);
            if (vertex_shaders[slot])
                D3DResource_Release((D3DResource *)vertex_shaders[slot]);
        }
    }
    if (!complete)
        g_odst.available = false;
}

void odst_loading_screen_initialize()
{
    if (!g_odst.available || g_odst.resources_ready)
        return;
    create_resources();
    g_odst.state = 0;
    g_odst.clip_a = g_odst.clip_b = -1;
    g_main_render_loading_globals.initialized = false;
    g_main_render_loading_globals.owner_thread = -1;
}

// 0x821aedc8 main_render_update_loading_progress, ODST's estimate.
void odst_loading_screen_update_progress(float value)
{
    s_main_render_loading_globals &globals = g_main_render_loading_globals;
    const unsigned long now = GetTickCount();
    unsigned long elapsed = 0, step = 0;
    if (!globals.started) {
        globals.start_time = now;
        globals.first_value = value;
        globals.started = true;
        globals.smoothed_progress = 0.0f;
        g_odst.rate = 0.02500000037252903f;
        D3DDevice_BlockUntilIdle(device());
        if (!g_odst.textures_filled)
            fill_resources();
        start_loading_voices();
        g_odst.state = 0;
    } else {
        elapsed = now - globals.start_time;
        step = elapsed - g_odst.last_elapsed;
    }
    const float seconds = (float)elapsed * 0.001f;
    const float first = globals.first_value;
    globals.last_value = value;
    float target = 0.0f;
    bool estimate = false;
    if (seconds >= 0.25f) {
        float done = first - value;
        if (done < 0.10000000149011612f)
            done = 0.10000000149011612f;
        const float total = first / done * seconds;
        if (total < 9.999999747378752e-05f)
            target = 1.0f;
        else
            target = (float)(1.0 - (double)globals.smoothed_progress) / (total - seconds);
        estimate = true;
    }
    float rate = g_odst.rate;
    if (estimate) {
        const float change = rate * 0.05000000074505806f;
        if (rate < target) {
            rate += change;
            if (rate > target)
                rate = target;
        } else {
            rate -= change;
            if (!(rate > target))
                rate = target;
        }
        g_odst.rate = rate;
    }
    if (rate <= 0.0055555556900799274f)
        rate = 0.0055555556900799274f;
    else if (!(rate < 0.1666666716337204f))
        rate = 0.1666666716337204f;
    g_odst.rate = rate;
    globals.smoothed_progress = (float)step * 0.001f * rate + globals.smoothed_progress;
    sequence_update((long)step);
    g_odst.last_elapsed = elapsed;
    globals.last_time = now;
}

// 0x821aeb00 main_render_draw_loading_screen
void odst_loading_screen_draw()
{
    const s_main_render_loading_globals &globals = g_main_render_loading_globals;
    double fade = 1.0;
    if (globals.completion_time != -1)
        fade = 1.0 - (double)(unsigned long)(GetTickCount() - (unsigned long)globals.completion_time) * 0.0005263157898864587;
    // retail leaves it unclamped: the last 0.1 s before render_is_loading_complete's 2 s would blend with a negative
    // alpha (dst * 1.05 - src * 0.05), which the host's float targets keep where the console's clamped
    if (fade < 0.0)
        fade = 0.0;
    c_rasterizer::set_render_target(0, c_rasterizer::_surface_display);
    c_rasterizer::set_depth_stencil_surface(c_rasterizer::_surface_depth_stencil);
    D3DDevice_SetRenderState_ColorWriteEnable(device(), 0xf);
    c_rasterizer::clear(0x3f, 0, 1.0f, 0);
    draw_screen(globals.smoothed_progress, (float)fade);
}

void odst_loading_screen_begin()
{
    s_main_render_loading_globals &globals = g_main_render_loading_globals;
    globals.initialized = true;
    globals.started = false;
    globals.owner_thread = get_current_thread_index();
    globals.completion_time = -1;
}

// 0x821aec00 render_is_loading_complete: holds the load until the screen has shown 90% for 2 seconds (5 seconds
// without a frame lets it go), and starts the outro there.
bool odst_loading_screen_is_complete(bool *outro_started)
{
    *outro_started = false;
    s_main_render_loading_globals &globals = g_main_render_loading_globals;
    const unsigned long now = GetTickCount();
    if (now - globals.last_time > 5000 || !globals.initialized)
        return true;
    if (globals.smoothed_progress < 0.8999999761581421f)
        return false;
    if (globals.completion_time == -1) {
        globals.completion_time = (long)now;
        g_odst.state = 5;
        *outro_started = true;
        clip_stop(g_odst.clip_b != -1 ? k_clips_b[g_odst.clip_b] : k_clip_intro);
        clip_stop(k_clip_ambience);
        clip_start(k_clip_outro, false);
        clip_start(k_clip_outro_2, false);
        return false;
    }
    return (float)(unsigned long)(now - (unsigned long)globals.completion_time) * 0.001f > 2.0f;
}

// 0x821aed48 render_is_load_recently_complete
bool odst_loading_screen_recently_complete()
{
    const long completion = g_main_render_loading_globals.completion_time;
    if (completion == -1)
        return false;
    return (float)(long)(GetTickCount() - (unsigned long)completion) * 0.001f <= 2.0f;
}

// 0x821aefe0: stop the clips and voices, then forget the state caches.
void odst_loading_screen_end()
{
    g_main_render_loading_globals.initialized = false;
    g_main_render_loading_globals.owner_thread = -1;
    g_odst.state = 6;
    while (g_odst.clip_count > 0)
        clip_stop(g_odst.clips[0].clip);
    release_loading_voices();
    odst_loading_screen_invalidate_state_caches();
}
