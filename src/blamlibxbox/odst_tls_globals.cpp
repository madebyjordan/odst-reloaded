// blamlibxbox (ODST): the eight thread-local slots Halo 3: ODST adds to Halo 3's .tls (include/game/odst_tls_globals.h).
// ODST-only unit: no Halo 3 counterpart, so no Halo 3 address records. The ODST addresses are noted per function.
// @flags /TP /O2 /Oc
#include "game/odst_tls_globals.h"

extern "C" {
__declspec(thread) s_survival_mode_globals *g_survival_mode_globals;     // ODST .tls +0x110
__declspec(thread) s_pda_player_globals *g_pda_player_globals;           // ODST .tls +0x134
__declspec(thread) s_atmosphere_fog_globals *g_atmosphere_fog_globals;   // ODST .tls +0x160
__declspec(thread) s_data_array *g_squad_patrol_data;                    // ODST .tls +0x190
__declspec(thread) s_render_hud_globals *g_render_hud_globals;           // ODST .tls +0x1cc
__declspec(thread) s_data_array *g_formation_data;                       // ODST .tls +0x1fc
__declspec(thread) s_vision_mode_globals *g_vision_mode_globals;         // ODST .tls +0x23c
__declspec(thread) s_data_array *g_ragdoll_data;                         // ODST .tls +0x254
}

// The allocators' TLS setters: each stores the member's address in its slot, as Halo 3's do (ODST 0x823f74e8:
// lwz r11,0(r13); li r10,0x110; stwx r3,r10,r11; blr). The other four are the same three instructions with their
// own slot (0x82308dd8, 0x821c8990, 0x82342c18; the PDA's is folded into another setter by the linker).

// ODST 0x823f74e8
void __tls_set_g_survival_mode_globals_allocator(void *value)
{
    g_survival_mode_globals = (s_survival_mode_globals *)value;
}

void __tls_set_g_pda_player_globals_allocator(void *value)
{
    g_pda_player_globals = (s_pda_player_globals *)value;
}

// ODST 0x82308dd8
void __tls_set_g_atmosphere_fog_globals_allocator(void *value)
{
    g_atmosphere_fog_globals = (s_atmosphere_fog_globals *)value;
}

// ODST 0x821c8990
void __tls_set_g_render_hud_globals_allocator(void *value)
{
    g_render_hud_globals = (s_render_hud_globals *)value;
}

// ODST 0x82342c18
void __tls_set_g_vision_mode_globals_allocator(void *value)
{
    g_vision_mode_globals = (s_vision_mode_globals *)value;
}
