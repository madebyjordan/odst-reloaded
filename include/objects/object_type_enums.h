#ifndef OBJECTS_OBJECT_TYPE_ENUMS_H
#define OBJECTS_OBJECT_TYPE_ENUMS_H

enum e_object_type {
    _object_type_none = -1,
    _object_type_first = 0,
    _object_type_biped = 0,
    _object_type_vehicle = 1,
    _object_type_weapon = 2,
    _object_type_equipment = 3,
    _object_type_terminal = 4,
    _object_type_projectile = 5,
    _object_type_scenery = 6,
    _object_type_machine = 7,
    _object_type_control = 8,
    _object_type_sound_scenery = 9,
    _object_type_crate = 10,
    _object_type_creature = 11,
    _object_type_giant = 12,
    _object_type_effect_scenery = 13,
    // Existing network and map-variant arrays contain fourteen native types.
    k_object_type_count = 14,
    // Keep their masks and callback indices stable. ODST tags put argd at 4.
    _object_type_arg_device = 14,
    k_odst_object_type_count = 15
};

enum { k_maximum_scenario_object_placements = 6368 };

inline e_object_type object_type_from_odst(long type)
{
    if ((unsigned long)type >= k_odst_object_type_count)
        return _object_type_none;
    if (type == 4)
        return _object_type_arg_device;
    return (e_object_type)(type > 4 ? type - 1 : type);
}

template<typename Storage> struct c_odst_tag_object_type
{
    Storage value;
    operator e_object_type() const { return object_type_from_odst(value); }
};

#endif // OBJECTS_OBJECT_TYPE_ENUMS_H
