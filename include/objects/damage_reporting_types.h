#ifndef OBJECTS_DAMAGE_REPORTING_TYPES_H
#define OBJECTS_DAMAGE_REPORTING_TYPES_H

// ODST cache damage reporting types.
enum e_damage_reporting_type
{
    _damage_reporting_type_unknown = 0,
    _damage_reporting_type_magnum_pistol = 5,
    _damage_reporting_type_smg = 9,

    // Weapon-streak categories counted by c_game_statborg::record_player_kill.
    _damage_reporting_type_13 = 13,
    _damage_reporting_type_sniper_rifle = 14,
    _damage_reporting_type_beam_rifle = 15,
    _damage_reporting_type_missile_launcher = 19,
    _damage_reporting_type_rocket_launcher = 20,
    _damage_reporting_type_spartan_laser = 21,
    _damage_reporting_type_flame_thrower = 23,
    _damage_reporting_type_25 = 25,
    _damage_reporting_type_firebomb_grenade = 30,

    // ODST inserts Shade Turret before the vehicle reporting types.
    _damage_reporting_type_shade_turret = 39,
    _damage_reporting_type_banshee,
    _damage_reporting_type_ghost,
    _damage_reporting_type_mongoose,
    _damage_reporting_type_scorpion,
    _damage_reporting_type_scorpion_gunner,
    _damage_reporting_type_spectre_driver,
    _damage_reporting_type_spectre_gunner,
    _damage_reporting_type_warthog_driver,
    _damage_reporting_type_warthog_gunner,
    _damage_reporting_type_warthog_gunner_gauss,
    _damage_reporting_type_wraith,
    _damage_reporting_type_wraith_antiinfantry,
    _damage_reporting_type_tank,
    _damage_reporting_type_chopper,
    _damage_reporting_type_hornet,
    _damage_reporting_type_mantis,
    _damage_reporting_type_mauler,
    _damage_reporting_type_sentinel_beam,
    _damage_reporting_type_sentinel_rpg,
    _damage_reporting_type_teleporter,
    _damage_reporting_type_proximity_mine,
    _damage_reporting_type_elephant_turret,

    k_damage_reporting_type_count
};

#endif // OBJECTS_DAMAGE_REPORTING_TYPES_H
