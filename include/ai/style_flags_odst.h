#ifndef AI_STYLE_FLAGS_ODST_H
#define AI_STYLE_FLAGS_ODST_H

#include "ai/odst_behavior_indices.h"
#include "ai/squad_types.h"

// Each native slot maps to an authored bit in the seven words at styl +0x28.
// Slots 0–196 follow the shared Halo 3 table (0x8272dca0). The appended squad
// patrol and Engineer slots use the ODST behavior name table at 0x82780348.
static const unsigned char k_style_flags_odst_behavior_index[k_behavior_count] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16,
    17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 29, 30, 31, 32, 33,
    34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49,
    50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65,
    66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81,
    82, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95, 96, 97, 98,
    99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114,
    115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 129, 130,
    131, 132, 133, 134, 135, 136, 137, 139, 140, 141, 142, 143, 144, 145, 146, 147,
    148, 149, 150, 151, 152, 153, 154, 155, 156, 165, 166, 167, 168, 169, 170, 171,
    172, 173, 174, 175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187,
    188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203,
    204, 205, 206, 207, 208,
    14, 158, 159, 160, 161, 162, 163, 164, 28, 83, 138,
};

// Translate authored retail bits before intersecting character, squad, vehicle or script styles.
static inline s_style_flags style_flags_from_odst_tag(const s_style_flags *odst)
{
    s_style_flags result;
    result.clear();
    for (long index = 0; index < k_behavior_count; ++index)
    {
        const long odst_index = k_style_flags_odst_behavior_index[index];
        if ((odst->bits[odst_index >> 5] >> (odst_index & 31)) & 1)
            result.bits[index >> 5] |= 1UL << (index & 31);
    }
    return result;
}

#endif // AI_STYLE_FLAGS_ODST_H
