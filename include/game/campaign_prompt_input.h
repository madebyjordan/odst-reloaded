#ifndef GAME_CAMPAIGN_PROMPT_INPUT_H
#define GAME_CAMPAIGN_PROMPT_INPUT_H

#include "game/game_simulation_types.h"
#include "game/players_action_tests.h"

namespace campaign_prompt_input
{
    // The existing Halo 3 action-test word uses bits 2/3 for accept/cancel.
    constexpr unsigned long input_mask = (1u << 2) | (1u << 3);
    constexpr unsigned long test_mask = (1u << _odst_test_accept) | (1u << _odst_test_cancel);

    template<class Options>
    inline bool synchronized(const Options &options)
    {
        return options.game_mode == 1 && !options.survival_mode_enabled && !options.game_playback &&
            (options.game_simulation == _game_simulation_synchronous_server ||
             options.game_simulation == _game_simulation_synchronous_client);
    }

    inline unsigned long with_answers(unsigned long flags, unsigned long answers)
    {
        return (flags & ~input_mask) | (answers & input_mask);
    }

    inline void apply(s_player_action_test_state &tests, unsigned long input)
    {
        unsigned long answers = 0;
        if (input & (1u << 2)) answers |= 1u << _odst_test_accept;
        if (input & (1u << 3)) answers |= 1u << _odst_test_cancel;
        tests.confirm &= ~answers;
        tests.latched |= answers;
    }
}

#endif
