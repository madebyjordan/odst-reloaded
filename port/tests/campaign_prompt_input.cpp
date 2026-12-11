// Compile with the game C++ flags. The exit code is the first failed check.
#include "game/campaign_prompt_input.h"

#define CHECK(condition) do { if (!(condition)) return __LINE__; } while (0)

int main()
{
    using namespace campaign_prompt_input;
    struct {
        long game_mode, game_simulation;
        bool survival_mode_enabled, game_playback;
    } options = {};
    options.game_mode = 1;
    options.game_simulation = _game_simulation_local;
    CHECK(!synchronized(options));
    options.game_simulation = _game_simulation_synchronous_server;
    CHECK(synchronized(options));
    options.game_simulation = _game_simulation_synchronous_client;
    CHECK(synchronized(options));
    options.survival_mode_enabled = true;
    CHECK(!synchronized(options));
    options.survival_mode_enabled = false;
    options.game_playback = 1;
    CHECK(!synchronized(options));

    // The local aggregate can contain stale answers from either controller.
    // A new action replaces only those bits, on the host and on a remote client.
    constexpr unsigned long unrelated = 1u << 12;
    constexpr unsigned long accept = 1u << _odst_test_accept;
    constexpr unsigned long cancel = 1u << _odst_test_cancel;
    for (unsigned long input = 0; input < 16; ++input) {
        unsigned long flags = with_answers(unrelated | input_mask, input);
        CHECK(flags == (unrelated | (input & input_mask)));
        s_player_action_test_state host = {}, peer = {};
        host.arm_confirmation(accept | cancel);
        peer.arm_confirmation(accept | cancel);
        apply(host, flags);
        apply(peer, input);
        CHECK(host.latched == peer.latched && host.confirm == peer.confirm);
        CHECK(host.test(accept) == ((input & 4) != 0));
        CHECK(host.test(cancel) == ((input & 8) != 0));
        CHECK(host.confirm == (test_mask & ~host.latched));
        apply(host, 0);
        CHECK(host.latched == peer.latched);
        host.reset();
        apply(host, with_answers(flags, 0));
        CHECK(!host.test(accept | cancel));
    }
    return 0;
}
