#ifndef INTERFACE_CHUD_CHUD_DEFINITIONS_H
#define INTERFACE_CHUD_CHUD_DEFINITIONS_H

#include "cseries/cseries_types.h"
#include "tag_files/tag_types.h"
#include <stddef.h>

enum
{
    _chud_widget_text_font_full_screen_hud_message = 0,
    _chud_widget_text_font_split_screen_hud_message,
    _chud_widget_text_font_terminal,
    _chud_widget_text_font_body_text,
    _chud_widget_text_font_title,
    _chud_widget_text_font_super_large,
    _chud_widget_text_font_large_body_text,
    _chud_widget_text_font_english_body_text,
    _chud_widget_text_font_hud_number,
    _chud_widget_text_font_subtitle,
    _chud_widget_text_font_main_menu,
};

// ODST HudSound (chgd HudGlobal +0x80 block, 0x14): the cue mask and gain are followed by a block of per-biped
// sounds (BipedData, 0x14) that replaces Halo 3's spartan/elite pair. Retail chud_play_sound (0x82524180) walks the
// HudSound stride 0x14, picks a biped entry (default index 0) and plays the sound reference at +0x04 of it.
struct chud_sound_biped_reference
{
    signed char biped_type;
    unsigned char pad1[3];
    s_tag_reference sound;
};
struct chud_sound_reference
{
    long mask;
    float gain;
    long biped_count;
    TAG_POINTER(chud_sound_biped_reference) bipeds;
    long biped_definition;
};
typedef char chud_sound_biped_reference_size[(sizeof(chud_sound_biped_reference) == 0x14) ? 1 : -1];
typedef char chud_sound_biped_reference_sound_offset[(offsetof(chud_sound_biped_reference, sound) == 0x04) ? 1 : -1];
typedef char chud_sound_reference_size[(sizeof(chud_sound_reference) == 0x14) ? 1 : -1];
typedef char chud_sound_reference_gain_offset[(offsetof(chud_sound_reference, gain) == 0x04) ? 1 : -1];
typedef char chud_sound_reference_bipeds_offset[(offsetof(chud_sound_reference, biped_count) == 0x08) ? 1 : -1];

struct s_chud_widget_animation_entry
{
    unsigned short flags;
    short input;
    s_tag_reference animation;
};

struct s_chud_widget_animation_data
{
    s_chud_widget_animation_entry animations[6];
    long compute_type_duration_msec(long animation_index, bool looping);
};

typedef char chud_widget_animation_entry_size[(sizeof(s_chud_widget_animation_entry) == 20) ? 1 : -1];
typedef char chud_widget_animation_entry_animation_offset[(offsetof(s_chud_widget_animation_entry, animation) == 4) ? 1 : -1];
typedef char chud_widget_animation_data_size[(sizeof(s_chud_widget_animation_data) == 0x78) ? 1 : -1];

enum { _chud_impulse_lives_added = 0x200 };

// ODST chdt StateDatum (TagTool Halo3ODST 0x38). Retail widget_definition_should_be_active (0x82142578) tests the
// 18 activation words below against c_chud_update_user_data +0x404..+0x426 (ODST index k, skipping 14), the three
// weapon words against weapon_state +2/+4/+6, flashing at +0x30/+0x32 (0x82142b98), and hidden at +0x34/+0x36
// (0x82142d00). The two impulse masks are read at +0x20 and +0x28 (0x82142388, 0x82144308).
struct state
{
    unsigned short game_state_flags;            // 0x00 ODST active 0: solo, coop, survival, editor, theater
    unsigned short skin_flags;                  // 0x02 ODST active 1
    unsigned short pda_flags;                   // 0x04 ODST active 2: PDA active, PDA inactive, first person
    unsigned short game_team_flags;             // 0x06 ODST active 3
    unsigned short window_flags;                // 0x08 ODST active 4
    unsigned short game_engine_flags;           // 0x0a ODST active 5
    unsigned long unit_base_flags;              // 0x0c ODST active 6 (compared with a 16-bit word)
    unsigned short editor_flags;                // 0x10 ODST active 7
    unsigned short hindsight_flags;             // 0x12 ODST active 8
    unsigned short skull_flags;                 // 0x14 ODST active 9
    unsigned short survival_round_flags;        // 0x16 ODST active 10
    unsigned short survival_wave_flags;         // 0x18 ODST active 11
    unsigned short survival_lives_flags;        // 0x1a ODST active 12
    unsigned short survival_difficulty_flags;   // 0x1c ODST active 13
    unsigned short pad1e;
    unsigned short impulse_grenade_flags;       // 0x20 general kudos (ODST active 14 is never tested)
    unsigned short unit_zoom_flags;             // 0x22 ODST active 15
    unsigned short unit_inventory_flags;        // 0x24 ODST active 16
    unsigned short unit_general_flags;          // 0x26 ODST active 17
    unsigned short impulse_ammo_flags;          // 0x28 weapon kudos
    unsigned short weapon_active_flags[3];      // 0x2a weapon status, target, target B
    unsigned short flashing;                    // 0x30 player special
    unsigned short weaponFlashing;              // 0x32 weapon special
    unsigned short hide;                        // 0x34 inverse
    unsigned short not_hidden;                  // 0x36 shown while the PDA is up

    __forceinline unsigned long get_active_flags(long index) const
    {
        switch (index)
        {
        case 0: return game_state_flags;
        case 1: return skin_flags;
        case 2: return pda_flags;
        case 3: return game_team_flags;
        case 4: return window_flags;
        case 5: return game_engine_flags;
        case 6: return unit_base_flags;
        case 7: return editor_flags;
        case 8: return hindsight_flags;
        case 9: return skull_flags;
        case 10: return survival_round_flags;
        case 11: return survival_wave_flags;
        case 12: return survival_lives_flags;
        case 13: return survival_difficulty_flags;
        case 15: return unit_zoom_flags;
        case 16: return unit_inventory_flags;
        case 17: return unit_general_flags;
        }
        return 0;
    }
};
enum { k_chud_odst_active_flag_count = 18 };
typedef char chud_state_size[(sizeof(state) == 0x38) ? 1 : -1];
typedef char chud_state_unit_base_offset[(offsetof(state, unit_base_flags) == 0x0c) ? 1 : -1];
typedef char chud_state_editor_offset[(offsetof(state, editor_flags) == 0x10) ? 1 : -1];
typedef char chud_state_survival_difficulty_offset[(offsetof(state, survival_difficulty_flags) == 0x1c) ? 1 : -1];
typedef char chud_state_impulse_grenade_offset[(offsetof(state, impulse_grenade_flags) == 0x20) ? 1 : -1];
typedef char chud_state_unit_general_offset[(offsetof(state, unit_general_flags) == 0x26) ? 1 : -1];
typedef char chud_state_impulse_ammo_offset[(offsetof(state, impulse_ammo_flags) == 0x28) ? 1 : -1];
typedef char chud_state_weapon_offset[(offsetof(state, weapon_active_flags) == 0x2a) ? 1 : -1];
typedef char chud_state_flashing_offset[(offsetof(state, flashing) == 0x30) ? 1 : -1];
typedef char chud_state_hide_offset[(offsetof(state, hide) == 0x34) ? 1 : -1];
typedef char chud_state_not_hidden_offset[(offsetof(state, not_hidden) == 0x36) ? 1 : -1];

// ODST chdt PlacementDatum (0x1c, unchanged) and RenderDatum (0x48, Halo 3 0x40 plus a trailing scissor rectangle)
// are declared in chud_draw_types.h as s_chud_widget_placement_data and s_chud_widget_render_data.

struct s_chud_widget_base
{
    string_id name;
    short scripting_class;
    unsigned char flags;
    unsigned char anchor;
    c_typed_tag_block<state> states;
    s_tag_block placement;
    s_tag_block animations;
    s_tag_block render_data;

    long compute_state_duration_msec(long state, bool looping);
};

typedef char chud_widget_base_size[(sizeof(s_chud_widget_base) == 0x38) ? 1 : -1];
typedef char chud_widget_base_animation_offset[(offsetof(s_chud_widget_base, animations) == 0x20) ? 1 : -1];

// ODST bitmap widget flags insert SpriteFromSurvivalRounds (6) and AutoPermuteExternalInput0/1 (7, 8) before the
// Halo 3 emblem bits; the Halo 3 bits 6..11 move to 9..14. get_flags() returns the Halo 3 numbering the native draw
// code tests; ODST-only bits are dropped.
struct s_chud_bitmap_widget
{
    s_chud_widget_base base;
    long runtime_index;
    unsigned short odst_flags;
    unsigned short pad3e;
    s_tag_reference bitmap;
    signed char sequence_index;

    __forceinline unsigned short get_flags() const
    {
        return (unsigned short)((odst_flags & 0x3f) | ((odst_flags >> 3) & 0xfc0));
    }
};
// ODST text widget (0x48): 32-bit text flags at +0x3c, font at +0x40, input string at +0x44. The ODST text flags
// insert Decimal1Digit (5) and CenterHorizontally (16) and append OnlyAxesLocal (18). get_flags() returns the Halo 3
// numbering (bits 0..15) the native string formatter tests.
struct s_chud_text_widget
{
    s_chud_widget_base base;
    long runtime_index;
    unsigned long odst_flags;
    short font;
    short pad42;
    long string_id;

    __forceinline unsigned short get_flags() const
    {
        return (unsigned short)((odst_flags & 0x1f) | ((odst_flags >> 1) & 0x7fe0) | ((odst_flags >> 2) & 0x8000));
    }
    __forceinline bool decimal_1_digit() const { return (odst_flags & (1 << 5)) != 0; }
    __forceinline bool center_horizontally() const { return (odst_flags & (1 << 16)) != 0; }
};
struct s_chud_widget_collection {
 string_id name; short scripting_class; unsigned char flags; unsigned char anchor; c_typed_tag_block<state> states;
 s_tag_block placement; s_tag_block animations; s_tag_block render_data;
 long bitmap_widget_count; TAG_POINTER(s_chud_bitmap_widget) bitmap_widgets; long bitmap_widget_definition;
 long text_widget_count; TAG_POINTER(s_chud_text_widget) text_widgets; long text_widget_definition;
 __forceinline s_chud_widget_base *get_widget_by_index(long index) {
  if (index < bitmap_widget_count)
   return &bitmap_widgets[index].base;
  return &text_widgets[index - bitmap_widget_count].base;
 }
 __forceinline long get_widget_count() { return bitmap_widget_count + text_widget_count; }
 __forceinline long get_widget_runtime_index(long index) {
  if (index < bitmap_widget_count)
   return bitmap_widgets[index].runtime_index;
  return text_widgets[index - bitmap_widget_count].runtime_index;
 }
};

struct s_chud_definition
{
    long widget_collection_count;
    TAG_POINTER(s_chud_widget_collection) widget_collections;
    long widget_collection_definition;
    long rounds_loaded_warning;
    long rounds_total_warning;
    long age_warning;
};
typedef char chud_definition_loaded_warning_offset[(offsetof(s_chud_definition, rounds_loaded_warning) == 0xc) ? 1 : -1];
typedef char chud_definition_total_warning_offset[(offsetof(s_chud_definition, rounds_total_warning) == 0x10) ? 1 : -1];
typedef char chud_definition_age_warning_offset[(offsetof(s_chud_definition, age_warning) == 0x14) ? 1 : -1];

typedef char chud_bitmap_widget_flags_offset[(offsetof(s_chud_bitmap_widget, odst_flags) == 0x3c) ? 1 : -1];
typedef char chud_bitmap_widget_bitmap_offset[(offsetof(s_chud_bitmap_widget, bitmap) == 0x40) ? 1 : -1];
typedef char chud_bitmap_widget_sequence_offset[(offsetof(s_chud_bitmap_widget, sequence_index) == 0x50) ? 1 : -1];
typedef char chud_bitmap_widget_size[(sizeof(s_chud_bitmap_widget) == 0x54) ? 1 : -1];
typedef char chud_text_widget_flags_offset[(offsetof(s_chud_text_widget, odst_flags) == 0x3c) ? 1 : -1];
typedef char chud_text_widget_font_offset[(offsetof(s_chud_text_widget, font) == 0x40) ? 1 : -1];
typedef char chud_text_widget_string_offset[(offsetof(s_chud_text_widget, string_id) == 0x44) ? 1 : -1];
typedef char chud_text_widget_size[(sizeof(s_chud_text_widget) == 0x48) ? 1 : -1];
typedef char chud_widget_collection_size[(sizeof(s_chud_widget_collection) == 0x50) ? 1 : -1];
typedef char chud_widget_collection_bitmaps_offset[(offsetof(s_chud_widget_collection, bitmap_widget_count) == 0x38) ? 1 : -1];
typedef char chud_widget_collection_texts_offset[(offsetof(s_chud_widget_collection, text_widget_count) == 0x44) ? 1 : -1];

// Animation channels occupy seven tag blocks, followed by the period.
// March 836a63f8 returns the unsigned period at +0x58 without any local variables.
struct s_chud_animation_definition
{
    unsigned short flags;
    unsigned short pad2;
    s_tag_block position;
    s_tag_block rotation;
    s_tag_block scale;
    s_tag_block unused;
    s_tag_block scalar;
    s_tag_block scalar_zero;
    s_tag_block texture;
    unsigned long period_msec;

    unsigned long get_period_msec() { return period_msec; }
};

typedef char chud_animation_definition_size[(sizeof(s_chud_animation_definition) == 0x5c) ? 1 : -1];
typedef char chud_animation_definition_period_offset[(offsetof(s_chud_animation_definition, period_msec) == 0x58) ? 1 : -1];

// Functions defined in src/interfacelibxbox/chud_definitions.cpp that other units call.

extern "C" void chud_animation_interpolate_reals(const float *a, const float *b, float t, float *out, long count);

#endif // INTERFACE_CHUD_CHUD_DEFINITIONS_H
