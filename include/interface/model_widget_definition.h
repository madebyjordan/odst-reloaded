#ifndef INTERFACE_MODEL_WIDGET_DEFINITION_H
#define INTERFACE_MODEL_WIDGET_DEFINITION_H

#include "interface/core_widget_definition.h"
#include "tag_files/tag_types.h"
#include <stddef.h>

struct s_model_widget_camera
{
    long name;
    real_point3d model_world_position, minimum_world_position, maximum_world_position;
    real_point3d minimum_camera_offset, minimum_focal_offset, maximum_camera_offset, maximum_focal_offset;
    float initial_zoom, movement_speed, magnetism;
    s_tag_block movement_scale;
    real_euler_angles2d initial_rotation, minimum_rotation, maximum_rotation;
    float rotation_speed;
    s_tag_reference model;
    long variant;
};
struct s_model_widget_globals
{
    real_argb_color tron_color;
    float tron_intensity, field_of_view, zoom_speed;
    s_tag_block zoom_function;
    short controls[12];
};
struct s_model_widget_camera_slice
{
    long name;
    real_rectangle2d bounds;
};
struct s_model_widget_definition
{
    s_core_widget_definition core;
    c_typed_tag_block<s_model_widget_camera> elements;
    s_model_widget_globals globals;
    c_typed_tag_block<s_model_widget_camera_slice> slices;
};
static_assert(sizeof(s_model_widget_camera) == 0xa0, "ODST camera stride at 0x825a0cd0");
static_assert(offsetof(s_model_widget_camera, minimum_camera_offset) == 0x28, "camera offsets");
static_assert(offsetof(s_model_widget_camera, initial_zoom) == 0x58, "initial zoom");
static_assert(offsetof(s_model_widget_camera, model) == 0x8c, "ODST 0x825a0b70");
static_assert(offsetof(s_model_widget_definition, globals) + offsetof(s_model_widget_globals, field_of_view) == 0x4c, "ODST 0x825a0c7c");
static_assert(offsetof(s_model_widget_definition, slices) == 0x78 && sizeof(s_model_widget_camera_slice) == 0x14, "ODST camera slices");

struct s_model_widget_block
{
    s_tag_reference model_widget_template;
    s_model_widget_definition definition;
};

typedef char model_widget_definition_size[(sizeof(s_model_widget_definition) == 0x84) ? 1 : -1];
typedef char model_widget_block_size[(sizeof(s_model_widget_block) == 0x94) ? 1 : -1];
typedef char model_widget_elements_offset[(offsetof(s_model_widget_definition, elements) == 0x2c) ? 1 : -1];

#endif
