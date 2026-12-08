// port/sdk/bink (both hosts): Halo 3: ODST's movie gamma (bink_odst_gamma.h).
#include <math.h>

#include "bink_odst_gamma.h"

namespace {

const unsigned k_curve_size = 4096;
float g_curve[k_curve_size + 1]; // c^2.2 for c in [0, 1]
// g_bink_pixel_shader_constants (src/blamlibxbox/bink_playback.cpp): R, G, B from Y, Cr, Cb as texels / 255
float g_y[256], g_r_cr[256], g_g_cr[256], g_g_cb[256], g_b_cb[256];

inline float curve(float c)
{
    if (c < 0.0f)
        c = -c; // the shader takes log |c|
    if (c >= 1.0f)
        return 1.0f; // the colour write saturates
    const float at = c * (float)k_curve_size;
    const unsigned i = (unsigned)at;
    return g_curve[i] + (g_curve[i + 1] - g_curve[i]) * (at - (float)i);
}

inline unsigned char to_byte(float c)
{
    const float v = c * 255.0f + 0.5f;
    return v <= 0.0f ? (unsigned char)0 : v >= 255.0f ? (unsigned char)255 : (unsigned char)v;
}

} // namespace

extern "C" void bink_odst_gamma_initialize(void)
{
    for (unsigned i = 0; i <= k_curve_size; i++)
        g_curve[i] = (float)pow((double)i / (double)k_curve_size, 2.2);
    for (unsigned v = 0; v < 256; v++) {
        const float c = (float)v / 255.0f;
        g_y[v] = 1.16412354f * c;
        g_r_cr[v] = 1.59579468f * c - 0.87065506f;
        g_g_cr[v] = -0.81347656f * c + 0.52970505f;
        g_g_cb[v] = -0.39144897f * c;
        g_b_cb[v] = 2.01782227f * c - 1.08166885f;
    }
}

extern "C" void bink_odst_gamma_apply(unsigned char *const source[3], const unsigned source_pitch[3],
    unsigned char *const destination[3], const unsigned destination_pitch[3], unsigned width, unsigned height)
{
    const unsigned chroma_width = (width + 1) >> 1, chroma_height = (height + 1) >> 1;
    for (unsigned cy = 0; cy < chroma_height; cy++) {
        const unsigned char *cb_row = source[1] + cy * source_pitch[1];
        const unsigned char *cr_row = source[2] + cy * source_pitch[2];
        unsigned char *cb_out = destination[1] + cy * destination_pitch[1];
        unsigned char *cr_out = destination[2] + cy * destination_pitch[2];
        const unsigned y0 = 2 * cy, rows = y0 + 1 < height ? 2 : 1;
        for (unsigned cx = 0; cx < chroma_width; cx++) {
            const unsigned char cb = cb_row[cx], cr = cr_row[cx];
            const float r_c = g_r_cr[cr], g_c = g_g_cr[cr] + g_g_cb[cb], b_c = g_b_cb[cb];
            const unsigned x0 = 2 * cx, columns = x0 + 1 < width ? 2 : 1;
            float r_sum = 0.0f, g_sum = 0.0f, b_sum = 0.0f;
            for (unsigned j = 0; j < rows; j++) {
                const unsigned char *y_row = source[0] + (y0 + j) * source_pitch[0];
                unsigned char *y_out = destination[0] + (y0 + j) * destination_pitch[0];
                for (unsigned i = 0; i < columns; i++) {
                    const float y = g_y[y_row[x0 + i]];
                    const float r = curve(y + r_c), g = curve(y + g_c), b = curve(y + b_c);
                    // the inverse of the shader's matrix (Y' offset 16/255, chroma 128/255 ~ 0.5)
                    y_out[x0 + i] = to_byte(0.0625f + 0.25701646f * r + 0.50418847f * g + 0.09781043f * b);
                    r_sum += r;
                    g_sum += g;
                    b_sum += b;
                }
            }
            const float n = 1.0f / (float)(rows * columns);
            r_sum *= n;
            g_sum *= n;
            b_sum *= n;
            cb_out[cx] = to_byte(0.5f - 0.14827813f * r_sum - 0.29087679f * g_sum + 0.43915492f * b_sum);
            cr_out[cx] = to_byte(0.5f + 0.43915492f * r_sum - 0.36780275f * g_sum - 0.07135217f * b_sum);
        }
    }
}
