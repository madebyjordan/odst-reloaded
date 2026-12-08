// networkinglibxbox/online_achievements.obj: from the records 0x3a4ba0 0x3a4bb0 0x3a4c88 0x3a4d80 0x3a4de0 0x3a4df0 0x3a4f78 0x3a4fb8 0x3a50c0 0x3a5160 0x3a53c0 0x3a5458
#include "cseries/crt_xdk.h"
#include "shell/shell.h"
#include <string.h>
#include <ppcintrinsics.h>
#include <stdlib.h>
#include "game/game.h"
#include "cseries/async_xoverlapped.h"
#include "cseries/async_xoverlapped_memory.h"
#include "math/integer_math.h"
#include "memory/bit_vectors.h"
#include "networking/online/online_achievements.h"
#include "game/game_time.h"
#include "interface/controller_types.h"
#include "interface/achievement_globals_types.h"
#include "interface/controller_achievements_types.h"
#include "cseries/async_xoverlapped_types.h"
#include "interface/c_gui_screen_widget.h"
#include "interface/gui_screens/start_menu/start_menu_string_ids.h"
#include "xbox/online_services.h"
#include "cseries/async_xoverlapped_allocation.h"
#include "memory/tls_globals.h"
#include "interface/controller_inline.h"
#include "cutscene/cinematic_globals_types.h"
#include "networking/online/online_globals_types.h"
#include "interface/c_window_manager.h"
#include "interface/user_interface_window_manager.h"
// @flags /TP /O2 /Oc
// @address 0x3a4bb0 ?start@c_achievements_enumerate_overlapped_task@@UAAKPAX@Z
// @address 0x3a4c88 ?success@c_achievements_enumerate_overlapped_task@@UAAXK@Z
// @address 0x3a53c0 ?gamer_has_achievement@@YA_NW4e_controller_index@@W4e_achievement@@@Z
// @address 0x3a5458 ?gamer_grant_achievement@@YAXW4e_controller_index@@W4e_achievement@@@Z
// @address 0x119de8 ?bit_vector_lowest_bit_set@@YAJPBKJ@Z
// @address 0x20e6a0 ?overlapped_task_start_internal@@YA_NPAVc_overlapped_task@@PBDJ@Z
// @address 0x8dbd0 ?get_screen_by_name@c_window_manager@@QAAPAVc_gui_screen_widget@@W4e_window_index@@J@Z
// @address 0x3a5160 ?achievements_update@@YAXM@Z
// @address 0x3a4df0 ?start@c_achievement_write_overlapped_task@@UAAKPAX@Z
// @address 0x1142940 g_window_manager
// @address 0x8086b8 g_achievement_progress


class c_achievements_enumerate_overlapped_task : public c_overlapped_task {
public:
 c_achievements_enumerate_overlapped_task() : c_overlapped_task(0, 0), controller_index(k_no_controller),
     enumerator(0), details(0), achievement_count(0) {} 
 virtual const char *get_context_string() const;
 virtual void complete();
 virtual void success(unsigned long achievement_count);
 virtual void failure(unsigned long calling_result, unsigned long overlapped_error,
     unsigned long overlapped_extended_error);
 virtual unsigned long start(void *overlapped);
 e_controller_index controller_index;
 void *enumerator;
 XACHIEVEMENT_DETAILS *details;
 long achievement_count;
};
class c_achievement_write_overlapped_task : public c_overlapped_task {
public:
 c_achievement_write_overlapped_task() : c_overlapped_task(0, 0), controller_index(k_no_controller),
     achievements(), achievement_buffer(0)
 {
  memset(&achievements, 0, sizeof(achievements));
 }
 virtual unsigned long start(void *overlapped);
 virtual const char *get_context_string() const;
 virtual void complete();
 e_controller_index controller_index;
 s_controller_achievements achievements;
 XUSER_ACHIEVEMENT *achievement_buffer;
};
typedef char achievement_details_size[(sizeof(void *) != 4 || ((sizeof(XACHIEVEMENT_DETAILS) == 36))) ? 1 : -1];
typedef char achievement_write_controller_offset[(sizeof(void *) != 4 || ((offsetof(c_achievement_write_overlapped_task, controller_index) == 8))) ? 1 : -1];
typedef char achievement_write_bits_offset[(sizeof(void *) != 4 || ((offsetof(c_achievement_write_overlapped_task, achievements) == 12))) ? 1 : -1];
typedef char achievement_write_buffer_offset[(sizeof(void *) != 4 || ((offsetof(c_achievement_write_overlapped_task, achievement_buffer) == 20))) ? 1 : -1];

// @address 0x271d0 k_online_achievement_ids
// ODST Disc 1 platform IDs in the order at 0x82023890.
extern "C" {
const unsigned long k_online_achievement_ids[k_online_achievement_count] = {
    0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52, 0x53, 0x57,
    0x5D, 0x5C, 0x5A, 0x59, 0x58, 0x5B, 0x45, 0x46, 0x41, 0x47, 0x48, 0x42,
    0x44, 0x54, 0x55, 0x56, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A,
    0x62, 0x61, 0x5E, 0x5F, 0x60, 0x6D, 0x6C, 0x6B, 0x3F, 0x43, 0x40
};
}

static __forceinline long achievement_get_by_id(unsigned long id)
{
 for (long achievement = 0; achievement < k_online_achievement_count; achievement++) {
  if (k_online_achievement_ids[achievement] == id)
   return achievement;
 }
 return -1;
}

// ODST 0x825b65c8 compares retail IDs 0x10099 through 0x1009B. The port uses remapped screen names.
static bool achievement_enumeration_defers_clear()
{
 c_gui_screen_widget *screen = g_window_manager.get_responding_screen(k_any_controller, 0);
 if (!screen)
  return false;
 const long name = screen->get_name();
 return name == _start_menu_string_start_menu_settings_appearance_model
     || name == _start_menu_string_start_menu_settings_appearance_emblem
     || name == _start_menu_string_start_menu_settings_appearance_colors;
}

static __forceinline void controller_reset_achievements(c_controller_interface *controller) {
 controller->achievements.get_writeable_bits_direct()[0] = 0;
 controller->achievements.get_writeable_bits_direct()[1] = 0;
}

const char *c_achievements_enumerate_overlapped_task::get_context_string() const
{
 return "XUserCreateAchievementEnumerator";
}

unsigned long c_achievements_enumerate_overlapped_task::start(void *overlapped)
{
 unsigned long result = 0;
 c_controller_interface *controller = controller_get(controller_index);
 if (!achievement_enumeration_defers_clear())
  controller_reset_achievements(controller);
 const unsigned long details_size = sizeof(XACHIEVEMENT_DETAILS) * k_online_achievement_count;
 unsigned long buffer_size;
 result = ((c_controller_interface *)controller)->is_signed_in_to_machine()
  ? XUserCreateAchievementEnumerator(0, controller_index, 0, 32, 0, k_online_achievement_count, &buffer_size, &enumerator)
  : 0x80004005;
 if (result == 0) {
  if (buffer_size <= details_size) {
   details = (XACHIEVEMENT_DETAILS *)overlapped_malloc_tracked(details_size, 0, 0);
   if (details) result = XEnumerate(enumerator, details, details_size, 0, overlapped);
   else result = 8;
  } else result = 8;
 }
 return result;
}

void c_achievements_enumerate_overlapped_task::success(unsigned long return_result)
{
 c_controller_interface *controller = controller_get(controller_index);
 if (achievement_enumeration_defers_clear())
  controller_reset_achievements(controller);
 long achievement_count = return_result;
 if (achievement_count > k_online_achievement_count)
  achievement_count = k_online_achievement_count;
 for (long achievement_index = 0; achievement_index < achievement_count; achievement_index++) {
  const XACHIEVEMENT_DETAILS &detail = details[achievement_index];
  g_achievement_progress[achievement_index] = detail.dwCred;
  if (detail.dwFlags & 0x20000) {
   const long achievement = achievement_get_by_id(detail.dwId);
   if (achievement >= 0)
    bit_vector_set(controller->achievements.get_writeable_bits_direct(), achievement);
  }
 }
}

void c_achievements_enumerate_overlapped_task::failure(unsigned long, unsigned long, unsigned long)
{
 if (achievement_enumeration_defers_clear())
  controller_reset_achievements(controller_get(controller_index));
}

void c_achievements_enumerate_overlapped_task::complete()
{
 if (enumerator && enumerator != (void *)-1) {
  CloseHandle(enumerator);
  enumerator = (void *)-1;
 }
 if (details) {
  overlapped_free(details);
  details = 0;
 }
}

const char *c_achievement_write_overlapped_task::get_context_string() const
{
 return "XUserWriteAchievements";
}

void c_achievement_write_overlapped_task::complete()
{
 if (achievement_buffer) {
  overlapped_free(achievement_buffer);
  achievement_buffer = 0;
 }
}

unsigned long c_achievement_write_overlapped_task::start(void *overlapped)
{
    int achievement_count;
    achievement_count = 0;
    int achievement_index;
    achievement_index = 0;
    c_controller_interface *controller;
    controller = controller_get(this->controller_index);
    int storage_index;
    int achievement_id_or_mask;
    do {
        storage_index = achievement_index >> 5;
        achievement_id_or_mask = 1 << (achievement_index & 31);
        if (bit_vector_test(this->achievements.flags, achievement_index)) {
            int achievement_out_of_range = achievement_index < 0 ? 1 : achievement_index >= k_online_achievement_count ? 1 : 0;
            if (!achievement_out_of_range) {
                unsigned long *word_pointer = &controller->achievements.get_writeable_bits_direct()[storage_index];
                unsigned long &word = *word_pointer;
                word |= (unsigned int)achievement_id_or_mask;
            }
            achievement_count = achievement_count + 1;
        }
        achievement_index = achievement_index + 1;
    } while (achievement_index < k_online_achievement_count);
    if (achievement_count > 0) {
        XUSER_ACHIEVEMENT *achievement_storage;
        achievement_storage = (XUSER_ACHIEVEMENT *)::overlapped_malloc_tracked(achievement_count * sizeof(XUSER_ACHIEVEMENT), 0, 0);
        this->achievement_buffer = achievement_storage;
        if (achievement_storage != 0) {
            storage_index = 0;
            achievement_index = 0;
            do {
                if (bit_vector_test(this->achievements.flags, achievement_index)) {
                    if ((unsigned int)achievement_index < k_online_achievement_count)
                        achievement_id_or_mask = k_online_achievement_ids[achievement_index];
                    if ((unsigned int)achievement_index < k_online_achievement_count && (unsigned int)achievement_id_or_mask != 0) {
                        this->achievement_buffer[storage_index].dwUserIndex = this->controller_index;
                        this->achievement_buffer[storage_index].dwAchievementId = achievement_id_or_mask;
                        ++storage_index;
                    } else {
                        achievement_count = achievement_count - 1;
                    }
                }
                achievement_index = achievement_index + 1;
            } while (achievement_index < k_online_achievement_count);
            if (achievement_count > 0 && controller->is_signed_in_to_machine()) {
                XUSER_ACHIEVEMENT *storage = this->achievement_buffer;
                return XUserWriteAchievements(achievement_count, storage, overlapped);
            } else {
                return 0x80004005;
            }
        } else {
            return 8;
        }
    } else {
        return 0x80004005;
    }
    return 0;
}

// @address 0x4462c ??_7c_achievements_enumerate_overlapped_task@@6B@
// @address 0x44650 ??_7c_achievement_write_overlapped_task@@6B@

void achievements_initialize(void)
{
 g_achievement_globals.enumerate_task = new (0, 0, _overlapped_allocation_marker) c_achievements_enumerate_overlapped_task;
 g_achievement_globals.write_task = new (0, 0, _overlapped_allocation_marker) c_achievement_write_overlapped_task;

 for (long controller = 0; controller < 4; controller++) {
  g_achievement_globals.enumeration_pending[controller] = 0;
  memset(&g_achievement_globals.controllers[controller], 0, sizeof(g_achievement_globals.controllers[controller]));
 }
 g_achievement_globals.last_update = 0.0f;
}

void achievements_dispose()
{
 if (g_achievement_globals.enumerate_task) {
  overlapped_track_delete(g_achievement_globals.enumerate_task);
  g_achievement_globals.enumerate_task = 0;
 }
 if (g_achievement_globals.write_task) {
  overlapped_track_delete(g_achievement_globals.write_task);
  g_achievement_globals.write_task = 0;
 }
}

bool gamer_has_achievement(e_controller_index controller_index, e_achievement achievement)
{
    if ((unsigned long)achievement >= k_online_achievement_count)
        return false;
    return controller_get(controller_index)->achievements.test(achievement)
        || bit_vector_test(g_achievement_globals.controllers[controller_index].flags, achievement);
}

void gamer_grant_achievement(e_controller_index controller_index, e_achievement achievement)
{
 if ((unsigned long)achievement >= k_online_achievement_count) return;
 if (game_is_cooperative()) return;
 s_controller *controller = controller_get(controller_index);
 if (!((c_controller_interface *)controller)->in_use()) return;
 if (((c_controller_interface *)controller)->is_guest()) return;
 if ((bool)(_rotl(controller->flags, 30) & 1)) return;
 if (gamer_has_achievement(controller_index, achievement)) return;
 g_achievement_globals.controllers[controller_index].flags[achievement >> 5] |= 1 << (achievement & 31);
}

template<class t_task> static __forceinline bool achievement_task_busy(const t_task *task)
{
 short state = (short)task->get_task_state();
 bool busy;
 if (state == 1 || state == 2 || state == 3)
  busy = true;
 else
  busy = false;
 return busy;
}
static __forceinline bool achievement_game_suppressed()
{
 bool result = false;
 if (cinematic_globals)
  result = cinematic_globals->in_progress;
 return result;
}
static __forceinline void achievement_write_initialize(c_achievement_write_overlapped_task *task, long controller, const s_controller_achievements *bits)
{
 task->controller_index = (e_controller_index)controller;
 task->achievements.flags[0] = bits->flags[0];
 task->achievements.flags[1] = bits->flags[1];
}

void achievements_update(float elapsed)
{
 s_achievement_globals *globals = &g_achievement_globals;
 long enumeration_controller = -1;
 long write_controller = -1;
 for (long controller = 0; controller < 4; ++controller)
 {
  if (enumeration_controller == -1 && globals->enumeration_pending[controller])
   enumeration_controller = controller;
  if (write_controller == -1 && bit_vector_lowest_bit_set(globals->controllers[controller].flags, k_online_achievement_count) != -1)
   write_controller = controller;
 }
 if ((unsigned long)enumeration_controller <= 3 && globals->enumerate_task && !achievement_task_busy(globals->enumerate_task))
 {
  globals->enumerate_task->reset();
  globals->enumerate_task->controller_index = (e_controller_index)enumeration_controller;
  if (overlapped_task_start_internal((c_overlapped_task *)globals->enumerate_task, "..\\networking\\online\\online_achievements.cpp", 561))
   globals->enumeration_pending[enumeration_controller] = 0;
 }
 c_gui_screen_widget *screen = g_window_manager.get_screen_by_name(_console_window, 0x10081);
 if (game_time_is_paused() || online_guide_is_active() || screen)
  globals->last_update = 0.0f;
 else if (achievement_game_suppressed())
  globals->last_update = 2.0f;
 else if (globals->last_update > 0.0f)
  globals->last_update -= elapsed;
 if ((unsigned long)write_controller <= 3 && globals->write_task && !achievement_task_busy(globals->write_task) &&
     globals->last_update <= 0.0f)
 {
  globals->write_task->reset();
  achievement_write_initialize(globals->write_task, write_controller, &globals->controllers[write_controller]);
  if (overlapped_task_start_internal((c_overlapped_task *)globals->write_task, "..\\networking\\online\\online_achievements.cpp", 609))
   memset(&globals->controllers[write_controller], 0, sizeof(globals->controllers[write_controller]));
 }
}

// @address 0x808684 g_achievement_globals
#if !defined(_XBOX) || defined(__clang__)
s_achievement_globals g_achievement_globals;
#endif
