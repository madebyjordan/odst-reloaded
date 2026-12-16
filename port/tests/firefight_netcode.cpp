// Standalone host selection checks. The exit code is the first failed line.
#include "networking/firefight_netcode_setting.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

struct test_membership {
    struct peer {
        struct {
            struct {
                unsigned long bits;
                unsigned long get_unsafe() const { return bits; }
            } status_flags;
        } properties;
    } peers[4];
    // Sparse membership with the host in slot 1.
    long get_first_peer() const { return 1; }
    long get_next_peer(long index) const { return index == 1 ? 3 : -1; }
    long local_peer_index() const { return 1; }
    const peer *get_peer(long index) const { return &peers[index]; }
};

int main()
{
    test_membership lobby = {};
    unsigned long missing = firefight_missing_support(&lobby);
    CHECK(missing == 8);
    CHECK(firefight_wait_for_support(true, missing, 0));
    CHECK(firefight_wait_for_support(true, missing, 1499));
    CHECK(!firefight_wait_for_support(true, missing, 1500));
    CHECK(firefight_protocol(true, missing) == _network_game_simulation_protocol_synchronous);

    // A late remote update is enough even while the host's own status is still zero.
    lobby.peers[3].properties.status_flags.bits = 1UL << k_firefight_predicted_peer_status_bit;
    missing = firefight_missing_support(&lobby);
    CHECK(missing == 0);
    CHECK(!firefight_wait_for_support(true, missing, 500));
    CHECK(firefight_protocol(true, missing) == _network_game_simulation_protocol_distributed);

    // Original must take effect immediately even when all machines support prediction.
    CHECK(firefight_protocol(false, missing) == _network_game_simulation_protocol_synchronous);
    test_membership fresh = {};
    CHECK(!firefight_wait_for_support(false, firefight_missing_support(&fresh), 0));
    CHECK(firefight_protocol(false, firefight_missing_support(&fresh)) == _network_game_simulation_protocol_synchronous);
    return 0;
}
