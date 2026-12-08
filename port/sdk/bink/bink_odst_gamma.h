// port/sdk/bink (both hosts): Halo 3: ODST's movie gamma, applied to the decoded planes.
//
// ODST changed the Bink pixel shader (the shared pixel shader 1, Halo 3's k_rasterizer_pixel_shader_1). ODST's
// (0x8284f988) converts Y'CbCr to R'G'B' with the same BT.601 limited-range constants as Halo 3
// (g_bink_pixel_shader_constants: ODST 0x8204aca8, identical), then raises each channel to the power 2.2 (log |c|,
// multiply by its literal c255.z = 2.2, exp) before it writes the colour. Packs using Halo 3's shader need the same
// curve on the decoded planes. Each pixel goes through the shader's matrix, |c|^2.2 (saturated at 1), back to Y'CbCr
// through the matrix's inverse, with the chroma of each 2x2 block the mean of its four pixels (the planes are 4:2:0).
// The decoder keeps its own planes as the reference for the next frame (bink_read.cpp). The alpha plane is untouched.
#ifndef PORT_BINK_ODST_GAMMA_H
#define PORT_BINK_ODST_GAMMA_H

#ifdef __cplusplus
extern "C" {
#endif

// Builds the tables (once, before the first apply).
void bink_odst_gamma_initialize(void);
// source / destination: planes 0 Y, 1 Cb, 2 Cr with their pitches; width x height luma pixels (chroma half that,
// rounded up). Source and destination must not overlap.
void bink_odst_gamma_apply(unsigned char *const source[3], const unsigned source_pitch[3], unsigned char *const destination[3],
    const unsigned destination_pitch[3], unsigned width, unsigned height);

#ifdef __cplusplus
}
#endif

#endif
