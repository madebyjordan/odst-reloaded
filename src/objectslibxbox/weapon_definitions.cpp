// objectslibxbox/weapon_definitions.obj: from the records 0x11a000
// @compiler xdk6130
// @flags /TP /O2 /Oc
#include "tag_files/tag_groups.h"
#include "game/game_globals.h"
#include "items/weapon_definitions.h"
#include "objects/weapon_first_person_interface_definition_types.h"

const weapon_first_person_interface_definition *weapon_definition_get_first_person_interface_by_character(
    const weapon_definition *definition, long character_type)
{
    const weapon_first_person_interface_definition *result = 0;
    long interface_index = 0;
    // ODST 0x822be040 selects the interface by model choice within the representation.
    if (global_game_globals && character_type >= 0 && character_type < global_game_globals->player_representations.count())
        interface_index = global_game_globals->player_representations[character_type].model_choice() == 1 ? 1 : 0;

    if (interface_index < definition->first_person_interfaces.count)
        result = (const weapon_first_person_interface_definition *)tag_block_get_element_with_size(
            &definition->first_person_interfaces, interface_index,
            sizeof(weapon_first_person_interface_definition));
    else if (definition->first_person_interfaces.count > 0)
        result = (const weapon_first_person_interface_definition *)tag_block_get_element_with_size(
            &definition->first_person_interfaces, 0,
            sizeof(weapon_first_person_interface_definition));
    return result;
}
