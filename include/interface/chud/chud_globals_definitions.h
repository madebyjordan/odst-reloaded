#ifndef INTERFACE_CHUD_CHUD_GLOBALS_DEFINITIONS_H
#define INTERFACE_CHUD_CHUD_GLOBALS_DEFINITIONS_H

#include "tag_files/tag_types.h"
#include "interface/chud_draw_globals.h"
#include "math/function_definitions.h"
#include <stddef.h>

// ODST chgd HudGlobal.HudAttribute (TagTool Halo3ODST 0x130, Halo 3 0x60). Halo 3's warp field of view, amount and
// depth are replaced by nine curve points and a set of warp coefficients that the ODST curved HUD constructor
// (0x821706c0) reads at +0x4c..+0x90; virtual size, motion sensor and safe-frame values follow at +0x94..+0xb8
// (0x8216fa08), then four damage-border effects and the message/medal layout. chud_get_layout_entry translates an
// entry to the Halo 3 s_chud_curvature_info that the draw globals and the curved HUD constructor consume.
struct s_chud_hud_attribute
{
    long resolution_flags;                      // 0x000
    real_point2d curve_points[9];               // 0x004 authored 3x3 control grid (left/middle/right x bottom/middle/top)
    // 0x04c biquadratic warp, x and y: term 3a + b multiplies u^(2-a) v^(2-b) (ODST 0x821706c0, 0x82517720).
    // Evaluating it at u, v in {-1, 0, 1} reproduces curve_points.
    real_point2d warp_coefficients[9];
    long virtual_width;                         // 0x094
    long virtual_height;                        // 0x098
    real_point2d motion_sensor_origin;          // 0x09c
    float motion_sensor_radius;                 // 0x0a4
    float blip_radius;                          // 0x0a8
    real_vector2d global_safe_frame;            // 0x0ac
    real_vector2d safe_frame_ding;              // 0x0b4
    s_tag_reference damage_border_health_effect;                // 0x0bc
    s_tag_reference third_person_damage_border_health_effect;   // 0x0cc
    s_tag_reference damage_border_shield_effect;                // 0x0dc
    s_tag_reference third_person_damage_border_shield_effect;   // 0x0ec
    float notification_offset_x;                // 0x0fc
    float notification_offset_y;                // 0x100
    float state_left_right_offset_y;            // 0x104
    float message_anchor_vertical_offset;       // 0x108
    float state_message_vertical_offset;        // 0x10c
    float medal_scale;                          // 0x110
    float medal_width;                          // 0x114
    float state_message_scale;                  // 0x118
    float message_scale;                        // 0x11c
    float message_height;                       // 0x120
    long message_count_delta;                   // 0x124
    float prompt_offset_y;                      // 0x128
    float prompt_offset_x;                      // 0x12c
};
typedef char chud_hud_attribute_size[(sizeof(s_chud_hud_attribute) == 0x130) ? 1 : -1];
typedef char chud_hud_attribute_warp_offset[(offsetof(s_chud_hud_attribute, warp_coefficients) == 0x4c) ? 1 : -1];
typedef char chud_hud_attribute_virtual_width_offset[(offsetof(s_chud_hud_attribute, virtual_width) == 0x94) ? 1 : -1];
typedef char chud_hud_attribute_origin_offset[(offsetof(s_chud_hud_attribute, motion_sensor_origin) == 0x9c) ? 1 : -1];
typedef char chud_hud_attribute_safe_frame_offset[(offsetof(s_chud_hud_attribute, global_safe_frame) == 0xac) ? 1 : -1];
typedef char chud_hud_attribute_ding_offset[(offsetof(s_chud_hud_attribute, safe_frame_ding) == 0xb4) ? 1 : -1];
typedef char chud_hud_attribute_effects_offset[(offsetof(s_chud_hud_attribute, damage_border_health_effect) == 0xbc) ? 1 : -1];
static_assert(offsetof(s_chud_hud_attribute, damage_border_health_effect) + offsetof(s_tag_reference, index) == 0xc8 &&
    offsetof(s_chud_hud_attribute, third_person_damage_border_health_effect) + offsetof(s_tag_reference, index) == 0xd8 &&
    offsetof(s_chud_hud_attribute, damage_border_shield_effect) + offsetof(s_tag_reference, index) == 0xe8 &&
    offsetof(s_chud_hud_attribute, third_person_damage_border_shield_effect) + offsetof(s_tag_reference, index) == 0xf8,
    "ODST 0x8251cda8 and 0x8251ce70 damage bitmap indices");
typedef char chud_hud_attribute_notification_offset[(offsetof(s_chud_hud_attribute, notification_offset_y) == 0x100) ? 1 : -1];
typedef char chud_hud_attribute_count_offset[(offsetof(s_chud_hud_attribute, message_count_delta) == 0x124) ? 1 : -1];

struct chud_table_row
{
    long key;
    long colors[28];
    long entry_count;
    TAG_POINTER(s_chud_hud_attribute) entries;  // 0x78, stride 0x130 (0x82141ac0)
    long entries_definition;
    s_tag_block sounds;                         // chud_sound_reference (ODST HudSound 0x14)
    s_tag_reference equipment_pickup_sound;
    s_tag_reference grenade_pickup_sounds[4];
    s_tag_reference curvature_bitmap;
    s_tag_reference curvature_vertex_bitmap;
    s_tag_reference navpoint_arrow_bitmap;
    // ODST (TagTool ChudGlobalsDefinition.HudGlobal, Halo3ODST 0x23c): directional arrow display time, cutoff angle
    // and scale; survival and second metagame scoreboard HUDs after the first two interface references; the grenade
    // schematics offset before the grenade anchor offset. HudAttribute entries are s_chud_hud_attribute (0x130)
    // and HudSound entries chud_sound_reference (0x14).
    float directional_arrow_display_time;
    float directional_cutoff_angle;
    float directional_arrow_scale;
    s_tag_reference navpoint_bitmap;
    s_tag_reference interface_references[2];
    s_tag_reference survival_hud;
    s_tag_reference metagame_scoreboard_hud2;
    s_tag_reference interface_references_tail[2];
    s_tag_reference string_list;
    s_tag_reference medal_bitmap;
    s_tag_block medals;
    s_tag_reference medal_animation;
    s_tag_reference cortana_channel;
    s_tag_reference test_bitmap1;
    s_tag_reference test_bitmap2;
    s_tag_reference damage_flash_effect;
    s_tag_reference damage_flash_sound;
    float grenade_schematics_offset[2];
    float grenade_anchor_offset;
    float no_secondary_weapon_value;
    float alternate_value;
    float secondary_weapon_value;
    float highlight_value;
    float scoreboard_spacing;
    float navpoint_minimum_scale;
    float navpoint_maximum_scale;
};
struct chud_shader_pair { s_tag_reference vertex_shader; s_tag_reference pixel_shader; };
struct player_training_chud_entry
{
    long text;
    unsigned short delay;
    unsigned short completion_count;
    unsigned short ticks;
    unsigned short delay_seconds;
    float seconds;
    unsigned short flags;
};

struct s_chud_damage_effect
{
    real_vector4d colors[4];
    c_function_definition intensity;
};
static_assert(sizeof(s_chud_damage_effect) == 0x54 && offsetof(s_chud_damage_effect, intensity) == 0x40,
    "ODST composite color matrix and intensity curve");

struct s_chud_globals_definition
{
    long row_count;
    TAG_POINTER(chud_table_row) rows;
    long row_definition;
    long shader_count;
    TAG_POINTER(chud_shader_pair) shaders;
    long shader_definition;
    s_tag_block suck_profiles;
    s_tag_block cortana_definitions;
    s_tag_block training_data;
    s_tag_reference emblem_bitmap;
    s_tag_reference medal_bitmap;
    s_tag_reference medal_animation;
    short medal_chud_anchor;                // ODST (TagTool CampaignMetagameStruct, Halo3ODST 0x4c)
    short medal_chud_anchor_pad;
    float medal_width;
    float medal_height;
    float medal_offset_x;
    float medal_offset_y;
    float scoreboard_top_y;
    float scoreboard_spacing;
    s_tag_reference curvature_bitmap;
    float curvature_scale;
    float blip_radius[6];
    s_tag_reference blip_shape;
    s_tag_reference death_effect;
    s_tag_reference cinematic_strip_resource;
    s_tag_reference cinematic_strip_bitmap;
    // ODST appends shield and health flash thresholds (read by chud_update_user_data_build at 0x8213b268 and
    // 0x8213b320), health/shield colors, PDA beacon values, camera shake, sounds and functions (to 0x208).
    float shield_minor_threshold;
    float shield_major_threshold;
    float shield_critical_threshold;
    float health_minor_threshold;
    float health_major_threshold;
    float health_critical_threshold;
    s_chud_damage_effect health_damage;
    s_chud_damage_effect shield_damage;
    float compass_overlap_maximum_bearing;
    float compass_overlap_end;
    float compass_overlap_start;
    float compass_beacon_radius;
    float compass_waypoint_radius;
    float compass_curve_distance;
    c_function_definition compass_distance_curve;
    c_function_definition compass_bearing_curve;
    unsigned char odst_tail[0x208 - 0x1f4];
};
static_assert(offsetof(s_chud_globals_definition, health_damage) == 0x10c &&
    offsetof(s_chud_globals_definition, shield_damage) == 0x160, "ODST 0x8252a860 and 0x8252a9a0");
static_assert(offsetof(s_chud_globals_definition, compass_beacon_radius) == 0x1c0 &&
    offsetof(s_chud_globals_definition, compass_distance_curve) == 0x1cc &&
    offsetof(s_chud_globals_definition, compass_bearing_curve) == 0x1e0, "ODST compass globals");
typedef char chud_globals_cortana_offset[(offsetof(s_chud_globals_definition, cortana_definitions) == 0x24) ? 1 : -1];
typedef char chud_globals_death_effect_offset[(offsetof(s_chud_globals_definition, death_effect) + offsetof(s_tag_reference, index) == 0xd0) ? 1 : -1];
typedef char chud_globals_strip_bitmap_offset[
    (offsetof(s_chud_globals_definition, cinematic_strip_bitmap) + offsetof(s_tag_reference, index) == 0xf0) ? 1 : -1];

typedef char chud_table_row_string_list_offset[(offsetof(chud_table_row, string_list) + offsetof(s_tag_reference, index) == 0x194) ? 1 : -1];
typedef char chud_table_row_sequence_offset[(offsetof(chud_table_row, medal_bitmap) + offsetof(s_tag_reference, index) == 0x1a4) ? 1 : -1];
typedef char chud_table_row_sequence_values_offset[(offsetof(chud_table_row, medals) + offsetof(s_tag_block, address) == 0x1ac) ? 1 : -1];

typedef char chud_navpoint_minimum_scale_offset[(offsetof(chud_table_row, navpoint_minimum_scale) == 0x234) ? 1 : -1];
typedef char chud_navpoint_maximum_scale_offset[(offsetof(chud_table_row, navpoint_maximum_scale) == 0x238) ? 1 : -1];
typedef char chud_table_row_size[(sizeof(chud_table_row) == 0x23c) ? 1 : -1];
typedef char chud_globals_definition_size[(sizeof(s_chud_globals_definition) == 0x208) ? 1 : -1];
typedef char chud_globals_shield_threshold_offset[(offsetof(s_chud_globals_definition, shield_minor_threshold) == 0xf4) ? 1 : -1];
typedef char chud_globals_health_threshold_offset[(offsetof(s_chud_globals_definition, health_minor_threshold) == 0x100) ? 1 : -1];
typedef char chud_table_row_entries_offset[(offsetof(chud_table_row, entries) == 0x78) ? 1 : -1];

typedef char chud_globals_emblem_offset[(offsetof(s_chud_globals_definition, emblem_bitmap) + offsetof(s_tag_reference, index) == 0x48) ? 1 : -1];
typedef char chud_globals_blip_radius_offset[(offsetof(s_chud_globals_definition, blip_radius) == 0x9c) ? 1 : -1];
typedef char chud_globals_blip_shape_offset[(offsetof(s_chud_globals_definition, blip_shape) + offsetof(s_tag_reference, index) == 0xc0) ? 1 : -1];
typedef char chud_row_navpoint_arrow_offset[(offsetof(chud_table_row, navpoint_arrow_bitmap) + offsetof(s_tag_reference, index) == 0x108) ? 1 : -1];
typedef char chud_row_navpoint_offset[(offsetof(chud_table_row, navpoint_bitmap) + offsetof(s_tag_reference, index) == 0x124) ? 1 : -1];
typedef char chud_row_medals_offset[(offsetof(chud_table_row, medals) == 0x1a8) ? 1 : -1];
typedef char chud_row_medal_animation_offset[(offsetof(chud_table_row, medal_animation) + offsetof(s_tag_reference, index) == 0x1c0) ? 1 : -1];
typedef char chud_row_anchor_spacing_offset[(offsetof(chud_table_row, grenade_anchor_offset) == 0x21c) ? 1 : -1];
typedef char chud_row_anchor_offset[(offsetof(chud_table_row, scoreboard_spacing) == 0x230) ? 1 : -1];
typedef char chud_row_colors_offset[(offsetof(chud_table_row, colors) == 0x4) ? 1 : -1];
typedef char chud_row_medal_bitmap_offset[(offsetof(chud_table_row, medal_bitmap) + offsetof(s_tag_reference, index) == 0x1a4) ? 1 : -1];
typedef char chud_globals_training_offset[(offsetof(s_chud_globals_definition, training_data) == 0x30) ? 1 : -1];
typedef char chud_grenade_pickup_sounds_offset[(offsetof(chud_table_row, grenade_pickup_sounds) == 0x9c) ? 1 : -1];

typedef char chud_equipment_pickup_sound_offset[(offsetof(chud_table_row, equipment_pickup_sound) + offsetof(s_tag_reference, index) == 0x98) ? 1 : -1];

#endif
