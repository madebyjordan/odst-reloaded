#pragma once

#include <string.h>

// ODST Matchmaking hopper catalog, variant encoding, and progressive fallback helpers.
// Layers cleanly on top of Halo 3's BLF hopper + matchmaking life-cycle stack.
//
// Playlists (category 5: "Matchmaking"):
//   - 0x0401: Firefight  (_gui_game_mode_survival, all 10 Firefight arenas)
//   - 0x0402: Campaign   (_gui_game_mode_campaign, all playable ODST Campaign missions)
//
// Difficulty (Easy=0, Normal=1, Heroic=2, Legendary=3) is selected separately in the
// Matchmaking lobby via the native difficulty picker and stored on the squad/group session.
//
// Wire Search Buckets (Xbox Live online property 28 only):
//   0x0410..0x0413 -> Firefight (Easy..Legendary)
//   0x0414..0x0417 -> Campaign  (Easy..Legendary)
// Hosts advertise their exact (playlist, difficulty) bucket. Seekers first query their exact
// bucket; if waiting too long, they expand to any difficulty within the SAME playlist only
// (Firefight never matches with Campaign). When matched, the group session carries the
// gathering host's difficulty so everyone plays the host's selection.

enum e_odst_firefight_hopper_id
{
    k_odst_firefight_hopper_category_id   = 5,
    k_odst_matchmaking_hopper_firefight   = 0x0401, // Firefight (all 10 arenas)
    k_odst_matchmaking_hopper_campaign    = 0x0402, // Campaign (playable missions)
    k_odst_matchmaking_hopper_count       = 2,

    // Legacy alias kept for source compatibility
    k_odst_firefight_hopper_heroic        = k_odst_matchmaking_hopper_firefight,
    k_odst_firefight_hopper_count         = k_odst_matchmaking_hopper_count,

    // Online directory property-28 search buckets: base + playlist_idx*4 + difficulty
    k_odst_matchmaking_wire_hopper_base   = 0x0410,
    k_odst_matchmaking_wire_hopper_end    = 0x0417,

    // Default fallback expansion threshold (milliseconds)
    k_odst_matchmaking_expand_diff_ms     = 15000, // 15s: expand to any difficulty in the same playlist
};

enum e_odst_matchmaking_fallback_phase
{
    _odst_matchmaking_fallback_exact      = 0,
    _odst_matchmaking_fallback_difficulty = 1,
};

struct s_odst_firefight_hopper_preset
{
    unsigned short identifier;
    unsigned char is_campaign;  // 0 = Firefight (_gui_game_mode_survival), 1 = Campaign (_gui_game_mode_campaign)
    unsigned char default_difficulty; // 0=Easy, 1=Normal, 2=Heroic, 3=Legendary
    unsigned long secondary_skulls;
    const char *name;
    const char *description;
};

static inline const s_odst_firefight_hopper_preset *odst_firefight_matchmaking_get_presets(long *out_count)
{
    static const s_odst_firefight_hopper_preset k_presets[k_odst_matchmaking_hopper_count] = {
        {
            k_odst_matchmaking_hopper_firefight,
            0, // Firefight
            2, // Heroic default
            0,
            "Firefight",
            "Hold out against escalating Covenant waves across all 10 New Mombasa Firefight arenas. Up to 4 players.",
        },
        {
            k_odst_matchmaking_hopper_campaign,
            1, // Campaign
            2, // Heroic default
            0,
            "Campaign",
            "Play Halo 3: ODST Campaign missions cooperatively across New Mombasa. Up to 4 players.",
        },
    };
    if (out_count)
        *out_count = k_odst_matchmaking_hopper_count;
    return k_presets;
}

static inline const s_odst_firefight_hopper_preset *odst_firefight_matchmaking_find_preset(unsigned short hopper_id)
{
    long count = 0;
    const s_odst_firefight_hopper_preset *presets = odst_firefight_matchmaking_get_presets(&count);
    for (long i = 0; i < count; ++i)
    {
        if (presets[i].identifier == hopper_id)
            return &presets[i];
    }
    return 0;
}

static inline bool odst_matchmaking_is_custom_hopper(unsigned short hopper_id)
{
    return odst_firefight_matchmaking_find_preset(hopper_id) != 0;
}

static inline bool odst_firefight_matchmaking_is_survival_hopper(unsigned short hopper_id)
{
    return odst_matchmaking_is_custom_hopper(hopper_id);
}

static inline bool odst_matchmaking_is_campaign_hopper(unsigned short hopper_id)
{
    const s_odst_firefight_hopper_preset *preset = odst_firefight_matchmaking_find_preset(hopper_id);
    return preset && preset->is_campaign != 0;
}

static inline bool odst_matchmaking_is_firefight_hopper(unsigned short hopper_id)
{
    const s_odst_firefight_hopper_preset *preset = odst_firefight_matchmaking_find_preset(hopper_id);
    return preset && preset->is_campaign == 0;
}

static inline unsigned short odst_matchmaking_other_hopper(unsigned short hopper_id)
{
    return odst_matchmaking_is_campaign_hopper(hopper_id)
        ? (unsigned short)k_odst_matchmaking_hopper_firefight
        : (unsigned short)k_odst_matchmaking_hopper_campaign;
}

static inline long odst_matchmaking_clamp_difficulty(long difficulty)
{
    if (difficulty < 0 || difficulty > 3)
        return 2; // Heroic
    return difficulty;
}

static inline const wchar_t *odst_matchmaking_difficulty_name(long difficulty)
{
    switch (odst_matchmaking_clamp_difficulty(difficulty))
    {
    case 0: return L"Easy";
    case 1: return L"Normal";
    case 2: return L"Heroic";
    case 3: return L"Legendary";
    default: return L"Heroic";
    }
}

static inline long odst_firefight_matchmaking_hopper_difficulty(unsigned short hopper_id)
{
    const s_odst_firefight_hopper_preset *preset = odst_firefight_matchmaking_find_preset(hopper_id);
    return preset ? (long)preset->default_difficulty : 2;
}

static inline long odst_firefight_matchmaking_hopper_preview_map_id(unsigned short hopper_id)
{
    switch (hopper_id)
    {
    case k_odst_matchmaking_hopper_firefight: return 6100; // sc100 (Crater / Tayari Plaza)
    case k_odst_matchmaking_hopper_campaign:  return 5000; // h100  (Mombasa Streets)
    default:                                  return 6100;
    }
}

// Encode (logical_hopper, difficulty) into Xbox Live online property-28 search bucket.
static inline unsigned short odst_matchmaking_encode_search_hopper(unsigned short logical_hopper, long difficulty)
{
    long playlist_idx = odst_matchmaking_is_campaign_hopper(logical_hopper) ? 1 : 0;
    long diff = odst_matchmaking_clamp_difficulty(difficulty);
    return (unsigned short)(k_odst_matchmaking_wire_hopper_base + playlist_idx * 4 + diff);
}

static inline bool odst_matchmaking_decode_search_hopper(
    unsigned short wire_hopper, unsigned short *out_logical_hopper, long *out_difficulty)
{
    if (wire_hopper < k_odst_matchmaking_wire_hopper_base || wire_hopper > k_odst_matchmaking_wire_hopper_end)
        return false;
    unsigned short offset = (unsigned short)(wire_hopper - k_odst_matchmaking_wire_hopper_base);
    if (out_logical_hopper)
        *out_logical_hopper = (offset >= 4) ? (unsigned short)k_odst_matchmaking_hopper_campaign
                                            : (unsigned short)k_odst_matchmaking_hopper_firefight;
    if (out_difficulty)
        *out_difficulty = (long)(offset & 3);
    return true;
}

// Difficulty search order: preferred first, then nearest difficulties.
static inline void odst_matchmaking_difficulty_order(long preferred_diff, long out_order[4])
{
    switch (odst_matchmaking_clamp_difficulty(preferred_diff))
    {
    case 0: out_order[0] = 0; out_order[1] = 1; out_order[2] = 2; out_order[3] = 3; break;
    case 1: out_order[0] = 1; out_order[1] = 2; out_order[2] = 0; out_order[3] = 3; break;
    case 2: out_order[0] = 2; out_order[1] = 1; out_order[2] = 3; out_order[3] = 0; break;
    case 3: out_order[0] = 3; out_order[1] = 2; out_order[2] = 1; out_order[3] = 0; break;
    default: out_order[0] = 2; out_order[1] = 1; out_order[2] = 3; out_order[3] = 0; break;
    }
}

// Progressive same-playlist difficulty fallback search target selection:
//   Phase 0 (elapsed < diff_expand_ms): exact (logical_hopper, preferred_diff)
//   Phase 1 (elapsed >= diff_expand_ms): rotate all 4 difficulties within logical_hopper only
static inline unsigned short odst_matchmaking_pick_fallback_search_hopper(
    unsigned short logical_hopper, long preferred_diff, long elapsed_ms, long probe_index,
    long diff_expand_ms, long *out_phase)
{
    long diff = odst_matchmaking_clamp_difficulty(preferred_diff);
    if (elapsed_ms < 0)
        elapsed_ms = 0;
    if (probe_index < 0)
        probe_index = 0;

    if (elapsed_ms < diff_expand_ms)
    {
        if (out_phase)
            *out_phase = _odst_matchmaking_fallback_exact;
        return odst_matchmaking_encode_search_hopper(logical_hopper, diff);
    }

    long order[4];
    odst_matchmaking_difficulty_order(diff, order);
    if (out_phase)
        *out_phase = _odst_matchmaking_fallback_difficulty;
    return odst_matchmaking_encode_search_hopper(logical_hopper, order[probe_index % 4]);
}

static inline void odst_firefight_matchmaking_append_uint(char *out, long out_size, long &pos, unsigned long val)
{
    char digits[24];
    long n = 0;
    do
    {
        digits[n++] = (char)('0' + (val % 10));
        val /= 10;
    } while (val > 0 && n < 24);
    while (n > 0 && pos + 1 < out_size)
        out[pos++] = digits[--n];
}

static inline void odst_matchmaking_format_variant(
    char *out, long out_size, bool is_campaign, long difficulty, short insertion_point, unsigned long secondary_skulls)
{
    if (!out || out_size <= 0)
        return;
    long pos = 0;
    const char *p0 = is_campaign ? "cp_d" : "ff_d";
    while (*p0 && pos + 1 < out_size) out[pos++] = *p0++;
    odst_firefight_matchmaking_append_uint(out, out_size, pos,
        (unsigned long)odst_matchmaking_clamp_difficulty(difficulty));
    const char *p1 = "_i";
    while (*p1 && pos + 1 < out_size) out[pos++] = *p1++;
    odst_firefight_matchmaking_append_uint(out, out_size, pos, insertion_point < 0 ? 0UL : (unsigned long)insertion_point);
    const char *p2 = "_s";
    while (*p2 && pos + 1 < out_size) out[pos++] = *p2++;
    odst_firefight_matchmaking_append_uint(out, out_size, pos, secondary_skulls);
    out[pos] = '\0';
}

static inline void odst_firefight_matchmaking_format_variant(
    char *out, long out_size, long difficulty, short insertion_point, unsigned long secondary_skulls)
{
    odst_matchmaking_format_variant(out, out_size, false, difficulty, insertion_point, secondary_skulls);
}

static inline bool odst_firefight_matchmaking_parse_uint(const char *&p, unsigned long *out_val)
{
    if (!p || *p < '0' || *p > '9')
        return false;
    unsigned long v = 0;
    while (*p >= '0' && *p <= '9')
    {
        v = v * 10 + (unsigned long)(*p - '0');
        ++p;
    }
    *out_val = v;
    return true;
}

static inline bool odst_matchmaking_parse_variant_ex(
    const char *name, bool *out_is_campaign, long *out_difficulty, short *out_insertion_point, unsigned long *out_secondary_skulls)
{
    if (!name)
        return false;
    bool is_campaign = false;
    if (name[0] == 'f' && name[1] == 'f' && name[2] == '_' && name[3] == 'd')
        is_campaign = false;
    else if (name[0] == 'c' && name[1] == 'p' && name[2] == '_' && name[3] == 'd')
        is_campaign = true;
    else
        return false;

    const char *p = name + 4;
    unsigned long diff = 2;
    unsigned long ins = 0;
    unsigned long skulls = 0;
    if (!odst_firefight_matchmaking_parse_uint(p, &diff))
        return false;
    if (p[0] != '_' || p[1] != 'i')
        return false;
    p += 2;
    if (!odst_firefight_matchmaking_parse_uint(p, &ins))
        return false;
    if (p[0] == '_' && p[1] == 's')
    {
        p += 2;
        odst_firefight_matchmaking_parse_uint(p, &skulls);
    }
    if (diff > 3)
        diff = 2;
    if (ins >= 9)
        ins = 0;
    if (out_is_campaign)
        *out_is_campaign = is_campaign;
    if (out_difficulty)
        *out_difficulty = (long)diff;
    if (out_insertion_point)
        *out_insertion_point = (short)ins;
    if (out_secondary_skulls)
        *out_secondary_skulls = skulls;
    return true;
}

static inline bool odst_firefight_matchmaking_parse_variant(
    const char *name, long *out_difficulty, short *out_insertion_point, unsigned long *out_secondary_skulls)
{
    return odst_matchmaking_parse_variant_ex(name, 0, out_difficulty, out_insertion_point, out_secondary_skulls);
}

#if defined(HALO3_64BIT)
extern "C" {
long odst_matchmaking_get_preferred_difficulty(void);
void odst_matchmaking_set_preferred_difficulty(long difficulty);
bool odst_matchmaking_refresh_game_set_for_difficulty(unsigned short hopper_identifier, long difficulty);
long odst_matchmaking_get_search_fallback_phase(void);
void odst_matchmaking_set_search_fallback_phase(long phase);
long odst_matchmaking_get_fallback_diff_ms(void);
}
#endif
