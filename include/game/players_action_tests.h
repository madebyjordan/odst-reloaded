#ifndef GAME_PLAYERS_ACTION_TESTS_H
#define GAME_PLAYERS_ACTION_TESTS_H

// ODST player_control_update_input_flags (0x8233ea88) accumulates input until a script resets it.
enum e_odst_action_test {
    _odst_test_action, _odst_test_accept, _odst_test_cancel, _odst_test_primary_trigger,
    _odst_test_grenade_trigger, _odst_test_melee, _odst_test_rotate_weapons, _odst_test_rotate_grenades,
    _odst_test_look_up, _odst_test_look_down, _odst_test_look_left, _odst_test_look_right,
    _odst_test_move_forward, _odst_test_move_backward, _odst_test_move_left, _odst_test_move_right,
    _odst_test_start, _odst_test_back, _odst_test_vision_trigger,
    _odst_test_skip = 21, _odst_test_dpad_left = 23, _odst_test_dpad_right, _odst_test_dpad_up, _odst_test_dpad_down,
    _odst_test_x = 28, _odst_test_y, _odst_test_left_shoulder, _odst_test_right_shoulder
};

struct s_player_action_test_state {
    unsigned long latched;
    unsigned long confirm;
    unsigned long consumed_keyboard;
    unsigned char locked;
    unsigned char held;
    unsigned char padding[2];

    void reset() { latched = locked = 0; }

    void arm_confirmation(unsigned long mask)
    {
        latched &= ~mask;
        confirm |= mask;
    }

    bool test(unsigned long mask)
    {
        // The three interaction tests also reserve that control until reset and release.
        unsigned long interaction = mask & 7;
        locked |= interaction;
        held |= interaction;
        return (latched & mask) != 0;
    }
};
static_assert(sizeof(s_player_action_test_state) == 0x10, "native player action-test slot");

enum { k_player_look_training_flag = 16 };

#endif
