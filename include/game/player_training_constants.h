#ifndef GAME_PLAYER_TRAINING_CONSTANTS_H
#define GAME_PLAYER_TRAINING_CONSTANTS_H

// Training indices identified by their trigger and completion conditions.
enum e_player_training_type
{
#if defined(HALO3_64BIT)
    // ODST retail (0x8234ecd8 / 0x8234fcb8) has 38 training slots (0..37):
    // stealth/equipment/jump moved to 2..4, pda added at 22, health_recharge/depleted at 25..26,
    // and reload_secondary moved to 30.
    _player_training_flashlight = 0,
    _player_training_crouch = 1,
    _player_training_stealth = 2,
    _player_training_equipment = 3,
    _player_training_jump = 4,
    _player_training_look_left_and_right = 5,
    _player_training_unused_3 = 6,
    _player_training_vehicle_exit = 7,
    _player_training_activate_device_hold = 8,
    _player_training_enter_vehicle_hold = 9,
    _player_training_weapon_swap_hold = 10,
    _player_training_dual_wield_hold = 11,
    _player_training_fire_secondary_weapon = 12,
    _player_training_vehicle_look = 13,
    _player_training_vehicle_move = 14,
    _player_training_look = 15,
    _player_training_move = 16,
    _player_training_unzoom = 17,
    _player_training_weapon_kill = 18,
    _player_training_zoom = 19,
    _player_training_grenade_kill = 20,
    _player_training_headshot_kill = 21,
    _player_training_pda = 22,
    _player_training_assassination = 23,
    _player_training_vehicle_boarding = 24,
    _player_training_health_recharge = 25,
    _player_training_health_depleted = 26,
    _player_training_shield_recharge = 27,
    _player_training_shield_depleted = 28,
    _player_training_reload_primary_weapon = 29,
    _player_training_reload_secondary_weapon = 30,
    _player_training_warthog_slide = 31,
    _player_training_ghost_guns = 32,
    _player_training_banshee_boost = 33,
    _player_training_banshee_bomb = 34,
    _player_training_ghost_boost = 35,
    _player_training_vehicle_trick = 36,
    _player_training_voice_chat = 37,
    k_player_training_count = 38
#else
    _player_training_flashlight = 0,
    _player_training_crouch = 1,
    _player_training_look_left_and_right = 2,
    _player_training_unused_3 = 3,
    _player_training_vehicle_exit = 4,
    // Names below from the March 2007 debug map's player_training.obj string pool
    // (local/reference/h3-0308/halo3_cache_debug.map), cross-checked against each
    // training's trigger vehicle type and completion action flags.
    _player_training_activate_device_hold = 5,
    _player_training_enter_vehicle_hold = 6,
    _player_training_weapon_swap_hold = 7,
    _player_training_dual_wield_hold = 8,
    _player_training_fire_secondary_weapon = 9,
    _player_training_vehicle_look = 10,
    _player_training_vehicle_move = 11,
    _player_training_look = 12,
    _player_training_move = 13,
    _player_training_unzoom = 14,
    _player_training_weapon_kill = 15,
    _player_training_zoom = 16,
    _player_training_grenade_kill = 17,
    _player_training_headshot_kill = 18,
    _player_training_assassination = 19,
    _player_training_vehicle_boarding = 20,
    _player_training_shield_recharge = 21,
    _player_training_shield_depleted = 22,
    _player_training_reload_primary_weapon = 23,
    _player_training_warthog_slide = 24,
    _player_training_ghost_guns = 25,
    _player_training_banshee_boost = 26,
    _player_training_banshee_bomb = 27,
    _player_training_ghost_boost = 28,
    _player_training_vehicle_trick = 29,
    _player_training_voice_chat = 30,
    _player_training_stealth = 31,
    _player_training_equipment = 32,
    _player_training_jump = 33,
    _player_training_reload_secondary_weapon = 34,
    k_player_training_count = 35
#endif
};

#endif // GAME_PLAYER_TRAINING_CONSTANTS_H
