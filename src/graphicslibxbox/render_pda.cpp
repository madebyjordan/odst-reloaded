// ODST HUD-camera city pass (0x821c42a0, 0x821c4520, 0x821c9600).
// @flags /TP /O2
#include <xtl.h>
#include <math.h>
#include <string.h>
#include "cache/cache_file_tag_resource_runtime_interface.h"
#include "cache/geometry_storage.h"
#include "cache/tag_resource_cache_thread_lock.h"
#include "game/game_globals.h"
#include "geometry/geometry_block_types.h"
#include "geometry/render_geometry_mesh_types.h"
#include "geometry/render_geometry_parts.h"
#include "interface/user_interface_pda.h"
#include "models/model_skinning.h"
#include "models/render_model_definitions.h"
#include "multithreading/thread_tls.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_floating_point_depth.h"
#include "rasterizer/rasterizer_geometry_types.h"
#include "rasterizer/rasterizer_global_definitions.h"
#include "rasterizer/rasterizer_state_globals.h"
#include "rasterizer/rasterizer_states.h"
#include "rasterizer/rasterizer_stencil.h"
#include "rasterizer/rasterizer_vertex_buffer.h"
#include "rasterizer/rasterizer_viewport_state.h"
#include "render/render.h"
#include "render/render_camera_types.h"
#include "render/render_vision_mode.h"
#include "tag_files/tag_groups.h"

namespace
{
enum
{
    k_pda_write_depth_shader = 17,
    k_pda_composite_shader = 95,
    k_pda_stencil_as_color_surface = 8, // ODST surface 9 in the port's Halo 3 surface table.
    k_pda_object_color_surface = 17, // ODST surface 18.
    k_pda_color_count = 5,
    k_pda_node_count = 70,
    k_pda_skinning_register_count = 3 * k_pda_node_count,
};

static_assert(offsetof(render_model_definition, render_geometry) == 0x64, "ODST 0x821c42d0");

const s_geometry_block *pda_geometry_resource(const s_render_geometry &geometry)
{
    if (geometry.api_resource_handle == NONE || !g_geometry_globals.manager)
        return NULL;
    const s_geometry_storage_member &storage = g_geometry_globals.manager->m_resource_cache.m_geometry_storage;
    const long thread = get_current_thread_index();
    if (!storage.m_per_thread_access_cache || thread < 0 || thread >= storage.m_access_cache_count)
        return NULL;
    const c_tag_resource_cache_file_access_cache *cache = storage.m_per_thread_access_cache[thread];
    const unsigned short index = (unsigned short)geometry.api_resource_handle;
    if (!cache || index >= cache->m_resource_values.count() || index >= cache->m_resource_handles.count() ||
        cache->m_resource_handles[index] != geometry.api_resource_handle)
        return NULL;
    return (const s_geometry_block *)cache->m_resource_values[index];
}

void pda_submit_model(const s_pda_model &entry, long palette_index)
{
    if (entry.model.index == NONE)
        return;
    const render_model_definition *model = TAG_TRY_AND_GET('mode', render_model_definition, entry.model.index);
    if (!model)
        return;
    const s_render_geometry &geometry = model->render_geometry;
    const s_geometry_block *resource = pda_geometry_resource(geometry);
    const s_mesh *meshes = (const s_mesh *)geometry.meshes.address;
    if (!resource || !resource->vertex_entries || !resource->entries || !meshes ||
        !geometry.compression_info.count || !geometry.compression_info.address)
        return;

    // ODST 0x821c42d4 decodes each sector's normalized positions with its own bounds (VS c12-c14).
    render_mesh_submit_compression((const s_compression_info *)geometry.compression_info.address);
    // ODST 0x821c42a0 repeats the same diagonal matrix for every rigid node.
    // Zero in a scale component means one; negative values mirror a city sector.
    real_vector4d skinning[k_pda_skinning_register_count] = {};
    const float scale_x = entry.scale.x == 0.0f ? 1.0f : entry.scale.x;
    const float scale_y = entry.scale.y == 0.0f ? 1.0f : entry.scale.y;
    for (long i = 0; i < k_pda_node_count; ++i) {
        skinning[3 * i].x = scale_x;
        skinning[3 * i + 1].y = scale_y;
        skinning[3 * i + 2].z = 1.0f;
    }
    c_rasterizer::set_vertex_shader_constant(16, k_pda_skinning_register_count, skinning);
    rasterizer_set_stencil_mode_with_ref(c_rasterizer::_stencil_mode_hud_camera_object_write,
        (unsigned char)(palette_index * 63.75f));
    for (long i = 0; i < geometry.meshes.count; ++i) {
        const s_mesh &mesh = meshes[i];
        if (mesh.vertex_type != _vertex_type_rigid && mesh.vertex_type != _vertex_type_tiny_position)
            continue;
        const unsigned short vertex_index = (unsigned short)mesh.vertex_buffer_indices[0];
        const unsigned short index_index = (unsigned short)mesh.index_buffer_indices[0];
        if (vertex_index >= resource->vertex_buffer_count || index_index >= resource->index_buffer_count || !mesh.parts.address)
            continue;
        const c_rasterizer_vertex_buffer *vertices = resource->vertex_entries[vertex_index].vertex_buffer;
        const c_rasterizer_index_buffer *indices = resource->entries[index_index].index_buffer;
        if (!vertices || !indices || !c_rasterizer::set_explicit_shaders(k_pda_write_depth_shader,
                (e_vertex_type)mesh.vertex_type, _transfer_vector_vertex_none, _entry_point_default))
            continue;
        // Retail unbinds the pixel shader at 0x821c4460 for this depth/stencil-only draw.
        c_rasterizer::get_device()->SetPixelShader(NULL);
        // 0x821c4490 submits the index ranges without the model's materials.
        c_rasterizer::set_vertex_stream(vertices);
        const s_part *parts = (const s_part *)mesh.parts.address;
        for (long j = 0; j < mesh.parts.count; ++j)
            if (parts[j].index_count != 0)
                c_rasterizer::draw_indexed_primitive(indices, 0, vertices->get_vertex_count(),
                    parts[j].index_start, parts[j].index_count);
    }
}
}

void render_pda_city(const s_pda_definition &definition, const render_camera &camera,
    const render_projection &projection, const rectangle2d &viewport, const rectangle2d &bounds, float opacity)
{
    if (!global_game_globals || global_game_globals->rasterizer_globals_ref.index == NONE ||
        !definition.models.begin() || definition.models.count() <= 0)
        return;
    const c_rasterizer_globals *rasterizer = TAG_TRY_AND_GET('rasg', c_rasterizer_globals, global_game_globals->rasterizer_globals_ref.index);
    if (!rasterizer || rasterizer->m_explicit_shaders.count() <= k_pda_composite_shader)
        return;

    D3DDevice *device = c_rasterizer::get_device();
    if (!device)
        return;
    D3DSURFACES saved_surfaces;
    saved_surfaces.pDepthStencilSurface = D3DDevice_GetDepthStencilSurface(device);
    c_rasterizer::e_surface saved_targets[4];
    for (long i = 0; i < 4; ++i) {
        saved_surfaces.pRenderTarget[i] = D3DDevice_GetRenderTarget(device, i);
        saved_targets[i] = c_rasterizer::get_render_target(i);
    }
    const c_rasterizer::e_surface saved_depth = c_rasterizer::get_depth_stencil_surface();
    const bool saved_floating_point_z = g_rasterizer_use_floating_point_z_buffer;
    const s_rasterizer_last_rectangles saved_rectangles = g_rasterizer_last_rectangles;
    const c_rasterizer::e_alpha_blend_mode saved_blend = c_rasterizer::get_current_alpha_blend_mode();
    const c_rasterizer::e_z_buffer_mode saved_z = (c_rasterizer::e_z_buffer_mode)g_rasterizer_current_z_buffer_mode;
    const c_rasterizer::e_stencil_mode saved_stencil = g_rasterizer_stencil_mode;
    const unsigned char saved_stencil_reference = g_rasterizer_stencil_ref;
    const DWORD saved_cull = D3DDevice_GetRenderState_CullMode(device);
    const DWORD saved_color_write = D3DDevice_GetRenderState_ColorWriteEnable(device);
    const DWORD saved_alpha_test = D3DDevice_GetRenderState_AlphaTestEnable(device);
    D3DVECTOR4 saved_camera[8], saved_compression[3], saved_skinning[k_pda_skinning_register_count], saved_pixel[11];
    const D3DVECTOR4 saved_eye = device->m_Constants.PixelShaderF[16];
    memcpy(saved_camera, device->m_Constants.VertexShaderF, sizeof(saved_camera));
    memcpy(saved_compression, &device->m_Constants.VertexShaderF[12], sizeof(saved_compression));
    memcpy(saved_skinning, &device->m_Constants.VertexShaderF[16], sizeof(saved_skinning));
    memcpy(saved_pixel, &device->m_Constants.PixelShaderF[94], sizeof(saved_pixel));

    // Retail writes depth and palette index to depth/stencil, with 0xff reserved for empty space.
    c_rasterizer::set_depth_stencil_surface(c_rasterizer::_surface_depth_stencil);
    c_rasterizer::set_render_target(0, (c_rasterizer::e_surface)k_pda_object_color_surface);
    for (long i = 1; i < 4; ++i)
        c_rasterizer::set_render_target(i, c_rasterizer::_surface_none);
    c_rasterizer::set_viewport(viewport, 0.0f, 1.0f);
    c_rasterizer::set_scissor_rect(&bounds);
    c_rasterizer::set_stencil_mode(c_rasterizer::_stencil_mode_hud_camera_clear);
    c_rasterizer::set_alpha_blend_mode(c_rasterizer::_alpha_blend_opaque);
    c_rasterizer::set_z_buffer_mode(c_rasterizer::_z_buffer_mode_normal);
    c_rasterizer::clear(D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, 0, 1.0f, 0xff);
    D3DDevice_SetRenderState_AlphaTestEnable(device, 0);
    D3DDevice_SetRenderState_ColorWriteEnable(device, 0);
    D3DDevice_SetRenderState_CullMode(device, D3DCULL_NONE);
    render_setup_window(&camera, &projection);
    const long color_count = PIN(definition.colors.count(), 0, (long)k_pda_color_count);
    for (long i = 0; i < definition.models.count(); ++i)
        pda_submit_model(definition.models[i], PIN((long)definition.models[i].color_index, 0, MAX(color_count - 1, 0L)));

    D3DDevice_FlushHiZStencil(device, D3DFHZS_SYNCHRONOUS);
    const rectangle2d resolve_bounds = {
        (short)(bounds.y0 & ~7), (short)(bounds.x0 & ~7), (short)((bounds.y1 + 7) & ~7), (short)((bounds.x1 + 7) & ~7)
    };
    c_rasterizer::resolve_surface(c_rasterizer::_surface_depth_stencil, 4, &resolve_bounds, resolve_bounds.x0, resolve_bounds.y0);

    // 0x821c9e38..0x821ca338: retail hud_camera_pda combines depth and the class stencil
    // with the spda color table and a world-space distance falloff.
    c_rasterizer::set_stencil_mode(c_rasterizer::_stencil_mode_off);
    c_rasterizer::set_depth_stencil_surface(c_rasterizer::_surface_postprocess_depth);
    c_rasterizer::set_render_target(0, saved_targets[0]);
    device->SetRenderTarget(0, saved_surfaces.pRenderTarget[0]);
    c_rasterizer::set_viewport(viewport, 0.0f, 1.0f);
    c_rasterizer::set_scissor_rect(&bounds);
    c_rasterizer::set_z_buffer_mode(c_rasterizer::_z_buffer_mode_off);
    c_rasterizer::set_alpha_blend_mode(c_rasterizer::_alpha_blend_pre_multiplied_alpha);
    D3DDevice_SetRenderState_ColorWriteEnable(device, 15);
    if (c_rasterizer::set_explicit_shaders(k_pda_composite_shader, _vertex_type_screen, _transfer_vector_vertex_none,
            _entry_point_default)) {
        c_rasterizer::set_aliased_surface_as_texture(0, c_rasterizer::_surface_depth_stencil);
        c_rasterizer::set_aliased_surface_as_texture(1, (c_rasterizer::e_surface)k_pda_stencil_as_color_surface);
        for (long i = 0; i < 2; ++i) {
            c_rasterizer::set_sampler_address_mode(i, c_rasterizer::_sampler_address_clamp);
            c_rasterizer::set_sampler_filter_mode(i, c_rasterizer::_sampler_filter_mode_point);
        }
        real_vector4d colors[k_pda_color_count] = {};
        if (definition.colors.begin())
            for (long i = 0; i < color_count; ++i) {
                const s_pda_color &color = definition.colors[i];
                const float intensity = color.intensity * opacity;
                colors[i] = { color.color.red * intensity, color.color.green * intensity, color.color.blue * intensity, 0.0f };
            }
        c_rasterizer::set_pixel_shader_constant(100, k_pda_color_count, colors);
        const float falloff_scale = fabsf(definition.falloff_radius) > 0.0001f ?
            (float)pow(8.0, 0.125) / definition.falloff_radius : 0.0f;
        const real_vector4d falloff = { falloff_scale, 0.0f, 0.0f, 0.0f };
        // The city composite clears c99 in retail (0x821c9f80..0x821c9f9c).
        // The animated scan is a separate VISR pass using hud_camera_nightvision.
        const real_vector4d ping = {};
        c_rasterizer::set_pixel_shader_constant(94, 1, &falloff);
        c_rasterizer::set_pixel_shader_constant(99, 1, &ping);
        render_hud_camera_set_screen_to_world(&camera, &projection);
        c_rasterizer::draw_fullscreen_quad(viewport.x1 - viewport.x0, viewport.y1 - viewport.y0);
        c_rasterizer::clear_sampler_textures(3);
    }

    for (long i = 0; i < 4; ++i)
        c_rasterizer::set_render_target(i, saved_targets[i]);
    c_rasterizer::set_depth_stencil_surface(saved_depth);
    D3DDevice_SetSurfaces(device, &saved_surfaces, 0);
    c_rasterizer::set_use_floating_point_z_buffer(saved_floating_point_z);
    c_rasterizer::set_viewport(saved_rectangles.viewport, 0.0f, 1.0f);
    c_rasterizer::set_scissor_rect(&saved_rectangles.scissor);
    if (saved_stencil >= c_rasterizer::_stencil_mode_decal_write && saved_stencil <= c_rasterizer::_stencil_mode_hud_camera_object_write)
        rasterizer_set_stencil_mode_with_ref(saved_stencil, saved_stencil_reference);
    else
        c_rasterizer::set_stencil_mode(saved_stencil);
    c_rasterizer::set_z_buffer_mode(saved_z);
    c_rasterizer::set_alpha_blend_mode(saved_blend);
    D3DDevice_SetRenderState_CullMode(device, saved_cull);
    D3DDevice_SetRenderState_ColorWriteEnable(device, saved_color_write);
    D3DDevice_SetRenderState_AlphaTestEnable(device, saved_alpha_test);
    device->SetVertexShaderConstantF(0, &saved_camera[0].x, NUMBEROF(saved_camera));
    device->SetVertexShaderConstantF(12, &saved_compression[0].x, NUMBEROF(saved_compression));
    device->SetVertexShaderConstantF(16, &saved_skinning[0].x, NUMBEROF(saved_skinning));
    device->SetPixelShaderConstantF(16, &saved_eye.x, 1);
    device->SetPixelShaderConstantF(94, &saved_pixel[0].x, NUMBEROF(saved_pixel));
    if (saved_surfaces.pDepthStencilSurface)
        D3DResource_Release((D3DResource *)saved_surfaces.pDepthStencilSurface);
    for (long i = 0; i < 4; ++i)
        if (saved_surfaces.pRenderTarget[i])
            D3DResource_Release((D3DResource *)saved_surfaces.pRenderTarget[i]);
}
