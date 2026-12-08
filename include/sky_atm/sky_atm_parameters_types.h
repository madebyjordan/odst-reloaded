#ifndef SKY_ATM_SKY_ATM_PARAMETERS_TYPES_H
#define SKY_ATM_SKY_ATM_PARAMETERS_TYPES_H

#include "math/real_math_types.h"
#include "tag_files/tag_types.h"

struct c_atmosphere_setting
{
    unsigned short flags;
    unsigned short : 16;
    string_id name;
    float pitch;
    float yaw;
    real_rgb_color color;
    float intensity;
    float sea_level;
    float rayleigh_height_scale;
    float mie_height_scale;
    float rayleigh_multiplier;
    float mie_multiplier;
    float sun_phase_function;
    float desaturation;
    float distance_bias;
    float max_fog_thickness;
    real_vector3d beta_m;
    real_vector3d beta_p;
    real_vector3d beta_m_theta_prefix;
    real_vector3d beta_p_theta_prefix;
    float sheet_density;
    float full_intensity_height;
    float half_intensity_height;
    real_vector3d wind_direction;
    s_tag_reference weather_effect;
    float weight;
    float cluster_weight;
};

struct s_water_material_parameters
{
    long name;
    float murkiness;
    real_rgb_color color;
};

// ODST 'skya' supplies the patchy sheets, atmosphere settings and underwater materials.
struct s_sky_atm_parameters_definition
{
    unsigned short flags;
    unsigned short : 16;
    s_tag_reference bitmap;
    float rotation;       // Texture repeat rate
    float sheet_spacing;
    float texture_scale;  // Depth fade factor
    float falloff_distance;
    float falloff_start;
    float falloff_exponent;
    float transparent_sort_distance;
    unsigned char transparent_sort_layer;
    s_tag_block atmosphere_settings;
    c_typed_tag_block<s_water_material_parameters> materials;
};

static_assert(sizeof(s_sky_atm_parameters_definition) == 0x4c, "skya root");
static_assert(offsetof(s_sky_atm_parameters_definition, bitmap.index) == 0x10, "patchy fog bitmap index");
static_assert(offsetof(s_sky_atm_parameters_definition, rotation) == 0x14, "patchy fog texture repeat rate");
static_assert(offsetof(s_sky_atm_parameters_definition, sheet_spacing) == 0x18, "patchy fog sheet spacing");
static_assert(offsetof(s_sky_atm_parameters_definition, texture_scale) == 0x1c, "patchy fog depth fade factor");
static_assert(offsetof(s_sky_atm_parameters_definition, falloff_distance) == 0x20, "atmosphere cluster search radius");
static_assert(offsetof(s_sky_atm_parameters_definition, transparent_sort_layer) == 0x30, "atmosphere sort layer");
static_assert(offsetof(s_sky_atm_parameters_definition, atmosphere_settings) == 0x34, "atmosphere settings block");
static_assert(offsetof(s_sky_atm_parameters_definition, materials) == 0x40, "underwater materials block");
static_assert(sizeof(s_water_material_parameters) == 0x14, "underwater material stride");

static_assert(sizeof(c_atmosphere_setting) == 0xa4, "atmosphere setting stride");
static_assert(offsetof(c_atmosphere_setting, flags) == 0x00, "atmosphere setting flags");
static_assert(offsetof(c_atmosphere_setting, pitch) == 0x08, "sun pitch");
static_assert(offsetof(c_atmosphere_setting, yaw) == 0x0c, "sun yaw");
static_assert(offsetof(c_atmosphere_setting, color) == 0x10, "sun color");
static_assert(offsetof(c_atmosphere_setting, intensity) == 0x1c, "sun intensity");
static_assert(offsetof(c_atmosphere_setting, sheet_density) == 0x74, "patchy fog density");
static_assert(offsetof(c_atmosphere_setting, full_intensity_height) == 0x78, "patchy fog full intensity height");
static_assert(offsetof(c_atmosphere_setting, half_intensity_height) == 0x7c, "patchy fog half intensity height");
static_assert(offsetof(c_atmosphere_setting, wind_direction) == 0x80, "patchy fog wind");
static_assert(offsetof(c_atmosphere_setting, weather_effect.index) == 0x98, "weather effect index");
static_assert(offsetof(c_atmosphere_setting, weight) == 0x9c, "runtime atmosphere weight");

#endif
