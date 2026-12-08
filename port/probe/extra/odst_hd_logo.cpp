#include <xtl.h>
#include <xgraphics.h>

#include <stdlib.h>
#include <string.h>

#include "bitmaps/bitmap_data.h"
#include "bitmaps/bitmap_group_definitions.h"
#include "cache/cache_file_globals.h"
#include "cache/cache_file_header.h"
#include "cseries/crt_xdk.h"
#include "d3d/d3dx_decode.h"
#include "game/game_globals.h"
#include "game/game_globals_inline.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_textures_cache.h"
#include "runtime/port_config.h"
#include "tag_files/file_reference.h"
#include "tag_files/files.h"
#include "tag_files/files_windows.h"
#include "tag_files/tag_groups.h"

#if defined(HALO3_64BIT)

namespace {

// Both 64-bit probe SDKs use a zero-initialized critical section as an unlocked mutex.
alignas(8) CRITICAL_SECTION g_logo_mutex = {};

class logo_lock_guard {
public:
    explicit logo_lock_guard(CRITICAL_SECTION &section) : section(section) { EnterCriticalSection(&section); }
    ~logo_lock_guard() { LeaveCriticalSection(&section); }

    logo_lock_guard(const logo_lock_guard &) = delete;
    logo_lock_guard &operator=(const logo_lock_guard &) = delete;

private:
    CRITICAL_SECTION &section;
};

static const unsigned char k_odst_hd_logo_png[] = {
#embed "odst_hd_logo.png"
};

static const unsigned char k_bungie_hd_logo_png[] = {
#embed "bungie_hd_logo.png"
};

static const unsigned char k_superintendent_neutral_png[] = {
#embed "superintendent_neutral.png"
};
static const unsigned char k_superintendent_happy_png[] = {
#embed "superintendent_happy.png"
};
static const unsigned char k_superintendent_skeptical_png[] = {
#embed "superintendent_skeptical.png"
};
static const unsigned char k_superintendent_blinking_png[] = {
#embed "superintendent_blinking.png"
};

struct hd_logo_slot {
    const char *tag_name;
    const unsigned char *png;
    uint32_t png_size;
    long tag_index;
    IDirect3DDevice9 *device;
    IDirect3DTexture9 *texture;
    bitmap_data bm_data;
    bool bitmap_initialized;
};

// The lookup holds g_logo_mutex through scanning, upload, and publication.
hd_logo_slot g_logo_slots[] = {
    { "ui\\halox\\main_menu\\halo3_logo_ui", k_odst_hd_logo_png, (uint32_t)sizeof(k_odst_hd_logo_png), -1, nullptr, nullptr, {}, false },
    { "ui\\halox\\main_menu\\bungielogo",    k_bungie_hd_logo_png, (uint32_t)sizeof(k_bungie_hd_logo_png), -1, nullptr, nullptr, {}, false },
};

unsigned long g_logo_scanned_checksum = 0;

bool scan_mainmenu_for_logo_tags()
{
    const auto *header = cache_files_get_header();
    if (!header || header->checksum == 0)
        return false;
    if (header->checksum == g_logo_scanned_checksum)
        return g_logo_slots[0].tag_index != -1 || g_logo_slots[1].tag_index != -1;

    g_logo_scanned_checksum = header->checksum;
    for (auto &slot : g_logo_slots)
        slot.tag_index = -1;

    if (strcmp(header->name, "mainmenu") != 0)
        return false;

    const char *candidates[2] = { "maps\\mainmenu.map", nullptr };
    char scen_path[256] = {};
    if (tls_game_globals() && tls_game_globals()->options.scenario_path[0]) {
        csnzprintf(scen_path, sizeof(scen_path), "%s.map", tls_game_globals()->options.scenario_path);
        candidates[1] = scen_path;
    }

    s_file_reference file = {};
    unsigned long error = 0;
    bool opened = false;
    for (int c = 0; c < 2 && !opened; ++c) {
        if (!candidates[c]) continue;
        file_reference_create_from_path(&file, candidates[c], false);
        opened = file_open(&file, 1, &error);
    }
    if (!opened)
        return false;

    s_cache_file_header disk_header = {};
    unsigned long *offsets = nullptr;
    char *buffer = nullptr;
    unsigned long count = 0;
    unsigned long size = 0;
    bool ok = file_read(&file, sizeof(disk_header), true, &disk_header)
        && __builtin_bswap32(disk_header.header_signature) == k_cache_file_header_signature
        && __builtin_bswap32(disk_header.version) == k_cache_file_version;
    if (ok) {
        count = __builtin_bswap32(disk_header.tag_name_count);
        size = __builtin_bswap32(disk_header.tag_name_buffer_size);
        const unsigned long base = __builtin_bswap32(disk_header.section_address_to_offsets[0]);
        const unsigned long indices_at = base + __builtin_bswap32(disk_header.tag_name_indices_offset);
        const unsigned long names_at = base + __builtin_bswap32(disk_header.tag_name_buffer_offset);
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

    if (ok && global_tag_instances) {
        int found = 0;
        for (unsigned long i = 0; i < count && found < 2; ++i) {
            const unsigned long off = __builtin_bswap32(offsets[i]);
            if (off >= size) continue;
            const char *name = buffer + off;
            unsigned long end = off;
            while (end < size && buffer[end] != '\0') ++end;
            if (end >= size) continue;
            for (auto &slot : g_logo_slots) {
                if (slot.tag_index == -1 && strcmp(name, slot.tag_name) == 0) {
                    long idx = ((long)global_tag_instances[i].salt << 16) | (long)i;
                    if (tag_try_and_get_unsafe('bitm', idx)) {
                        slot.tag_index = idx;
                        ++found;
                    }
                    break;
                }
            }
        }
    }

    free(offsets);
    free(buffer);
    return g_logo_slots[0].tag_index != -1 || g_logo_slots[1].tag_index != -1;
}

bool ensure_logo_texture_uploaded(hd_logo_slot &slot, const bitmap_data *orig_bitmap)
{
    IDirect3DDevice9 *device = c_rasterizer::get_device();
    if (!device) return false;
    if (device != slot.device) {
        slot.device = device;
        slot.texture = nullptr;
    }
    if (slot.texture)
        return true;

    s_port_image_info info = {};
    uint32_t *pixels = nullptr;
    if (!port_image_decode(slot.png, slot.png_size, &info, &pixels) || !pixels)
        return false;

    if (info.width == 0 || info.height == 0) {
        free(pixels);
        return false;
    }

    IDirect3DTexture9 *tex = static_cast<IDirect3DTexture9 *>(D3DDevice_CreateTexture(
        info.width, info.height, 1, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, D3DRTYPE_TEXTURE));
    if (!tex) {
        free(pixels);
        return false;
    }

    D3DLOCKED_RECT lock = {};
    tex->LockRect(0, &lock, NULL, 0);
    const bool ok = lock.pBits && lock.Pitch >= (int)(info.width * sizeof(uint32_t));
    if (ok) {
        uint32_t *dest = static_cast<uint32_t *>(lock.pBits);
        const unsigned int pitch = (unsigned int)lock.Pitch / sizeof(uint32_t);
        for (unsigned int y = 0; y < info.height; ++y) {
            const uint32_t *row = pixels + y * info.width;
            for (unsigned int x = 0; x < info.width; ++x)
                dest[XGAddress2DTiledOffset(x, y, pitch, sizeof(uint32_t))] = row[x];
        }
    }
    if (lock.pBits)
        tex->UnlockRect(0);
    free(pixels);

    if (!ok) {
        void *storage = reinterpret_cast<void *>(static_cast<size_t>(tex->Format.BaseAddress) << 12);
        // The probe SDK leaves texture storage allocated when it releases the reference.
        if (D3DResource_Release(tex) == 0) {
            XPhysicalFree(storage);
            HeapFree(GetProcessHeap(), 0, tex);
        }
        return false;
    }

    slot.texture = tex;
    // Callers keep this descriptor after releasing the mutex, including across uploads.
    if (!slot.bitmap_initialized) {
        if (orig_bitmap)
            slot.bm_data = *orig_bitmap;
        slot.bm_data.width = (short)info.width;
        slot.bm_data.height = (short)info.height;
        slot.bm_data.mipmap_count = 1;
        slot.bm_data.format = 11; // _bitmap_format_a8r8g8b8
        slot.bitmap_initialized = true;
    }
    return true;
}

} // namespace

bool port_odst_hd_logo_get_texture(long tag_index, long index, const bitmap_data *orig_bitmap,
    c_rasterizer_texture_ref *out_element, const bitmap_data **out_entry, __int64 *out_datum)
{
    if (index != 0 || tag_index == -1 || !port_config_hd_text())
        return false;

    const logo_lock_guard lock(g_logo_mutex);
    if (!scan_mainmenu_for_logo_tags())
        return false;
    for (auto &slot : g_logo_slots) {
        if (tag_index == slot.tag_index) {
            if (!ensure_logo_texture_uploaded(slot, orig_bitmap))
                return false;
            if (out_datum) *out_datum = 0;
            *out_entry = &slot.bm_data;
            *out_element = c_rasterizer_texture_ref((D3DBaseTexture *)slot.texture);
            return true;
        }
    }
    return false;
}

extern "C" const void *port_odst_motd_icon_png(const char *version, unsigned int *out_size)
{
    struct motd_icon_entry {
        const unsigned char *data;
        unsigned int size;
    };
    static const motd_icon_entry k_icons[4] = {
        { k_superintendent_neutral_png,   (unsigned int)sizeof(k_superintendent_neutral_png) },
        { k_superintendent_happy_png,     (unsigned int)sizeof(k_superintendent_happy_png) },
        { k_superintendent_skeptical_png, (unsigned int)sizeof(k_superintendent_skeptical_png) },
        { k_superintendent_blinking_png,  (unsigned int)sizeof(k_superintendent_blinking_png) },
    };

    unsigned int index = 0;
    const char *override_env = getenv("ODST_MOTD_ICON");
    if (override_env && override_env[0] >= '0' && override_env[0] <= '3' && override_env[1] == '\0') {
        index = (unsigned int)(override_env[0] - '0');
    } else if (version && version[0] != '\0') {
        // Deterministically cycle +1 through the 4 expressions on each version/release bump.
        unsigned int sum = 0;
        bool has_digits = false;
        const char *p = version;
        while (*p) {
            if (*p >= '0' && *p <= '9') {
                has_digits = true;
                unsigned int num = 0;
                while (*p >= '0' && *p <= '9') {
                    num = num * 10u + (unsigned int)(*p - '0');
                    ++p;
                }
                sum += num;
            } else {
                ++p;
            }
        }
        if (has_digits) {
            index = sum & 3u;
        } else {
            unsigned int hash = 2166136261u;
            for (const unsigned char *q = (const unsigned char *)version; *q; ++q)
                hash = (hash ^ *q) * 16777619u;
            index = hash & 3u;
        }
    }

    if (out_size)
        *out_size = k_icons[index].size;
    return k_icons[index].data;
}

#endif
