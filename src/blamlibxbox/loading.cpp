// blamlibxbox/loading.obj: from the records 0x843f0 0x1efd58 0x1efe08 0x1f0188 0x1f0370 0x1f0998
// @flags /TP /O2 /Oc
#include "bink/bink_playback_types.h"
#include "game/game_progression.h"
#include "game/odst_campaign_maps.h"
#include "game/game_types.h"
#include "math/real_math_constants.h"
#include "shell/utility_drive.h"
#include "memory/tls_globals.h"
#include <string.h>
#include "game/game_globals_storage.h"
#include "networking/logic/network_session_interface.h"
#include "cache/cache_files_windows.h"
#include "cache/cache_file_progress_types.h"
#include "cache/cache_files_pending_load_types.h"
#include "main/main.h"
#include "main/main_game.h"
#include "saved_games/game_state_xenon.h"
#include "saved_games/game_state_xenon_types.h"
#include "main/loading.h"
#include "main/loading_progress.h"
#include "tag_files/tag_resource_cache_paging.h"
#include "bink/bink_playback.h"
#include "main/levels.h"
#include "main/levels_globals.h"
#include "cseries/crt_xdk.h"
#include "scenario/scenario_tag.h"
#include "cache/geometry_globals.h"
#include "scenario/scenario.h"
#include "game/game_globals.h"
#include "game/game_globals_inline.h"
#include "simulation/simulation.h"
#include "cache/cache_files_windows_paths.h"
#include "interface/user_interface_global_flags_types.h"
#include "main/levels_map_datum_types.h"
#include "cache/cache_file_tag_resource_runtime_interface.h"
#include "cache/tag_resource_page_table.h"
#include "cache/tag_resource_cache_new.h"
#include "main/game_preferences_types.h"
#include "main/game_preferences_game_setup.h"
#include "interface/gui_screen_pregame_lobby_mapeditor_types.h"
#include "interface/gui_game_mode_types.h"
#include "interface/gui_pregame_setup_manager_types.h"
#include "interface/user_interface_session.h"
#include "game/game_state_accessors.h"
// @address 0x8a1ead g_utility_drive_mounted
// @address 0x74b898 g_geometry_globals
// @address 0x96e058 ?g_level_globals@@3Us_levels_globals@@A
// @address 0x1f0998 loading_update_progress
// @address 0x81ac8 cache_files_windows_idle

struct s_cache_files_windows_load_status;
extern "C" bool cache_files_windows_is_caching_enabled();
extern "C" {
// @address 0x7db5ec g_loading_progress
loading_progress_globals g_loading_progress = {};
}

// @address 0x8973c0 g_loading_map_path_cache
extern "C" { loading_map_path_cache g_loading_map_path_cache; }

// @address 0x843f0 loading_get_campaign_map
extern "C" void loading_get_campaign_map(int *campaign_id, int *map_id)
{
    const s_gui_game_setup_storage *setup = global_preferences_get_game_setup_storage();
    if (setup && setup->campaign_settings.valid &&
        setup->campaign_settings.campaign_id != _campaign_id_none && setup->campaign_settings.map_id != _map_id_none) {
        *campaign_id = setup->campaign_settings.campaign_id;
        *map_id = setup->campaign_settings.map_id;
    } else {
        *campaign_id = k_campaign_intro_campaign_id;
        *map_id = k_campaign_intro_map_id;
    }
}
// @address 0x1efd58 get_next_scenario_path
char *get_next_scenario_path(char *path,long path_size)
{
    const game_globals_storage *globals = tls_game_globals();
    path[0] = 0;
    if (globals && globals->options.game_mode == 1) {
        const game_options *options = &globals->options;
        long campaign = options->campaign_id;
        long map = options->map_id;
        if (campaign == -1) campaign = levels_find_campaign_for_map_name(options->scenario_path);
        if (campaign != -1) {
            e_map_id next_map = levels_get_campaign_next_map_id((e_campaign_id)campaign,(e_map_id)map);
            if (next_map != _map_id_none) {
                levels_map_datum level;
                if (levels_try_and_get_datum((s_data_array *)g_level_globals.map_levels,next_map,(s_datum *)&level)) csstrnzcpy(path,level.name,path_size);
            }
        }
    }
    return path;
}
static __forceinline bool loading_bink_playing()
{
    return bink_globals.active && bink_globals.enabled;
}
static __forceinline long loading_cached_level(const char *path)
{
    long cached = cache_files_windows_get_active_map_level(path);
    if (cached == -1)
        cached = cache_files_windows_get_pending_map_level(path);
    return cached;
}
static __forceinline void next_scenario_path_set(s_next_scenario_path *path, const char *source, long type)
{
    strncpy(path->path, source, 256);
    path->type = type;
    path->path[255] = 0;
}

// ODST 0x82374500
static e_gui_game_mode loading_get_lobby_mode()
{
    if (user_interface_squad_exists())
        return network_life_cycle_squad_session_get_ui_game_mode();
    if (game_in_progress() && game_is_ui_shell())
        return (e_gui_game_mode)g_pregame_setup_manager.get_pending_setup()->mode;
    return _gui_game_mode_none;
}

static bool loading_get_saved_lobby_map(e_gui_game_mode mode, e_campaign_id *campaign_id, e_map_id *map_id)
{
    const s_gui_game_setup_storage *setup = global_preferences_get_game_setup_storage();
    if (!setup)
        return false;
    if (mode == _gui_game_mode_survival) {
        const s_survival_setup_data *survival = global_preferences_get_survival_setup();
        if (!survival->valid)
            return false;
        *campaign_id = (e_campaign_id)survival->campaign_id;
        *map_id = (e_map_id)survival->map_id;
        return true;
    }

    const s_game_preferences_mode_settings &settings = setup->serialized_settings;
    const char *variant_data = 0;
    switch (mode) {
    case _gui_game_mode_campaign:
        if (!setup->campaign_settings.valid)
            return false;
        *campaign_id = setup->campaign_settings.campaign_id;
        *map_id = setup->campaign_settings.map_id;
        return true;
    case _gui_game_mode_multiplayer: {
        const s_custom_setup_data *custom = reinterpret_cast<const s_custom_setup_data *>(settings.multiplayer_settings);
        if (custom->valid)
            variant_data = custom->map_variant_data;
        break;
    }
    case _gui_game_mode_mapeditor: {
        const s_mapeditor_setup_data *editor = reinterpret_cast<const s_mapeditor_setup_data *>(settings.map_editor_settings);
        if (editor->valid)
            variant_data = editor->map_variant_data;
        break;
    }
    case _gui_game_mode_theater: {
        const s_theater_setup_data *theater = reinterpret_cast<const s_theater_setup_data *>(settings.theater_settings);
        if (!theater->valid)
            return false;
        *campaign_id = (e_campaign_id)theater->film.campaign_id;
        *map_id = (e_map_id)theater->film.map_id;
        return true;
    }
    default:
        return false;
    }

    if (!variant_data || !map_variant_is_valid(reinterpret_cast<const s_map_variant_validation *>(variant_data)))
        return false;
    *campaign_id = _campaign_id_none;
    *map_id = reinterpret_cast<const c_map_variant *>(variant_data)->m_map_id;
    return true;
}

static void loading_get_campaign_prefetch_path(s_next_scenario_path *path)
{
    char name[256] = {};
    bool prepare_requested = false;
    bool allow_linear_fallback = true;
    const game_globals_storage *globals = tls_game_globals();
    if (globals && globals->options.game_mode == 1 && simulation_starting_up()) {
        const long prepared_index = game_progression_find_map(globals->prepared_campaign_level);
        const s_game_progression_map *destination = game_progression_get_map(prepared_index);
        if (prepared_index != NONE) {
            prepare_requested = globals->campaign_level_prepare_requested;
        } else if (global_game_globals && global_game_globals->game_progression_globals.index != NONE) {
            const s_game_progression_definition *progression = TAG_GET('gpdt', const s_game_progression_definition,
                global_game_globals->game_progression_globals.index);
            if (progression) {
                const s_game_progression_map *maps = (const s_game_progression_map *)progression->maps.address;
                const s_game_progression_map *hub = 0;
                const s_game_progression_map *current = 0;
                for (long index = 0; index < progression->maps.count; ++index) {
                    const s_game_progression_map *map = &maps[index];
                    if (!hub && map->type == _game_progression_map_is_hub)
                        hub = map;
                    if (map->campaign_id == globals->options.campaign_id && map->map_id == globals->options.map_id)
                        current = map;
                }
                if (current) {
                    allow_linear_fallback = current->type == _game_progression_map_default;
                    if (current->type == _game_progression_map_returns_to_hub)
                        destination = hub;
                }
            }
        }
        if (destination)
            csstrnzcpy(name, destination->scenario_path, sizeof(name));
    }
    if (name[0] == 0 && allow_linear_fallback)
        get_next_scenario_path(name, sizeof(name));
    if (name[0] != 0 && (prepare_requested || !cache_files_windows_is_caching_enabled()))
        next_scenario_path_set(path, name, 1);
}

// @address 0x1efe08 loading_get_next_scenario_path
extern "C" bool loading_get_next_scenario_path(s_next_scenario_path *result)
{
    scenario *current = global_scenario;
    bool has_scenario = current != 0;
    bool is_mainmenu = false;
    bool is_campaign = false;
    long intro_state = cache_files_windows_get_map_status(k_campaign_intro_scenario_path);
    bool is_intro;
    {
        int campaign_id;
        int map_id;
        loading_get_campaign_map(&campaign_id, &map_id);
        is_intro = campaign_id == k_campaign_intro_campaign_id && map_id == k_campaign_intro_map_id;
    }
    bool matchmaking = network_life_cycle_in_matchmaking();
    e_campaign_id selected_campaign_id;
    e_map_id selected_map_id;
    const e_gui_game_mode lobby_mode = loading_get_lobby_mode();
    const bool has_session_map = network_life_cycle_session_get_map(&selected_campaign_id, &selected_map_id);
    const bool direct_campaign_launch = !has_session_map && !has_scenario && main_game_globals.game_change_in_progress &&
        !main_game_globals.game_unload_pending && main_game_globals.options.game_mode == 1 &&
        main_game_globals.options.map_id != _map_id_none;
    if (direct_campaign_launch) {
        // A direct campaign launch has no lobby selection. Its foreground
        // map and the intro can share ODST's single class-6 cache slot.
        is_intro = main_game_globals.options.campaign_id == k_campaign_intro_campaign_id &&
                   main_game_globals.options.map_id == k_campaign_intro_map_id;
    } else if (has_session_map || loading_get_saved_lobby_map(lobby_mode, &selected_campaign_id, &selected_map_id)) {
        is_intro = is_intro && selected_map_id == k_campaign_intro_map_id;
        if (!matchmaking) {
            levels_map_datum level;
            matchmaking = levels_try_and_get_datum((s_data_array *)g_level_globals.multiplayer_levels, selected_map_id, (s_datum *)&level);
        }
    }
    if (has_scenario) {
        is_mainmenu = current->type == _scenario_type_mainmenu;
        is_campaign = current->type == _scenario_type_campaign;
    }
    s_next_scenario_path path = {};
    path.has_path = true;
    const game_globals_storage *globals = tls_game_globals();
    const bool is_survival = game_is_active() && globals->options.game_mode == 1 && globals->options.survival_mode_enabled;
    if (cache_files_windows_get_map_status("levels\\shared\\shared\\shared") == 0)
        next_scenario_path_set(&path, "levels\\shared\\shared\\shared", 5);
    else if (cache_files_windows_get_map_status("levels\\ui\\mainmenu\\mainmenu") == 0)
        next_scenario_path_set(&path, "levels\\ui\\mainmenu\\mainmenu", 6);
    else if (matchmaking)
        path.matchmaking = true;
    else if ((is_mainmenu || !has_scenario) && is_intro && (intro_state == 0 || intro_state == 1))
        next_scenario_path_set(&path, k_campaign_intro_scenario_path, 4);
    else if (is_mainmenu && !is_intro && loading_cached_level(k_campaign_intro_scenario_path) == 4) {
        path.has_path = false;
        next_scenario_path_set(&path, k_campaign_intro_scenario_path, 0);
    }
    else if (cache_files_windows_get_map_status("levels\\shared\\shared\\campaign") == 0)
        next_scenario_path_set(&path, "levels\\shared\\shared\\campaign", 3);
    else if (is_campaign && !is_survival) {
        loading_get_campaign_prefetch_path(&path);
    }
    else if (is_mainmenu && !is_survival && !loading_bink_playing()) {
        char map_name[sizeof(g_loading_map_path_cache.path)] = {};
        if (loading_get_saved_lobby_map(lobby_mode, &selected_campaign_id, &selected_map_id))
            levels_get_map_scenario_path(selected_campaign_id, selected_map_id, map_name, sizeof(path.path));
        if (map_name[0] == 0) {
            int campaign;
            int map;
            loading_get_campaign_map(&campaign, &map);
            if (campaign == g_loading_map_path_cache.campaign && map == g_loading_map_path_cache.map) {
                memcpy(map_name, g_loading_map_path_cache.path, sizeof(map_name));
            }
            else {
                levels_get_map_scenario_path(campaign, map, map_name, sizeof(path.path));
                memcpy(g_loading_map_path_cache.path, map_name, sizeof(map_name));
                g_loading_map_path_cache.campaign = campaign;
                g_loading_map_path_cache.map = map;
            }
        }
        if (map_name[0] != 0)
            next_scenario_path_set(&path, map_name, 0);
    }
    if (result)
        *result = path;
    return path.path[0] != 0 || path.matchmaking;
}
// @rdata 0x8202490c k_loading_progress_epsilon
static const float k_loading_progress_epsilon = 0.0001f;

static const s_cache_file_header *loading_get_progress_header(const char *path)
{
    const long file_index = game_state_xenon_find_file_by_path(path);
    if (file_index != NONE)
        return &xenon_game_state_globals.files[file_index].header;

    const s_cache_files_windows_pending_load &copy = g_cache_files_windows_pending_load;
    // The pending header is in disk order while the destination write is outstanding.
    if (copy.countdown >= _cache_file_copy_verify_size && copy.countdown < _cache_file_copy_cancel &&
        copy.countdown != _cache_file_copy_header_written && cache_files_windows_get_active_map_level(path) != NONE)
        return &copy.header;

    return 0;
}

static void loading_initialize_progress_totals(const s_cache_file_header *header, long zone_set_index)
{
    // Disc 1 cache header, as read by 0x8239b128. The port's header conversion already swaps the size words.
    enum
    {
        k_zone_count_offset = 0x27c4 - offsetof(s_cache_file_header, header_padding),
        k_zone_resource_sizes_offset = 0x27cc - offsetof(s_cache_file_header, header_padding),
        k_zone_record_size = 0xb4,
        k_maximum_zone_count = (sizeof(header->header_padding) - k_zone_resource_sizes_offset) / k_zone_record_size,
    };
    unsigned long resource_sizes[2] = {};
    const unsigned char zone_count = header->header_padding[k_zone_count_offset];
    if (header->saved_game_data && zone_set_index >= 0 && zone_set_index < zone_count && zone_set_index < k_maximum_zone_count)
        memcpy(resource_sizes, header->header_padding + k_zone_resource_sizes_offset + zone_set_index * k_zone_record_size,
            sizeof(resource_sizes));

    const unsigned int mounted = g_utility_drive_mounted != 0;
    g_loading_progress.maximum[1] = g_loading_progress.current[1] = (float)header->total_tags_size;
    g_loading_progress.current[2] = (float)resource_sizes[mounted];
    g_loading_progress.maximum[2] = (float)resource_sizes[1 - mounted];
}

void loading_update_progress(unsigned int units)
{
    if (!g_loading_progress.visible)
        return;

    const char *path = g_loading_progress.scenario_path;
    if (path && g_loading_progress.maximum[1] == 0.0f && g_loading_progress.maximum[2] == 0.0f) {
        const s_cache_file_header *header = loading_get_progress_header(path);
        if (!header)
            return;
        long zone_set_index = 0;
        const game_options &pending_options = main_game_globals.options;
        if (pending_options.scenario_path[0] != 0 && cache_files_windows_test_map_paths_equal(path, pending_options.scenario_path))
            zone_set_index = pending_options.initial_zone_set_index;
        loading_initialize_progress_totals(header, zone_set_index);
    }

    const long stage = g_loading_progress.stage;
    if (stage < 0 || stage >= 3)
        return;

    const float weights[3][2] = { {0.0f, 8388608.0f}, {8388608.0f, 16777216.0f}, {8388608.0f, 16777216.0f} };
    const unsigned int mounted = g_utility_drive_mounted != 0;
    const float maximum = g_loading_progress.maximum[stage];
    float value = (float)units;
    g_loading_progress.maximum[stage] = value > maximum ? value : maximum;
    g_loading_progress.current[stage] = value;
    float total = 0.0f;
    float remaining = 0.0f;
    for (long index = 0; index < 3; ++index) {
        const float weight = weights[index][mounted];
        // Stage zero is omitted when there is no mounted utility drive.
        if (weight > 0.0f) {
            total += g_loading_progress.maximum[index] / weight;
            remaining += g_loading_progress.current[index] / weight;
        }
    }
    g_loading_progress.progress = total > k_loading_progress_epsilon ? 1.0f - remaining / total : 0.0f;
}
// @address 0x1f0188 loading_load_map_with_progress
extern "C" long loading_load_map_with_progress(short progress,const char *path,long type)
{
    long result = 1;
    long state = cache_files_windows_get_map_status(path);
    if (state != 3 && state != 4) {
        bool full = false;
        long level;
        switch (type) {
        case 0:
            level = 0;
            break;
        case 1:
            level = 1;
            break;
        default:
            level = 2;
            full = true;
            break;
        }
        long cached = cache_files_windows_get_active_map_level(path);
        if (cached == -1)
            cached = cache_files_windows_get_pending_map_level(path);
        if (cached < level)
            cache_files_windows_request_map_load(path,level);
        if (full) {
            long total = game_state_xenon_get_file_version(path);
            if (g_loading_progress.visible) {
                g_loading_progress.stage = 0;
                loading_update_progress((unsigned int)total);
            }
            float one = 1.0f;
            do {
                float done_fraction = cache_files_windows_get_map_copy_progress(path);
                float remain = one - done_fraction;
                unsigned int done = (unsigned int)game_state_xenon_get_file_version(path);
                loading_update_progress((unsigned int)((float)done * remain));
                cache_files_windows_process_loading_requests();
                state = cache_files_windows_get_map_status(path);
                if (state == 0)
                    cache_files_windows_request_map_load(path,level);
                cache_files_windows_idle();
                SwitchToThread();
                main_update_idle_tasks();
                state = cache_files_windows_get_map_status(path);
            } while (state == 2 || state == 1 || state == 0);
            if (g_loading_progress.visible) {
                loading_update_progress(0);
                g_loading_progress.stage = (unsigned long)-1;
            }
            state = cache_files_windows_get_map_status(path);
        }
    }
    if (type == 2) {
        if (state == 4)
            result = 0;
    }
    else if (type == 1 && g_geometry_globals.manager != 0) {
        cache_files_windows_update_load_status((s_cache_files_windows_load_status *)g_geometry_globals.storage,progress,path);
    }
    return result;
}

static __forceinline unsigned char loading_resources_loaded(c_cache_file_tag_resource_runtime_manager *manager, short map_index, const char *path)
{
    unsigned char result = false;
    if (manager->m_cache_file_resource_gestalt_index != -1) {
        char name[256];
        name[0] = 0;
        cache_files_windows_get_canonical_map_path(path, (c_static_string<256> *)name);
        if (!manager->m_active_zone_changed && strncmp(manager->m_zone_names.m_first.m_name.get_string(), name, 256) == 0 &&
            (map_index == -1 || manager->m_zone_names.m_first.m_value == map_index))
            result = tag_resource_cache_is_loaded(&manager->m_resource_cache.m_geometry_storage.m_page_table);
    }
    return result;
}
// @address 0x1f0370 loading_get_map_load_state
extern "C" long loading_get_map_load_state(short map_index, const char *path)
{
    long result;
    switch (cache_files_windows_get_map_status(path)) {
    case 0:
        result = 0;
        break;
    case 1:
    case 2:
        result = 1;
        break;
    case 3:
        result = 3;
        break;
    case 4:
        result = 4;
        break;
    default:
        // match: 0x1f0370: unreachable hint omits dead branch check
        __assume(0);
    }
    if (game_in_progress() && result == 3) {
        unsigned char loaded = true;
        if (g_geometry_globals.manager)
            loaded = loading_resources_loaded(g_geometry_globals.manager, map_index, path);
        result = (loaded != 0) + 2;
    }
    return result;
}
