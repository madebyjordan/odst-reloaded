// Halo 3: ODST string ids renumbered into Halo 3's (see string_id_map.h).
#include "string_id_map.h"

#include "data_crt.h"

namespace {

struct s_h3_string_id {
    uint64_t hash;
    uint32_t string_id;
};

#include "string_id_h3_table.inc"

// ODST's namespace set starts in its string index (the shaderpack and TagTool's ODST StringIdResolver agree).
const uint32_t k_odst_set_starts[9] = {0xd4b, 0x519, 0xba3, 0xc3e, 0xce2, 0xc96, 0xcf7, 0xd26, 0xd3e};
const uint32_t k_unknown_base = 0x8000;
const uint32_t k_overflow_base = 0x4000;
const uint32_t k_max_strings = 0x10000 - k_overflow_base;

uint32_t g_map[k_max_strings];
uint32_t g_count;
uint32_t g_known;

uint64_t fnv1a64(const char *text, const char *end)
{
    uint64_t hash = 0xcbf29ce484222325ull;
    for (; text < end && *text; text++)
        hash = (hash ^ (uint8_t)*text) * 0x100000001b3ull;
    return hash;
}

uint32_t load_be32(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

uint32_t odst_set_of_index(uint32_t index)
{
    if (index < k_odst_set_starts[1] || index >= k_odst_set_starts[0])
        return 0;
    uint32_t best = 1;
    for (uint32_t set = 2; set < 9; set++)
        if (k_odst_set_starts[set] <= index && k_odst_set_starts[set] > k_odst_set_starts[best])
            best = set;
    return best;
}

// The Halo 3 id of a text, preferring one in the same namespace set; 0xffffffff when Halo 3 has none.
uint32_t h3_string_id(uint64_t hash, uint32_t set)
{
    uint32_t lo = 0, hi = K_H3_STRING_ID_COUNT;
    while (lo < hi) {
        const uint32_t mid = (lo + hi) / 2;
        if (k_h3_string_ids[mid].hash < hash)
            lo = mid + 1;
        else
            hi = mid;
    }
    uint32_t found = 0xffffffffu;
    for (uint32_t i = lo; i < K_H3_STRING_ID_COUNT && k_h3_string_ids[i].hash == hash; i++) {
        const uint32_t id = k_h3_string_ids[i].string_id;
        if (((id >> 16) & 0xff) == set)
            return id;
        if (found == 0xffffffffu)
            found = id;
    }
    return found;
}

} // namespace

extern "C" int PORT_MS_ABI port_string_id_map_build(const void *indices_be, uint32_t count, const char *text,
    uint32_t text_size)
{
    g_count = 0;
    g_known = 0;
    if (!indices_be || !text || count == 0 || count > k_max_strings)
        return 0;
    const uint8_t *indices = (const uint8_t *)indices_be;
    for (uint32_t index = 0; index < count; index++) {
        const uint32_t offset = load_be32(indices + 4u * index);
        uint32_t mapped = 0xffffffffu;
        if (offset < text_size && text[offset])
            mapped = h3_string_id(fnv1a64(text + offset, text + text_size), odst_set_of_index(index));
        if (mapped != 0xffffffffu)
            g_known++;
        else if (index < 0x10000 - k_unknown_base)
            mapped = k_unknown_base + index;
        else
            mapped = k_overflow_base + (index - (0x10000 - k_unknown_base));
        g_map[index] = mapped;
    }
    g_map[0] = 0; // the empty string stays 0
    g_count = count;
    return 1;
}

extern "C" void PORT_MS_ABI port_string_id_map_clear(void)
{
    g_count = 0;
    g_known = 0;
}

extern "C" uint32_t PORT_MS_ABI port_string_id_translate(uint32_t odst_string_id)
{
    if (g_count == 0 || odst_string_id == 0 || odst_string_id == 0xffffffffu)
        return odst_string_id;
    const uint32_t set = (odst_string_id >> 16) & 0xff, index = odst_string_id & 0xffff;
    uint32_t global;
    if (set == 0)
        global = index < k_odst_set_starts[1] ? index : index - k_odst_set_starts[1] + k_odst_set_starts[0];
    else if (set < 9)
        global = k_odst_set_starts[set] + index;
    else
        return odst_string_id;
    if (global >= g_count)
        return odst_string_id;
    return (odst_string_id & 0xff000000u) | g_map[global];
}

extern "C" void PORT_MS_ABI port_string_id_map_stats(uint32_t *count, uint32_t *known)
{
    if (count)
        *count = g_count;
    if (known)
        *known = g_known;
}
