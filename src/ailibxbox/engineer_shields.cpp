// ODST Engineer shield capacity (0x824d0780). Native units express shield charge
// as a fraction of maximum vitality. Keep the extra hit points in saved game state.
#include <xtl.h>
#include "ai/engineer_shields.h"
#include "cache/restricted_allocation_manager_inline.h"
#include "game/game_globals.h"
#include "game/game_time_inline.h"
#include "objects/objects.h"
#include "simulation/game_interface/simulation_game_action.h"
#include "units/unit_types.h"

extern "C" void object_set_shield_depleted(long object_index, bool depleted);

namespace {
struct boosted_unit {
    long unit_index;
    float vitality;
    float last_ceiling;
    bool supplied_shield_base; // Older checkpoints temporarily set maximum_shield_vitality.
};
static_assert(sizeof(boosted_unit) == 16, "Saved Engineer boost entry size");
struct engineer_shield_globals {
    long count;
    boosted_unit units[256 + 16]; // Maximum active actors and players.
};
struct shield_boost_settings { float decay, recharge_time, stun_time; };
__declspec(thread) engineer_shield_globals *shield_globals;
const shield_boost_settings &engineer_shield_settings()
{
    static const shield_boost_settings defaults = { 30.0f, 3.0f, 2.0f };
    return global_game_globals && global_game_globals->shield_boost.count
        ? *(const shield_boost_settings *)global_game_globals->shield_boost.address : defaults;
}
void set_engineer_shield_globals(void *address)
{
    shield_globals = (engineer_shield_globals *)address;
}
}

typedef t_restricted_allocation_manager<1, static_cast<void (*)(void *)>(0), static_cast<void (*)(void *)>(0),
    set_engineer_shield_globals> engineer_shield_allocator;
template<> void *engineer_shield_allocator::allocate(unsigned int size, const char *name)
{
    return reserve_memory(name, "", size, 0);
}
template<> void engineer_shield_allocator::deallocate(void *)
{
    free_memory();
}
static engineer_shield_allocator g_engineer_shield_allocator;

void engineer_shields_initialize()
{
    shield_globals = (engineer_shield_globals *)g_engineer_shield_allocator.reserve_memory(
        "engineer shield boosts", 0, sizeof(engineer_shield_globals), 0);
}

void engineer_shields_initialize_for_new_map()
{
    shield_globals->count = 0;
}

void engineer_shield_boost(long unit_index, float vitality)
{
    long i = 0;
    for (; i < shield_globals->count; ++i)
        if (shield_globals->units[i].unit_index == unit_index)
            break;
    if (i == shield_globals->count) {
        if (i == NUMBEROF(shield_globals->units))
            return;
        boosted_unit &entry = shield_globals->units[shield_globals->count++];
        entry.unit_index = unit_index;
        entry.vitality = 0.0f;
        entry.last_ceiling = 0.0f;
        entry.supplied_shield_base = false;
    }
    boosted_unit &entry = shield_globals->units[i];
    if (vitality > entry.vitality)
        entry.vitality = vitality;
}

bool engineer_shield_get_stun_time(long unit_index, float *seconds)
{
    for (long i = 0; shield_globals && i < shield_globals->count; ++i) {
        const boosted_unit &entry = shield_globals->units[i];
        if (entry.unit_index == unit_index && entry.vitality > 0.0f) {
            *seconds = engineer_shield_settings().stun_time;
            return true;
        }
    }
    return false;
}

void engineer_shields_update()
{
    if (!shield_globals->count)
        return;
    // ODST fallback constants at 0x82031ef4, 0x820257f0, 0x820257f4.
    const shield_boost_settings &settings = engineer_shield_settings();
    const float tick = game_tick_length();
    for (long i = shield_globals->count - 1; i >= 0; --i) {
        boosted_unit &entry = shield_globals->units[i];
        unit_datum *unit = (unit_datum *)object_try_and_get_and_verify_type(entry.unit_index, 3);
        if (unit) {
            object_datum &object = unit->object;
            if (entry.supplied_shield_base) {
                if (object.maximum_shield_vitality == k_engineer_unshielded_vitality)
                    object.maximum_shield_vitality = 0.0f;
                entry.supplied_shield_base = false;
            }
            bool unshielded = object.maximum_shield_vitality == 0.0f;
            float base = unshielded || object.m_damage_flags.test(_damage_shield_destroyed) ? 0.0f : 1.0f;
            float ceiling = base + entry.vitality / (unshielded ? k_engineer_unshielded_vitality : object.maximum_shield_vitality);
            float old_charge = object.shield_vitality;
            if (old_charge > ceiling && (unshielded || old_charge <= entry.last_ceiling))
                object.shield_vitality = ceiling;
            bool stunned = object.shield_stun_ticks != 0;
            bool tick_stun = unshielded && object.shield_stun_ticks > 0 && object.shield_stun_ticks != 0x7fff;
            if (tick_stun)
                --object.shield_stun_ticks;
            if (!stunned && old_charge < ceiling && !object.m_damage_flags.test(_object_damage_body_depleted_bit)) {
                float rate = game_difficulty_get_team_value(3, (e_game_team)unit->unit.team);
                object.shield_vitality = settings.recharge_time > 0.0f
                    ? MIN(ceiling, old_charge + tick * rate / settings.recharge_time) : ceiling;
                if (object.shield_vitality > 0.0f && object.m_damage_flags.test(_damage_shield_depleted))
                    object_set_shield_depleted(entry.unit_index, false);
            }
            if (tick_stun || old_charge != object.shield_vitality)
                simulation_action_object_update(entry.unit_index, 128);
            entry.last_ceiling = ceiling;
            if (entry.vitality > 0.0f) {
                entry.vitality = MAX(0.0f, entry.vitality - tick * settings.decay);
                continue;
            }
        }
        entry = shield_globals->units[--shield_globals->count];
    }
}
