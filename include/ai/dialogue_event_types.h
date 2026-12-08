#ifndef AI_DIALOGUE_EVENT_TYPES_H
#define AI_DIALOGUE_EVENT_TYPES_H

// Event indices into the retail ODST adlg pattern ranges.
enum e_dialogue_event_type
{
    _dialogue_event_death = 1,
    _dialogue_event_death_headshot = 3,
    _dialogue_event_death_assassination = 4,
    _dialogue_event_vehicle_acceleration_stun = 37,
    _dialogue_event_enter_driver = 64,
    _dialogue_event_vehicle_greeting = 65,
    _dialogue_event_enter_gunner = 66,
    _dialogue_event_enter_passenger = 67,
    _dialogue_event_evict_driver = 69,
    _dialogue_event_evict_gunner = 70,
    _dialogue_event_evict_passenger = 71,
    _dialogue_event_curse = 85,
    _dialogue_event_threaten = 86,
    _dialogue_event_strike = 88,
    _dialogue_event_gloat = 90,
    _dialogue_event_player_look = 92,
    _dialogue_event_player_look_longtime = 93,
    _dialogue_event_rookie_look_buck = 94,
    _dialogue_event_rookie_look_dare = 95,
    _dialogue_event_buck_look_dutch = 96,
    _dialogue_event_buck_look_mickey = 97,
    _dialogue_event_buck_look_romeo = 98,
    _dialogue_event_dutch_look_mickey = 99,
    _dialogue_event_mickey_look_dutch = 100,
    _dialogue_event_romeo_look_buck = 101,
    _dialogue_event_weapon_trade_better = 105,
    _dialogue_event_weapon_trade_worse = 106,
    _dialogue_event_weapon_trade_equal = 107,
    _dialogue_event_betray = 108,
    _dialogue_event_forgive = 109,
    _dialogue_event_reanimate = 115,
    _dialogue_event_thank = 120,
    _dialogue_event_ok = 121,
    k_dialogue_event_type_count = 127
};

#endif // AI_DIALOGUE_EVENT_TYPES_H
