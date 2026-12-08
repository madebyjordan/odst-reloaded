#ifndef PHYSICS_HAVOK_SHAPE_KEY_H
#define PHYSICS_HAVOK_SHAPE_KEY_H

// Retail 0x82110cb0 stores a world surface in 26 bits; instances retain the 16/13 split.
static __forceinline void values_from_shape_key(long *index, long *surface_index, long *type, const unsigned int &key)
{
    *type = key >> 29;
    if (*type == 1) {
        *index = key & 0x03ffffff;
        *surface_index = (key >> 26) & 7;
    } else {
        *index = key & 0xffff;
        *surface_index = (key >> 16) & 0x1fff;
    }
}

static __forceinline unsigned int shape_key_from_values(long index, long surface_index, long type)
{
    return (unsigned int)index | ((unsigned int)surface_index << (type == 1 ? 26 : 16)) | ((unsigned int)type << 29);
}

#endif // PHYSICS_HAVOK_SHAPE_KEY_H
