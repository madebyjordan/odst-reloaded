#ifndef INTERFACE_CHUD_CHUD_NAVPOINTS_RUNTIME_H
#define INTERFACE_CHUD_CHUD_NAVPOINTS_RUNTIME_H
#include "interface/chud/chud_scripting_globals_types.h"
#include "game/game_engine_area_types.h"
#include "items/equipment_globals.h"
typedef chud_scripting_globals_tls chud_navpoints_runtime;
typedef char chud_waypoints_offset[(offsetof(chud_navpoints_runtime, waypoints) == 0x150) ? 1 : -1];
// Same TLS slot as g_chud_scripting_globals (0x11df75c), viewed as navpoint waypoints.
static __forceinline chud_navpoints_runtime *chud_navpoint_globals(void) { return g_chud_scripting_globals; }
#endif
