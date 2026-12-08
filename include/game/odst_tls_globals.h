#ifndef GAME_ODST_TLS_GLOBALS_H
#define GAME_ODST_TLS_GLOBALS_H

// Halo 3: ODST's new thread-local game-state globals, and the ODST .tls layout they live in.
//
// Measured from local/odst/odst_disc1.pe (atlas_cache_release.exe, 13895.09.04.27.2201) against Halo 3's
// default.pe. Every TLS access in both images (lwz rX,0(r13), then a slot offset as a displacement or an li index)
// was collected per function, and the matched Halo 3 / ODST function pairs of local/odst/delta_manifest.json voted
// each Halo 3 slot onto its ODST slot: 170 of Halo 3's 171 named slots map with one clear winner (the full table is
// local/odst/odst_tls_map.tsv). The ODST image has exactly 8 more 4-byte slots (.tls 0x2E9 -> 0x309, +32 B), each
// written by one new allocator; the name, size and restricted region of each come from that allocator's code.
//
// The PC build places TLS itself, so the offsets below are the retail ODST layout, kept for the ports of the code
// that reads these slots (the k_odst_tls_* values are the li/displacement immediates the retail code uses), not a
// layout this build reproduces. The sizes are what the retail allocators request and are binding for the structs.

#include "cache/restricted_memory_regions.h"
struct s_data_array;

// ---- the ODST .tls section ----
enum
{
    k_halo3_tls_size = 0x2e9,
    k_odst_tls_size = 0x309,
    k_odst_new_tls_slot_count = 8,
};
static_assert(k_odst_tls_size - k_halo3_tls_size == k_odst_new_tls_slot_count * 4, "ODST adds eight 4-byte TLS slots");

// The eight new slots (byte offset in .tls; the retail code indexes r13[0] with them).
enum e_odst_new_tls_slot
{
    k_odst_tls_survival_mode_globals = 0x110,   // "survival mode globals", 0x3b0 B (allocator 0x823f74f8)
    k_odst_tls_pda_player_globals = 0x134,      // "pda player globals", 0x80 B (user_interface_initialize, 0x82521070)
    k_odst_tls_atmosphere_fog_globals = 0x160,  // "atmosphere fog globals", 0x14 B (allocator 0x82308de8)
    k_odst_tls_squad_patrol_data = 0x190,       // data array "squad_patrol", 16 x 0x6c4 B (ai_initialize, 0x82493a98)
    k_odst_tls_render_hud_globals = 0x1cc,      // "render hud globals", 0x490 B (allocator 0x821c8b40)
    k_odst_tls_formation_data = 0x1fc,          // data array "formations", 16 x 0x294 B (ai_initialize)
    k_odst_tls_vision_mode_globals = 0x23c,     // "vision mode globals", 0xd0 B (allocator 0x82342c28)
    k_odst_tls_ragdoll_data = 0x254,            // data array "ragdolls", 5 x 0x130 B (havok_initialize, 0x823c1308)
};

// Halo 3 slots whose ODST position matters to the boot path (game state, players, game engine, time, UI).
// Halo 3 offset -> ODST offset; the rest are in local/odst/odst_tls_map.tsv.
enum e_odst_moved_tls_slot
{
    k_odst_tls_actor_data = 0x5c,                          // Halo 3 0x05c (unchanged)
    k_odst_tls_player_data = 0x60,                         // Halo 3 0x060 (unchanged)
    k_odst_tls_game_engine_globals = 0x64,                 // Halo 3 0x064 (unchanged)
    k_odst_tls_object_header_data = 0x74,                  // Halo 3 0x0a8
    k_odst_tls_registered_thread_index = 0x78,             // Halo 3 0x074
    k_odst_tls_game_globals = 0x7c,                        // Halo 3 0x080
    k_odst_tls_players_globals = 0x88,                     // Halo 3 0x07c
    k_odst_tls_player_control_globals = 0xa8,              // Halo 3 0x078
    k_odst_tls_campaign_metagame_globals = 0xac,           // Halo 3 0x0c4
    k_odst_tls_game_time_globals = 0xc0,                   // Halo 3 0x0bc
    k_odst_tls_player_mapping_globals = 0xd8,              // Halo 3 0x0d8 (unchanged)
    k_odst_tls_chud_persistent_user_data = 0xd4,           // Halo 3 0x0dc
    k_odst_tls_director_globals = 0x114,                   // Halo 3 0x10c
    k_odst_tls_game_allegiance_globals = 0x124,            // Halo 3 0x114
    k_odst_tls_game_save_globals = 0x128,                  // Halo 3 0x118
    k_odst_tls_hs_runtime_globals = 0x148,                 // Halo 3 0x150
    k_odst_tls_objectives_data = 0x150,                    // Halo 3 0x170
    k_odst_tls_local_game_engine_globals = 0x188,          // Halo 3 0x178
    k_odst_tls_player_control_globals_deterministic = 0x278, // Halo 3 0x148 (player_control_initialize, 0x8233a358)
    k_odst_tls_deterministic_random_seed = 0x2e0,          // Halo 3 0x2bc
    k_odst_tls_observer_globals = 0x2f0,                   // Halo 3 0x2cc
    k_odst_tls_render_object_globals = 0x300,              // Halo 3 0x2e4
    k_odst_tls_nondeterministic_light_data = 0x304,        // Halo 3 0x2e0 (the last 4-byte slot)
};
static_assert(k_odst_tls_nondeterministic_light_data + 4 <= k_odst_tls_size, "last slot inside .tls");
static_assert(k_odst_tls_ragdoll_data + 4 <= k_odst_tls_size, "new slots inside .tls");

// ---- the new globals ----
// Sizes are the retail allocators' requests; the contents are ported with their subsystems (survival mode and
// vision mode in Phase 3, the PDA and squad patrols in Phase 2). Until then each is reserved whole.

#include "game/game_engine_survival.h"
#include "interface/user_interface_pda.h"
struct s_atmosphere_fog_globals { unsigned char storage[0x14]; };
struct s_render_hud_globals { unsigned char storage[0x490]; };
struct s_vision_mode_globals { unsigned char storage[0xd0]; };
struct squad_patrol_datum { unsigned char storage[0x6c4]; };
struct formation_datum { unsigned char storage[0x294]; };
struct ragdoll_datum { unsigned char storage[0x130]; };

static_assert(sizeof(s_survival_mode_globals) == 0x3b0, "survival mode globals: li r6,0x3b0 at 0x823f7514");
static_assert(sizeof(s_pda_player_globals) == 0x80, "pda player globals: li r6,0x80 at 0x82521154");
static_assert(sizeof(s_atmosphere_fog_globals) == 0x14, "atmosphere fog globals: li r6,0x14 at 0x82308e04");
static_assert(sizeof(s_render_hud_globals) == 0x490, "render hud globals: li r6,0x490 at 0x821c8b5c");
static_assert(sizeof(s_vision_mode_globals) == 0xd0, "vision mode globals: li r6,0xd0 at 0x82342c44");
static_assert(sizeof(squad_patrol_datum) == 0x6c4, "squad_patrol: data_new(16, 0x6c4) at 0x82493d74");
static_assert(sizeof(formation_datum) == 0x294, "formations: data_new(16, 0x294) at 0x82493d9c");
static_assert(sizeof(ragdoll_datum) == 0x130, "ragdolls: data_new(5, 0x130) at 0x823c1434");

enum
{
    k_maximum_squad_patrols = 16,
    k_maximum_formations = 16,
    k_maximum_ragdolls = 5,
};

// The slots. Defined in src/blamlibxbox/odst_tls_globals.cpp.
extern "C" {
extern __declspec(thread) s_survival_mode_globals *g_survival_mode_globals;
extern __declspec(thread) s_pda_player_globals *g_pda_player_globals;
extern __declspec(thread) s_atmosphere_fog_globals *g_atmosphere_fog_globals;
extern __declspec(thread) s_data_array *g_squad_patrol_data;
extern __declspec(thread) s_render_hud_globals *g_render_hud_globals;
extern __declspec(thread) s_data_array *g_formation_data;
extern __declspec(thread) s_vision_mode_globals *g_vision_mode_globals;
extern __declspec(thread) s_data_array *g_ragdoll_data;
}

// The TLS setters the allocators are instantiated with (a game-state member writes its slot through them; the five
// globals are members of restricted region 3, the game state, like every Halo 3 game-state global: the retail
// allocators all pass &g_restricted_regions[3], base + 0x2598 = 3 * sizeof(c_restricted_memory)).
void __tls_set_g_survival_mode_globals_allocator(void *value);
void __tls_set_g_pda_player_globals_allocator(void *value);
void __tls_set_g_atmosphere_fog_globals_allocator(void *value);
void __tls_set_g_render_hud_globals_allocator(void *value);
void __tls_set_g_vision_mode_globals_allocator(void *value);

enum { k_odst_game_state_restricted_region = 3 };

typedef t_restricted_allocation_manager<k_odst_game_state_restricted_region, static_cast<void (*)(void *)>(0),
    static_cast<void (*)(void *)>(0), &__tls_set_g_survival_mode_globals_allocator> t_survival_mode_globals_allocator;
typedef t_restricted_allocation_manager<k_odst_game_state_restricted_region, static_cast<void (*)(void *)>(0),
    static_cast<void (*)(void *)>(0), &__tls_set_g_pda_player_globals_allocator> t_pda_player_globals_allocator;
typedef t_restricted_allocation_manager<k_odst_game_state_restricted_region, static_cast<void (*)(void *)>(0),
    static_cast<void (*)(void *)>(0), &__tls_set_g_atmosphere_fog_globals_allocator> t_atmosphere_fog_globals_allocator;
typedef t_restricted_allocation_manager<k_odst_game_state_restricted_region, static_cast<void (*)(void *)>(0),
    static_cast<void (*)(void *)>(0), &__tls_set_g_render_hud_globals_allocator> t_render_hud_globals_allocator;
typedef t_restricted_allocation_manager<k_odst_game_state_restricted_region, static_cast<void (*)(void *)>(0),
    static_cast<void (*)(void *)>(0), &__tls_set_g_vision_mode_globals_allocator> t_vision_mode_globals_allocator;

#endif // GAME_ODST_TLS_GLOBALS_H
