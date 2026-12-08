#include <xtl.h>
#include <xgraphics.h>

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bitmaps/bitmap_data.h"
#include "bitmaps/bitmap_group_definitions.h"
#include "cache/cache_file_globals.h"
#include "cache/cache_file_header.h"
#include "cseries/cseries.h"
#include "cseries/crt_xdk.h"
#include "cutscene/cinematic_globals_types.h"
#include "cutscene/cinematics.h"
#include "d3d/d3dx_decode.h"
#include "game/game_globals.h"
#include "game/game_globals_storage.h"
#include "game/player_control_types.h"
#include "game/player_data.h"
#include "game/player_mapping_inline.h"
#include "game/player_types.h"
#include "game/players.h"
#include "memory/data_types.h"
#include "memory/tls_globals.h"
#include "objects/object_datum.h"
#include "objects/object_header_access.h"
#include "objects/object_header_data.h"
#include "objects/object_name_list.h"
#include "objects/objects.h"
#include "physics/collision_types.h"
#include "physics/collision_vector_query.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_textures_cache.h"
#include "runtime/port_runtime.h"
#include "scenario/scenario.h"
#include "scenario/scenario_access.h"
#include "scenario/scenario_definitions.h"
#include "scenario/scenario_object_name_types.h"
#include "scenario/scenario_objects.h"
#include "scenario/scenario_tag.h"
#include "tag_files/file_reference.h"
#include "tag_files/files.h"
#include "tag_files/files_windows.h"
#include "tag_files/tag_groups.h"
#include "units/unit_types.h"

#if defined(HALO3_64BIT)

extern void object_set_position_direct(long object_index, const real_point3d *position, const real_vector3d *forward,
    const real_vector3d *up, const s_location *location, bool reset_physics);
extern void player_control_set_facing(long player_index, const real_vector3d *facing);
extern void unit_get_camera_position(long unit_index, real_point3d *position);
extern void main_switch_zone_set(long zone_set_index);

// Tag index of objects\gear\atlas\civilian\hu_civ_mar\bitmaps\hu_civ_mar in the active map (-1 if absent).
long g_port_marty_bitm_tag_index = -1;

namespace {

void marty_log(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf(buf, sizeof(buf) - 2, fmt, ap);
    va_end(ap);
    buf[sizeof(buf) - 2] = '\0';
    size_t len = strlen(buf);
    if (len == 0 || buf[len - 1] != '\n') {
        buf[len] = '\n';
        buf[len + 1] = '\0';
    }
    port_write_error(buf);
}

long marty_get_player_unit(long user_index)
{
    if (!player_mapping_globals || user_index < 0 || user_index >= 4)
        return -1;
    long unit = player_mapping_globals->unit_indices[user_index];
    if (unit != -1)
        return unit;
    if (!player_data || !player_data->data)
        return -1;
    long player_index = player_mapping_globals->player_indices[user_index];
    if (player_index == -1)
        return -1;
    long abs_idx = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);
    if (abs_idx < 0 || abs_idx >= player_data->maximum_count)
        return -1;
    const player_datum *player = (const player_datum *)((const unsigned char *)player_data->data + (size_t)abs_idx * player_data->size);
    return player->unit_index;
}

object_datum *marty_get_object_datum(long object_index)
{
    if (object_index == -1 || !object_header_data || !object_header_data->data)
        return 0;
    long abs_idx = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);
    if (abs_idx < 0 || abs_idx >= object_header_data->maximum_count)
        return 0;
    const s_object_header *hdr = &((const s_object_header *)object_header_data->data)[abs_idx];
    if (hdr->identifier == 0 || hdr->identifier != (short)((unsigned long)object_index >> 16))
        return 0;
    return hdr->datum;
}

static const unsigned char k_marty_prime_png[] = {
#embed "marty_prime.png"
};

static const int k_marty_frames = 12;
static const int k_marty_cols = 4;
static const int k_marty_frame_w = 422;
static const int k_marty_frame_h = 422;

struct marty_tag_names {
    unsigned long *offsets = nullptr;
    char *buffer = nullptr;
    unsigned long count = 0;
    unsigned long size = 0;
    char loaded_map[256] = {};

    bool load_for_current_map() {
        if (!tls_game_globals()) return false;
        const char *scen = tls_game_globals()->options.scenario_path;
        if (!scen || !scen[0]) return false;
        if (buffer && strcmp(loaded_map, scen) == 0) return true;

        free(offsets);
        free(buffer);
        offsets = nullptr;
        buffer = nullptr;
        count = 0;
        size = 0;
        loaded_map[0] = '\0';

        char path[256];
        csnzprintf(path, sizeof(path), "%s.map", scen);
        s_file_reference file = {};
        file_reference_create_from_path(&file, path, false);
        unsigned long error = 0;
        if (!file_open(&file, 1, &error))
            return false;

        s_cache_file_header header = {};
        bool ok = file_read(&file, sizeof(header), true, &header)
            && __builtin_bswap32(header.header_signature) == k_cache_file_header_signature
            && __builtin_bswap32(header.version) == k_cache_file_version;
        if (ok) {
            count = __builtin_bswap32(header.tag_name_count);
            size = __builtin_bswap32(header.tag_name_buffer_size);
            const unsigned long base = __builtin_bswap32(header.section_address_to_offsets[0]);
            const unsigned long indices_at = base + __builtin_bswap32(header.tag_name_indices_offset);
            const unsigned long names_at = base + __builtin_bswap32(header.tag_name_buffer_offset);
            const unsigned long index_bytes = count * sizeof(*offsets);
            const unsigned long file_size = file_get_eof(&file);
            ok = count > 0 && count <= 0x10000 && size > 0
                && indices_at <= file_size && index_bytes <= file_size - indices_at
                && names_at <= file_size && size <= file_size - names_at;
            if (ok) {
                offsets = (unsigned long *)malloc(index_bytes);
                buffer = (char *)malloc(size);
                ok = offsets && buffer
                    && file_set_position(&file, indices_at, true) && file_read(&file, index_bytes, true, offsets)
                    && file_set_position(&file, names_at, true) && file_read(&file, size, true, buffer);
            }
        }
        file_close(&file);
        if (!ok) {
            free(offsets);
            free(buffer);
            offsets = nullptr;
            buffer = nullptr;
            count = 0;
            size = 0;
            return false;
        }
        strncpy(loaded_map, scen, sizeof(loaded_map) - 1);
        loaded_map[sizeof(loaded_map) - 1] = '\0';
        return true;
    }

    const char *get(unsigned long index) const {
        if (!buffer || index >= count) return "";
        const unsigned long offset = __builtin_bswap32(offsets[index]);
        for (unsigned long end = offset; end < size; ++end) {
            if (buffer[end] == '\0')
                return buffer + offset;
        }
        return "";
    }
};

marty_tag_names g_names;
unsigned long g_scanned_checksum = 0;
short g_marty_object_name_index = -1;

// Cached 422x422 D3D textures for the 12 frames of Marty Prime.
IDirect3DDevice9 *g_marty_device = nullptr;
IDirect3DTexture9 *g_marty_textures[k_marty_frames] = {};
bitmap_data g_marty_bm_data[k_marty_frames] = {};
bool g_marty_uploaded = false;

bool ensure_marty_textures_uploaded(const bitmap_data *orig_bitmap) {
    IDirect3DDevice9 *device = c_rasterizer::get_device();
    if (!device) return false;
    if (device != g_marty_device) {
        g_marty_device = device;
        g_marty_uploaded = false;
        for (int i = 0; i < k_marty_frames; ++i)
            g_marty_textures[i] = nullptr;
    }
    if (g_marty_uploaded) return true;

    s_port_image_info info = {};
    uint32_t *sheet = nullptr;
    if (!port_image_decode(k_marty_prime_png, (uint32_t)sizeof(k_marty_prime_png), &info, &sheet) || !sheet)
        return false;

    const unsigned int need_w = (unsigned int)(k_marty_cols * k_marty_frame_w);
    const unsigned int need_h = (unsigned int)((k_marty_frames / k_marty_cols) * k_marty_frame_h);
    if (info.width < need_w || info.height < need_h) {
        free(sheet);
        return false;
    }

    bool all_ok = true;
    for (int f = 0; f < k_marty_frames; ++f) {
        IDirect3DTexture9 *tex = static_cast<IDirect3DTexture9 *>(D3DDevice_CreateTexture(
            k_marty_frame_w, k_marty_frame_h, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, D3DRTYPE_TEXTURE));
        if (!tex) {
            all_ok = false;
            break;
        }
        D3DLOCKED_RECT lock = {};
        tex->LockRect(0, &lock, NULL, 0);
        if (lock.pBits && lock.Pitch >= (int)(k_marty_frame_w * sizeof(uint32_t))) {
            uint32_t *dest = static_cast<uint32_t *>(lock.pBits);
            const unsigned int pitch = (unsigned int)lock.Pitch / sizeof(uint32_t);
            const unsigned int tile_x = (unsigned int)(f % k_marty_cols) * k_marty_frame_w;
            const unsigned int tile_y = (unsigned int)(f / k_marty_cols) * k_marty_frame_h;
            for (unsigned int y = 0; y < (unsigned int)k_marty_frame_h; ++y) {
                const uint32_t *row = sheet + (tile_y + y) * info.width + tile_x;
                for (unsigned int x = 0; x < (unsigned int)k_marty_frame_w; ++x)
                    dest[XGAddress2DTiledOffset(x, y, pitch, sizeof(uint32_t))] = row[x];
            }
        } else {
            all_ok = false;
        }
        tex->UnlockRect(0);
        g_marty_textures[f] = tex;

        if (orig_bitmap)
            g_marty_bm_data[f] = *orig_bitmap;
        g_marty_bm_data[f].width = (short)k_marty_frame_w;
        g_marty_bm_data[f].height = (short)k_marty_frame_h;
        g_marty_bm_data[f].mipmap_count = 1;
        g_marty_bm_data[f].format = 11; // _bitmap_format_a8r8g8b8
    }

    free(sheet);
    g_marty_uploaded = all_ok;
    if (all_ok)
        marty_log("[marty-prime] uploaded %d frames (%dx%d RGBA8) overriding hu_civ_mar", k_marty_frames, k_marty_frame_w, k_marty_frame_h);
    return all_ok;
}

void scan_current_map_for_marty() {
    const auto *header = cache_files_get_header();
    if (!header || header->checksum == 0 || header->checksum == g_scanned_checksum)
        return;
    if (!global_scenario_get())
        return;

    g_scanned_checksum = header->checksum;
    g_port_marty_bitm_tag_index = -1;
    g_marty_object_name_index = -1;

    if (!g_names.load_for_current_map())
        return;

    for (unsigned long i = 0; i < g_names.count; ++i) {
        const char *name = g_names.get(i);
        if (!name) continue;
        if (strcmp(name, "objects\\gear\\atlas\\civilian\\hu_civ_mar\\bitmaps\\hu_civ_mar") == 0) {
            long idx = ((long)global_tag_instances[i].salt << 16) | (long)i;
            if (tag_try_and_get_unsafe('bitm', idx)) {
                g_port_marty_bitm_tag_index = idx;
                marty_log("[marty-prime] armed override for %s (tag=0x%lx)", name, (unsigned long)idx);
                break;
            }
        }
    }

    const auto *scen = global_scenario_get();
    const auto *onames = (const s_scenario_object_name *)scen->object_names.address;
    for (long i = 0; i < scen->object_names.count; ++i) {
        if (strcmp(onames[i].name, "hu_civ_mar") == 0) {
            g_marty_object_name_index = (short)i;
            break;
        }
    }
}

// Optional viewer helper: ODST_TELEPORT_MARTY=1 spawns hu_civ_mar (switching zone sets if needed)
// and teleports player 0 right in front of Dancing Marty.
int g_teleport_done = 0;
int g_zone_try = 0;
int g_zone_wait_ticks = 0;
int g_live_ticks = 0;

void maybe_teleport_to_marty() {
    const char *env = getenv("ODST_TELEPORT_MARTY");
    if (!env || env[0] != '1') return;
    if (g_teleport_done) return;
    if (g_marty_object_name_index < 0 || !g_object_name_list) return;

    // Wait until any intro cinematic finishes and gameplay has settled!
    if (cinematic_globals && cinematic_globals->in_progress) {
        g_live_ticks = 0;
        return;
    }
    if (++g_live_ticks < 30) return;

    long player = marty_get_player_unit(0);
    if (player == NONE) return;

    if (g_zone_wait_ticks > 0) {
        --g_zone_wait_ticks;
        return;
    }

    long marty_obj = g_object_name_list[g_marty_object_name_index];
    if (marty_obj == NONE) {
        marty_obj = object_new_by_name(g_marty_object_name_index, false, false);
    }
    if (marty_obj == NONE) {
        const auto *scen = global_scenario_get();
        if (scen && g_zone_try < scen->zone_sets.count) {
            marty_log("[marty-prime] switching zone_set=%d to locate hu_civ_mar", g_zone_try);
            main_switch_zone_set(g_zone_try++);
            g_zone_wait_ticks = 45;
        }
        return;
    }

    const auto *mobj = marty_get_object_datum(marty_obj);
    if (!mobj) return;

    real_point3d mp = mobj->position;
    real_vector3d mf = mobj->forward;
    float flen = sqrtf(mf.i * mf.i + mf.j * mf.j);
    if (flen > 1e-4f) { mf.i /= flen; mf.j /= flen; mf.k = 0.f; }
    else { mf = {1.f, 0.f, 0.f}; }

    // Probe 8 directions around Marty using solid BSP+door collision so we stay on his side of any wall/door!
    real_point3d best_pos = { mp.x, mp.y, mp.z + 0.15f };
    float best_score = -1e9f;
    for (int d = 0; d < 8; ++d) {
        float ang = atan2f(mf.j, mf.i) + d * (3.14159265f * 0.25f);
        float dx = cosf(ang), dy = sinf(ang);
        real_point3d from = { mp.x, mp.y, mp.z + 0.45f };
        real_vector3d ray = { dx * 1.2f, dy * 1.2f, 0.f };
        collision_result hit;
        float frac = collision_test_vector(k_projectiles_collision_test_flags, false, &from, &ray, marty_obj, player, NONE, &hit)
            ? hit.fraction : 1.f;
        if (frac < 0.45f) continue; // Wall or door right here!
        float dist = (frac > 0.75f) ? 0.75f : (frac * 0.85f);
        real_point3d cand = { mp.x + dx * dist, mp.y + dy * dist, mp.z + 0.45f };
        real_vector3d down = { 0.f, 0.f, -1.2f };
        collision_result fhit;
        if (!collision_test_vector(k_projectiles_collision_test_flags, false, &cand, &down, marty_obj, player, NONE, &fhit))
            continue; // No floor underneath!
        float floor_z = cand.z + down.k * fhit.fraction;
        // Prefer open clearance + level floor + front-facing direction (d == 0 is +forward)
        float score = frac * 2.f - fabsf(floor_z - mp.z) * 2.f + (d == 0 ? 0.35f : 0.f);
        if (score > best_score) {
            best_score = score;
            best_pos = { cand.x, cand.y, floor_z + 0.05f };
        }
    }

    real_vector3d to_marty = { mp.x - best_pos.x, mp.y - best_pos.y, 0.f };
    float tlen = sqrtf(to_marty.i * to_marty.i + to_marty.j * to_marty.j);
    if (tlen > 1e-4f) { to_marty.i /= tlen; to_marty.j /= tlen; }
    else { to_marty = {1.f, 0.f, 0.f}; }
    real_vector3d up = {0.f, 0.f, 1.f};

    object_set_position_direct(player, &best_pos, &to_marty, &up, nullptr, false);

    real_point3d eye;
    unit_get_camera_position(player, &eye);
    real_vector3d look = { mp.x - eye.x, mp.y - eye.y, (mp.z + 0.35f) - eye.z };
    float llen = sqrtf(look.i * look.i + look.j * look.j + look.k * look.k);
    if (llen > 1e-4f) {
        look.i /= llen; look.j /= llen; look.k /= llen;
        player_control_set_facing(0, &look);
    }

    marty_log("[marty-prime] teleported player to (%.2f, %.2f, %.2f) facing hu_civ_mar at (%.2f, %.2f, %.2f) fwd=(%.2f,%.2f)",
            best_pos.x, best_pos.y, best_pos.z, mp.x, mp.y, mp.z, mf.i, mf.j);
    g_teleport_done = 1;
}

} // namespace

bool port_marty_prime_get_texture(long tag_index, long index, const bitmap_data *orig_bitmap,
    c_rasterizer_texture_ref *out_element, const bitmap_data **out_entry, __int64 *out_datum)
{
    if (tag_index != g_port_marty_bitm_tag_index || index < 0 || index >= k_marty_frames)
        return false;
    if (!ensure_marty_textures_uploaded(orig_bitmap))
        return false;
    if (!g_marty_textures[index])
        return false;
    if (out_datum) *out_datum = 0;
    *out_entry = &g_marty_bm_data[index];
    *out_element = c_rasterizer_texture_ref((D3DBaseTexture *)g_marty_textures[index]);
    return true;
}

void port_marty_prime_tick() {
    scan_current_map_for_marty();
    maybe_teleport_to_marty();
}

#else
void port_marty_prime_tick() {}
#endif
