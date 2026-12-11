#ifndef NETWORKING_SIMULATION_SURVIVAL_PROTOCOL_H
#define NETWORKING_SIMULATION_SURVIVAL_PROTOCOL_H

#include <string.h>

// Each snapshot stands alone. A bit per four-byte word tells the receiver which words follow.
// Empty player slots and unused event history cost one bit per word, with no shared delta baseline.
namespace survival_protocol {

template<typename T>
struct packed_state
{
    static_assert(sizeof(T) % 4 == 0, "whole words");
    enum { words = sizeof(T) / 4, mask_size = (words + 7) / 8 };
    unsigned char mask[mask_size];
    unsigned char data[sizeof(T)];

    long encode(const T &state)
    {
        const unsigned char *bytes = (const unsigned char *)&state;
        memset(mask, 0, sizeof(mask));
        long size = 0;
        for (long i = 0; i < words; ++i, bytes += 4) {
            if (!(bytes[0] | bytes[1] | bytes[2] | bytes[3]))
                continue;
            mask[i / 8] |= 1u << (i % 8);
            memcpy(data + size, bytes, 4);
            size += 4;
        }
        return mask_size + size;
    }

    bool decode(long size, T &state) const
    {
        if (size < mask_size || size > (long)sizeof(*this) || (size - mask_size) % 4)
            return false;
        if (words % 8 && (mask[mask_size - 1] >> (words % 8)))
            return false;
        memset(&state, 0, sizeof(state));
        unsigned char *bytes = (unsigned char *)&state;
        long used = 0;
        for (long i = 0; i < words; ++i, bytes += 4) {
            if (!(mask[i / 8] & (1u << (i % 8))))
                continue;
            if (used + 4 > size - mask_size)
                return false;
            memcpy(bytes, data + used, 4);
            used += 4;
        }
        return used == size - mask_size;
    }
};

inline long first_unseen(long cursor, long total, long capacity)
{
    return cursor < total - capacity ? total - capacity : cursor;
}

inline long countdown(long previous, long elapsed)
{
    if (previous <= 0)
        return previous;
    return previous > elapsed ? previous - elapsed : 0;
}

} // namespace survival_protocol
#endif
