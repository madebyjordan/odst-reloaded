#ifndef AI_ODST_AI_SCRIPTING_H
#define AI_ODST_AI_SCRIPTING_H

extern "C" void odst_ai_squad_patrol_set_objective_disallowed(long objective_index, bool disallowed);
extern "C" void odst_ai_grunt_kamikaze(long ai_index);
extern "C" void odst_ai_set_player_dialogue_enabled(bool enabled);

#endif
