// clang++ -std=c++17 -Iinclude port/tests/simulation_survival_protocol.cpp -o survival_test
#include "networking/simulation_survival_protocol.h"
#include <assert.h>

using namespace survival_protocol;

int main()
{
    // Same word count as the compact Firefight payload, including the partially occupied last mask byte.
    struct snapshot { unsigned char bytes[888]; };
    packed_state<snapshot> packet;
    snapshot input = {}, output;
    unsigned seed = 37;
    for (int trial = 0; trial <= 256; ++trial) {
        for (unsigned i = 0; i < sizeof(input); ++i) {
            seed = 1664525u * seed + 1013904223u;
            input.bytes[i] = (seed >> 24) < (unsigned)trial ? (unsigned char)(seed | 1) : 0;
        }
        const long size = packet.encode(input);
        if (!trial) assert(size == packet.mask_size);
        if (trial == 256) assert(size == sizeof(packet));
        memset(&output, 0xff, sizeof(output));
        assert(packet.decode(size, output));
        assert(!memcmp(&input, &output, sizeof(input)));
        assert(!packet.decode(size - 1, output));
        assert(!packet.decode(size - 4, output));
        assert(!packet.decode(size + 4, output));
        packet.mask[packet.mask_size - 1] |= 0x80;
        assert(!packet.decode(size, output));
    }
    assert(!packet.decode(-1, output));
    assert(!packet.decode(0, output));

    // A burst can skip entire messages. Replay each surviving entry once, even across ring wrap.
    assert(first_unseen(0, 2, 8) == 0);
    assert(first_unseen(2, 2, 8) == 2);
    assert(first_unseen(6, 11, 8) == 6);
    assert(first_unseen(6, 20, 8) == 12);
    assert(first_unseen(0, 0x7fffffff, 16) == 0x7fffffef);
    assert(countdown(9, 3) == 6);
    assert(countdown(2, 3) == 0);
    assert(countdown(0, 3) == 0);
    assert(countdown(-1, 3) == -1);
}
