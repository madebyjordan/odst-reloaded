// objectslibxbox/model_customization.obj: from the records 0x354d48 0x354de0
// @flags /TP /O2 /Oc
#include "tag_files/tag_types.h"
#include "game/game_globals.h"
#include "objects/model_customization.h"
#include "game/game_engine_survival.h"
#include "cache/cache_files.h"
#include "scenario/scenario.h"
// @address 0x354d48 ?get_multiplayer_customized_model_character@@YAPAUs_multiplayer_customized_model_character@@W4e_player_model_choice@@@Z
// @address 0x354de0 ?model_customization_get_overrides_for_placement@@YAXPBUs_player_appearance@@PAUobject_placement_data@@@Z

#include "interface/player_model_choice.h"
#include "objects/model_customization_types.h"
#include "game/player_configuration.h"
#include "tag_files/tag_groups.h"
#include "objects/object_placement.h"
#include "objects/emblems.h"
#include "game/game_state_accessors.h"
#include "interface/user_interface_utilities.h"

s_multiplayer_customized_model_character *get_multiplayer_customized_model_character(e_player_model_choice player_model_choice)
{
    if (!global_game_globals || global_game_globals->survival_globals.index == NONE)
        return NULL;
    const s_survival_globals_definition *survival = TAG_TRY_AND_GET(
        'smdt', s_survival_globals_definition, global_game_globals->survival_globals.index);
    if (!survival)
        return NULL;

    const long character_name = player_model_choice == spartan ? 197 : 198;
    const s_tag_block &characters = survival->armor_customizations;
    for (long i = 0; i < characters.count; ++i)
    {
        s_multiplayer_customized_model_character *character =
            TAG_BLOCK_GET_ELEMENT(&characters, i, s_multiplayer_customized_model_character);
        if (character->name == character_name)
            return character;
    }
    return NULL;
}

void model_customization_get_overrides_for_placement(struct s_player_appearance const * _sym_p0, struct object_placement_data * _sym_p1)
{
    if (game_is_ui_shell() && _sym_p1->scenario_datum_index != NONE)
    {
        const long object_index = _sym_p1->object_identifier.find_object_index();
        if (object_index != NONE)
        {
            const bool default_preview = object_index == user_interface_find_menu_character(_sym_p0, NONE);
            emblems_set_unit_preview(object_index, _sym_p0->emblem, default_preview);
        }
    }

    s_multiplayer_customized_model_character *model = get_multiplayer_customized_model_character((e_player_model_choice)_sym_p0->player_model_choice);
    if (model && _sym_p0->player_model_choice >= 0 && (unsigned long)_sym_p0->player_model_choice < 2) {
        const unsigned char *choices = _sym_p0->model_permutations[_sym_p0->player_model_choice];
        for (long region_index = 0; region_index < 4; ++region_index) {
            s_multiplayer_customized_model_region *region_data = &model->regions[region_index];
            if (choices[region_index] < region_data->permutations.count()) {
                s_multiplayer_customized_model_permutation *choice = &region_data->permutations[choices[region_index]];
                for (long i = 0; i < choice->overrides.count(); ++i) {
                    s_object_region_permutation *override_data = &choice->overrides[i];
                    _sym_p1->region_permutations[_sym_p1->region_permutation_count].region_name = override_data->region_name;
                    _sym_p1->region_permutations[_sym_p1->region_permutation_count].permutation_name = override_data->permutation_name;
                    ++_sym_p1->region_permutation_count;
                }
            }
        }
    }
}
