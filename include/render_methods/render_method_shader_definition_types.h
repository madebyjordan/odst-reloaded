#ifndef RENDER_METHODS_RENDER_METHOD_SHADER_DEFINITION_TYPES_H
#define RENDER_METHODS_RENDER_METHOD_SHADER_DEFINITION_TYPES_H
#include <stddef.h>
#include "tag_files/tag_types.h"

// Shared tag layout used by shader submission and the contrail shader initializers.
struct s_render_method_shader_option
{
    long name;
    s_tag_reference option;
    long vertex_function, pixel_function;
};
struct s_render_method_shader_category
{
    long name;
    c_typed_tag_block<s_render_method_shader_option> options;
    long vertex_function, pixel_function;
};
struct s_render_method_shader_definition
{
    s_tag_reference global_options;
    c_typed_tag_block<s_render_method_shader_category> categories;
    s_tag_block entry_points;
    s_tag_block vertex_types;
    s_tag_reference shared_pixel_shader;
    s_tag_reference shared_vertex_shader;
};
struct s_global_vertex_shader_entry_point
{
    s_tag_block category_dependency;
    long constant_index;
};
typedef char render_method_shader_option_size[(sizeof(s_render_method_shader_option) == 0x1c) ? 1 : -1];
typedef char render_method_shader_category_size[(sizeof(s_render_method_shader_category) == 0x18) ? 1 : -1];
typedef char render_method_shared_vertex_shader_offset[(offsetof(s_render_method_shader_definition, shared_vertex_shader) == 68) ? 1 : -1];
typedef char global_vertex_shader_entry_point_size[(sizeof(s_global_vertex_shader_entry_point) == 16) ? 1 : -1];
#endif
