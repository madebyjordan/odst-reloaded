#ifndef GAME_GAME_GLOBALS_H
#define GAME_GAME_GLOBALS_H

#include <stddef.h>

#include "game/game_types.h"
#include "game/materials.h"
#include "math/real_math_types.h"

#include "ai/ai_globals_definition.h"
#include "tag_files/tag_groups.h"
#include "tag_files/tag_types.h"
#include "text/language_pack.h"

struct sound_globals_reference;
struct s_player_control_constants;

// Default camera track for units without an assigned track.
struct s_game_globals_camera
{
    s_tag_reference default_unit_camera_track;
};

struct s_grenade_definition
{
    short maximum_count;
    s_tag_reference throwing_effect;
    char reserved[0x10];
    s_tag_reference equipment;
    s_tag_reference projectile;
};

typedef char grenade_definition_size[(sizeof(s_grenade_definition) == 0x44) ? 1 : -1];
typedef char grenade_definition_maximum_count_offset[(offsetof(s_grenade_definition, maximum_count) == 0) ? 1 : -1];
typedef char grenade_definition_effect_offset[((offsetof(s_grenade_definition, throwing_effect) + offsetof(s_tag_reference, index)) == 0x10) ? 1 : -1];
typedef char grenade_definition_item_offset[((offsetof(s_grenade_definition, equipment) + offsetof(s_tag_reference, index)) == 0x30) ? 1 : -1];
typedef char grenade_definition_projectile_offset[((offsetof(s_grenade_definition, projectile) + offsetof(s_tag_reference, index)) == 0x40) ? 1 : -1];
struct s_player_information_definition;
struct s_player_representation
{
    signed char model_choice() const { return (signed char)(flags >> 24); }
    unsigned char representation_kind() const { return (unsigned char)(flags >> 16); }

    long name;
    unsigned long flags; // matg swaps this word. Model choice and representation kind occupy the high bytes.
    s_tag_reference first_person_hands;
    s_tag_reference first_person_body;
    s_tag_reference third_person_unit;
    long third_person_variant;
    s_tag_reference binoculars_zoom_in_sound;
    s_tag_reference binoculars_zoom_out_sound;
    s_tag_reference combat_dialogue;
};
static_assert(sizeof(s_player_representation) == 0x6c, "ODST player representation");
static_assert(offsetof(s_player_representation, name) == 0, "campaign representation name");
static_assert(offsetof(s_player_representation, flags) == 4, "model and representation kind");
static_assert(offsetof(s_player_representation, first_person_hands) == 8, "hands");
static_assert(offsetof(s_player_representation, third_person_unit) + offsetof(s_tag_reference, index) == 0x34, "unit tag index");
static_assert(offsetof(s_player_representation, third_person_variant) == 0x38, "variant");
static_assert(offsetof(s_player_representation, combat_dialogue) == 0x5c, "combat dialogue");
struct s_global_material_definition;
struct s_campaign_metagame_definition;
// Cinematic lens settings. ODST grew the matg cinematics element from 0x14 to 0x18 (TagTool CinematicSkipUiUpTime).
struct s_game_globals_cinematic_camera
{
    s_tag_reference cinematic_anchor;
    float aperture;
    float cinematic_skip_ui_up_time; // ODST
};
static_assert(sizeof(s_game_globals_cinematic_camera) == 0x18, "ODST matg CinematicsGlobals is 0x18 bytes");
static_assert(offsetof(s_game_globals_cinematic_camera, aperture) == 0x10, "matg cinematics aperture");

struct s_damage_globals_definition
{
    s_tag_reference large_island_cull_effect;
};
typedef char damage_globals_cull_effect_index_offset[
    (offsetof(s_damage_globals_definition, large_island_cull_effect)
        + offsetof(s_tag_reference, index) == 0x0c) ? 1 : -1];

// Global game tag settings.
struct s_game_globals {
    char pad_000[0xac];
    long language; // Cache language index, validated by its readers.
    c_typed_tag_block<s_damage_globals_definition> damage_globals;
    c_typed_tag_block<sound_globals_reference> sound_globals;  // (64-byte elements)
    s_tag_block ai_globals_unused;                          // the Halo 3 ai_globals block: empty in ODST maps
    s_tag_reference ai_globals_ref;                         // ODST 0xd4: the 'aigl' tag that replaces the block
    s_tag_block damage_tables;                              // damage_armor_table_lookup, +0xd4
    s_tag_block unused;
    c_typed_tag_block<s_tag_reference> sounds;
    c_typed_tag_block<s_game_globals_camera> camera;      // following_camera reads element 0
    c_typed_tag_block<s_player_control_constants> player_control;  // (132-byte elements)
    s_tag_block difficulty;                                 // (644-byte elements)
    c_typed_tag_block<s_grenade_definition> grenades;       // (68-byte elements)
    s_tag_block unused_grenade_block;
    s_tag_block interface_tags;
    c_typed_tag_block<s_tag_reference> cheat_weapons;
    c_typed_tag_block<s_tag_reference> cheat_powerups;
    c_typed_tag_block<s_player_information_definition> player_information;  // (388-byte elements)
    c_typed_tag_block<s_player_representation> player_representations;
    s_tag_block odst_block_180;                             // ODST 0x180: new block (unnamed in the ODST plugin)
    s_tag_block falling_damage;                             // (120-byte elements)
    s_tag_block shield_boost;                               // ODST 0x198
    union {
        c_typed_tag_block<s_global_material_definition> materials;
        long material_count;
    };
    c_typed_tag_block<real_rgb_color> player_colors;
    union {
        s_tag_reference multiplayer_globals;
        struct {
            unsigned long multiplayer_globals_group_tag;
            TAG_POINTER(const char) multiplayer_globals_name;
            long multiplayer_globals_name_length;
            long multiplayer_globals_index;
        };
    };
    s_tag_reference survival_globals;                       // ODST 0x1cc: 'smdt'
    c_typed_tag_block<s_game_globals_cinematic_camera> cinematic_camera;
    c_typed_tag_block<s_campaign_metagame_definition> campaign_metagame;
    c_language_pack language_packs[12];                     // one per e_language
    s_tag_reference rasterizer_globals_ref;
    s_tag_reference camera_fx;
    s_tag_reference default_wind;
    s_tag_reference breakable_surface_damage;
    s_tag_reference collision_damage;
    long water_material_name;
    c_global_material_type water_material_type;
    s_tag_reference particle_system_limits;                 // (the plugins' "effect globals")
    s_tag_reference game_progression_globals;               // ODST 0x58c: 'gpdt'
    s_tag_reference game_achievements;                      // ODST 0x59c
};

// ODST layout (0x5ac): Assembly ODST/matg.xml and TagTool Globals (local/odst/p1-maps), checked against the PE for the
// rasterizer globals index (scenario_tags_load, ODST 0x822f90bc: lwz r10,0x530(r11)), interface tags (0x144,
// 0x820998d4), sound globals (0xbc) and player representations (0x174) (local/odst/p1_maps_report.md).
typedef char game_globals_ai_globals_ref_offset[(offsetof(s_game_globals, ai_globals_ref) == 0xd4) ? 1 : -1];
typedef char game_globals_shield_boost_offset[(offsetof(s_game_globals, shield_boost) == 0x198) ? 1 : -1];
typedef char game_globals_survival_globals_offset[(offsetof(s_game_globals, survival_globals) == 0x1cc) ? 1 : -1];
typedef char game_globals_progression_offset[(offsetof(s_game_globals, game_progression_globals) == 0x58c) ? 1 : -1];
typedef char game_globals_sounds_offset[(offsetof(s_game_globals, sounds) == 0xfc) ? 1 : -1];
typedef char game_globals_cheat_weapons_offset[(offsetof(s_game_globals, cheat_weapons) == 0x150) ? 1 : -1];
typedef char game_globals_cheat_powerups_offset[(offsetof(s_game_globals, cheat_powerups) == 0x15c) ? 1 : -1];
typedef char game_globals_default_wind_offset[(offsetof(s_game_globals, default_wind) == 0x544) ? 1 : -1];
typedef char game_globals_water_material_name_offset[(offsetof(s_game_globals, water_material_name) == 0x574) ? 1 : -1];

typedef char game_globals_particle_limits_offset[(offsetof(s_game_globals, particle_system_limits) == 0x57c) ? 1 : -1];
typedef char game_globals_camera_fx_offset[(offsetof(s_game_globals, camera_fx) == 0x534) ? 1 : -1];

typedef char game_globals_breakable_damage_offset[(offsetof(s_game_globals, breakable_surface_damage) == 0x554) ? 1 : -1];
typedef char game_globals_collision_damage_offset[(offsetof(s_game_globals, collision_damage) == 0x564) ? 1 : -1];

typedef char game_globals_damage_globals_offset[(offsetof(s_game_globals, damage_globals) == 0xb0) ? 1 : -1];

typedef char game_globals_off_language[(offsetof(s_game_globals, language) == 0xac) ? 1 : -1];
typedef char game_globals_off_sound_globals[(offsetof(s_game_globals, sound_globals) == 0xbc) ? 1 : -1];
typedef char game_globals_off_ai_globals[(offsetof(s_game_globals, ai_globals_unused) == 0xc8) ? 1 : -1];
typedef char game_globals_off_camera[(offsetof(s_game_globals, camera) == 0x108) ? 1 : -1];
typedef char game_globals_off_player_control[(offsetof(s_game_globals, player_control) == 0x114) ? 1 : -1];
typedef char game_globals_off_damage_tables[(offsetof(s_game_globals, damage_tables) == 0xe4) ? 1 : -1];

typedef char game_globals_off_difficulty[(offsetof(s_game_globals, difficulty) == 0x120) ? 1 : -1];
typedef char game_globals_off_grenades[(offsetof(s_game_globals, grenades) == 0x12c) ? 1 : -1];
typedef char game_globals_off_interface_tags[(offsetof(s_game_globals, interface_tags) == 0x144) ? 1 : -1];
typedef char game_globals_off_player_information[(offsetof(s_game_globals, player_information) == 0x168) ? 1 : -1];
typedef char game_globals_off_player_representations[(offsetof(s_game_globals, player_representations) == 0x174) ? 1 : -1];
typedef char game_globals_off_falling_damage[(offsetof(s_game_globals, falling_damage) == 0x18c) ? 1 : -1];
typedef char game_globals_off_materials[(offsetof(s_game_globals, materials) == 0x1a4) ? 1 : -1];
typedef char game_globals_off_mp_globals[(offsetof(s_game_globals, multiplayer_globals) == 0x1bc) ? 1 : -1];
typedef char game_globals_off_mp_globals_idx[(offsetof(s_game_globals, multiplayer_globals_index) == 0x1c8) ? 1 : -1];
typedef char game_globals_off_campaign_metagame[(offsetof(s_game_globals, campaign_metagame) == 0x1e8) ? 1 : -1];
typedef char game_globals_off_cinematic_camera[(offsetof(s_game_globals, cinematic_camera) == 0x1dc) ? 1 : -1];
typedef char game_globals_off_language_packs[(sizeof(void *) != 4 || (offsetof(s_game_globals, language_packs) == 0x1f4)) ? 1 : -1];
typedef char game_globals_off_rast_idx[(sizeof(void *) != 4
    || ((offsetof(s_game_globals, rasterizer_globals_ref) + offsetof(s_tag_reference, index)) == 0x530)) ? 1 : -1];
typedef char game_globals_size[(sizeof(void *) != 4 || (sizeof(s_game_globals) == 0x5ac)) ? 1 : -1];


// Functions defined in src/blamlibxbox/game_globals.cpp that other units call.

float game_difficulty_get_value_by_difficulty(short value_type, short difficulty);
long game_get_grenade_type_index_from_item_defintion(long item_definition_index);
float game_difficulty_get_value(short value_type);
float game_difficulty_get_team_value(short value_type, e_game_team team);
extern "C" int game_get_player_character_type(long player_index);

extern "C" {
extern const short k_game_difficulty_friendly_remap[];
}

extern s_game_globals *global_game_globals;

// ODST AI globals: element 0 of the 'aigl' tag referenced at matg +0xd4, or null. Every retail reader (26 of them, e.g.
// ai_dialogue_globals_get 0x820bc4c8) does this lookup inline: lwz 0xe0(matg) != -1, the tag instance address is not
// null, the block count is > 0, then the block address.
inline s_ai_globals_definition *game_globals_get_ai_globals(const s_game_globals *globals)
{
    if (!globals || globals->ai_globals_ref.index == -1)
        return 0;
    c_typed_tag_block<s_ai_globals_definition> *block =
        TAG_GET('aigl', c_typed_tag_block<s_ai_globals_definition>, globals->ai_globals_ref.index);
    if (!block || block->count() <= 0)
        return 0;
    return block->begin();
}

// game_globals.obj (March 2007 build); ODST squad_update_style 0x824d4ad0 reads the aigl styles (+0xe8/+0xec).
inline long game_globals_get_style_index(s_game_globals *globals, long index)
{
    s_ai_globals_definition *ai_globals = game_globals_get_ai_globals(globals);
    if (ai_globals && index >= 0 && index < ai_globals->styles.count())
        return ai_globals->styles.begin()[index].index;
    return -1;
}

typedef char game_globals_player_colors_offset[(offsetof(s_game_globals, player_colors) == 0x1b0) ? 1 : -1];
#endif // GAME_GAME_GLOBALS_H
