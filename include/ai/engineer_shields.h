#ifndef AI_ENGINEER_SHIELDS_H
#define AI_ENGINEER_SHIELDS_H

const float k_engineer_unshielded_vitality = 100.0f;

void engineer_shields_initialize();
void engineer_shields_initialize_for_new_map();
void engineer_shield_boost(long unit_index, float vitality);
bool engineer_shield_get_stun_time(long unit_index, float *seconds);
void engineer_shields_update();

#endif
