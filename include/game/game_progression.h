#ifndef GAME_GAME_PROGRESSION_H
#define GAME_GAME_PROGRESSION_H

// Halo 3: ODST game progression ('gpdt', referenced by matg + 0x58c): the campaign progression variables and the
// map progression list that game_level_advance and the hub / flashback level transitions read.

#include <stddef.h>
#include "game/game_types.h"
#include "tag_files/tag_types.h"

// gpdt map progression type (TagTool GameProgression.MapProgression). game_level_advance (ODST 0x8232e5b8) maps it to
// main_game_globals.level_advance_type: Default -> goto map, IsHub -> return to hub, ReturnsToHub -> goto flashback.
enum e_game_progression_map_type
{
    _game_progression_map_default = 0,
    _game_progression_map_is_hub = 1,
    _game_progression_map_returns_to_hub = 2,
};

// One gpdt map progression entry (gpdt + 0x30, stride 0x124: ODST 0x823f5828 mulli 0x124).
struct s_game_progression_map
{
    long name;                                  // string_id: the argument of game_level_advance (0x823f55c4)
    long flags;
    long type;                                  // e_game_progression_map_type (0x8232e5b8)
    s_tag_reference scenario_unused;            // 'scnr'; retail reads the path below instead
    long map_id;                                // 0x823f584c: stored to the options' map id
    long campaign_id;                           // 0x823f5844: stored to the options' campaign id
    char scenario_path[256];                    // 0x823f583c: strncpy'd into the options' scenario path
};
static_assert(sizeof(s_game_progression_map) == 0x124, "gpdt map progression entry");
static_assert(offsetof(s_game_progression_map, type) == 0x8, "gpdt map progression type");
static_assert(offsetof(s_game_progression_map, map_id) == 0x1c, "gpdt map progression map id");
static_assert(offsetof(s_game_progression_map, campaign_id) == 0x20, "gpdt map progression campaign id");
static_assert(offsetof(s_game_progression_map, scenario_path) == 0x24, "gpdt map progression scenario path");

// The gpdt definition (0x3c bytes).
struct s_game_progression_definition
{
    s_tag_block integers;                       // progression variable names (string_id)
    s_tag_block booleans;
    s_tag_block boolean_regions;
    s_tag_block integer_regions;
    s_tag_block maps;                           // s_game_progression_map
};
static_assert(sizeof(s_game_progression_definition) == 0x3c, "gpdt definition");
static_assert(offsetof(s_game_progression_definition, maps) == 0x30, "gpdt map progression block");

// Defined in src/blamlibxbox/main_game.cpp (retail places them after blam_zlib_memory.obj; their object is unnamed).

// ODST 0x823f5570: the index of the map progression entry named `name`, or NONE.
long game_progression_find_map(long name);
// The entry at `index`, or null when there is no gpdt or the index is out of range.
const s_game_progression_map *game_progression_get_map(long index);
// ODST 0x823f57b0: the entry's campaign id, map id and scenario path (truncated to `scenario_path_size`).
bool game_progression_get_map_scenario(long index, e_campaign_id *campaign_id, e_map_id *map_id, char *scenario_path,
    long scenario_path_size);

#endif // GAME_GAME_PROGRESSION_H
