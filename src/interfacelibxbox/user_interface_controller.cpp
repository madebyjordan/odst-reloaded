#include "interface/user_interface_controller_globals.h"
// interfacelibxbox/user_interface_controller.obj: from the records 0x89300 0x89490 0x894e8 0x8b0e8 0x8d880 0x211678 0x46f9b8 0x46fc30 0x46fd00 0x46fde8 0x46fe78 0x46ff20 0x470030 0x470108 0x4701e0 0x4702c0 0x470398 0x470a18 0x470d70 0x470e68 0x470f68 0x4a8b70 0x707f28
// @flags /TP /O2 /Oc
#include "networking/logic/network_banhammer.h"
#include "interface/event_manager_globals.h"
#include "game/map_variant.h"
#include "interface/c_player_profile.h"
// @address 0x89300 ?user_interface_controller_update@@YAXXZ
// @address 0x894e8 user_interface_controller_test_button_hold
// @address 0x8b0e8 user_interface_controller_get_rumble_enabled
// @address 0x8d880 ?user_interface_controller_is_player_profile_valid@@YA_NW4e_controller_index@@@Z
// @address 0x211678 user_interface_controller_clear_signin_cache
// @address 0x46fc30 ?user_interface_controller_update_network_properties@@YAXW4e_controller_index@@@Z
// @address 0x46fd00 ?user_interface_controller_get_first_xbox_live_signed_in_non_guest@@YA?AW4e_controller_index@@XZ
// @address 0x46fde8 ?user_interface_controller_get_player_profile_name@@YAPB_WW4e_controller_index@@@Z
// @address 0x46fe78 ?user_interface_set_last_campaign_level@@YAXW4e_campaign_id@@W4e_map_id@@@Z
// @address 0x46ff20 ?user_interface_controller_voice_allowed@@YA_NW4e_controller_index@@@Z
// @address 0x470030 ?user_interface_controller_voice_is_for_friends_only@@YA_NW4e_controller_index@@@Z
// @address 0x470108 user_interface_controller_has_blocked_communications
// @address 0x4701e0 user_interface_controller_has_friends_only_communications
// @address 0x4702c0 ?user_interface_controller_update_profile_error@@YAXW4e_controller_index@@@Z
// @address 0x470398 ?event_manager_update@@YAXK@Z
// @address 0x470d70 ?event_manager_button_pressed@@YAXW4e_controller_index@@E@Z
// @address 0x470e68 ?user_interface_controller_reset@@YAXW4e_controller_index@@@Z
// @address 0x4a8b70 ?get_signed_in_controller_count@c_main_menu_screen_widget@@QAAJPAW4e_controller_index@@@Z
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <ppcintrinsics.h>
#include "math/real_math.h"
#include "interface/user_interface.h"
#include "networking/logic/network_session_interface.h"
#include "simulation/simulation.h"
#include "interface/gui_pregame_setup_manager.h"
#include "interface/user_interface_controller.h"
#include "interface/gui_widget.h"
#if defined(HALO3_64BIT)
#include "interface/gui_screens/carnage_report/gui_screen_carnage_report.h"
#include "interface/user_interface_session.h"
#include "networking/logic/network_life_cycle.h"
#include "networking/session/network_session.h"
#endif
#include "interface/user_interface_messages.h"
#include "networking/online/online_xenon.h"
#include "main/levels_globals.h"
#include "main/levels.h"
#include "interface/c_controller.h"
#include "interface/user_interface_error_manager.h"
#include "interface/controller_types.h"
#include "interface/c_window_manager.h"
#include "interface/user_interface_window_manager.h"
#include "networking/logic/storage/network_http_buffer_downloader.h"
#include "networking/logic/network_quality_statistics_types.h"
#include "interface/files_machine_banhammer_messages_types.h"
#include "networking/logic/network_banhammer_remote_data_types.h"
#include "interface/files_user_banhammer_messages_types.h"
#include "interface/files_user_recent_players_types.h"
#include "input/input_abstraction.h"
#include "networking/online/voice_xenon.h"
#include "interface/user_interface_shared_globals.h"
#include "networking/session/network_session_interface_user_externs.h"
#include "game/player_types.h"
#include "game/game_globals_storage.h"
#include "memory/tls_globals.h"
#include "networking/session/network_session_class.h"
#include "interface/gui_screen_pregame_lobby_mapeditor_types.h"
#include "networking/logic/storage/network_http_blf_simple_downloader.h"
#include "networking/logic/network_banhammer_controller_types.h"
#include "interface/event_manager_types.h"
#include "interface/user_interface_clock.h"
#include "input/input_abstraction_types.h"
#include "game/player_configuration.h"
#include "interface/gui_screens/main_menu/gui_screen_main_menu.h"
#include "interface/controller_inline.h"
#include "interface/gui_screen_mapeditor_externs.h"
#include "main/game_preferences_game_setup_inline.h"
#include "game/game_state_accessors.h"

static const long k_ui_button_left_trigger = 0;
static const long k_ui_button_right_trigger = 1;
static const long k_ui_button_dpad_up = 2;
static const long k_ui_button_dpad_down = 3;
static const long k_ui_button_dpad_left = 4;
static const long k_ui_button_dpad_right = 5;
static const long k_ui_button_start = 6;
static const long k_ui_button_back = 7;
static const long k_ui_button_left_thumb = 8;
static const long k_ui_button_right_thumb = 9;
static const long k_ui_button_a = 10;
static const long k_ui_button_b = 11;
static const long k_ui_button_x = 12;
static const long k_ui_button_y = 13;
static const long k_ui_button_left_shoulder = 14;
static const long k_ui_button_right_shoulder = 15;
static const long k_ui_component_dpad_up = 8;
static const long k_ui_component_dpad_down = 9;
static const long k_ui_component_dpad_left = 10;
static const long k_ui_component_dpad_right = 11;
static const long k_ui_component_left_stick = 16;
static const long k_ui_left_stick = 0;
static const long k_ui_right_stick = 1;

struct s_user_interface_shared_globals;

// @address 0xf283c8 g_network_session_interface_local_users
struct s_controller_signin_cache {
  __forceinline s_controller_signin_cache() { memset(entries, 0, sizeof(entries)); }
  char entries[64];
};
extern "C" {
s_controller_signin_cache g_controller_signin_cache;
}

typedef char ui_banhammer_controller_size[(sizeof(s_network_banhammer_controller_data) == 0xfd8) ? 1 : -1];
typedef char ui_banhammer_activity_offset[(offsetof(s_network_banhammer_controller_data, last_activity_time) == 0xf8c) ? 1 : -1];

static __forceinline bool user_interface_controller_voice_communications(const c_controller_interface *controller, bool *friends_only)
{
  bool voice_enabled = (bool)(_rotl((unsigned long)controller->flags, 26) & 1);
  bool chat_enabled = (bool)(_rotl((unsigned long)controller->flags, 27) & 1);
  *friends_only = voice_enabled;
  return voice_enabled || chat_enabled;
}









static __forceinline long controller_next(long index)
{
  long next = -1;
  if ((unsigned long)index <= 2)
    next = index + 1;
  return next;
}

namespace {
static __forceinline const wchar_t *controller_display_name(const c_controller_interface *controller)
{
  return controller->display_name;
}
}

bool user_interface_controller_test_button_hold(e_controller_index controller_index, unsigned char button_action, unsigned short duration)
{
  bool result = false;
  const s_user_interface_shared_globals *shared_globals = ::user_interface_shared_tag_globals_try_and_get();
  if (shared_globals) {
    if (button_action == 1) {
      result = true;
    } else if (duration >= shared_globals->hold_delay) {
      result = true;
    }
  }
  return result;
}

static __forceinline bool user_interface_controller_is_unsigned_in_user(const c_controller_interface *controller)
{
  return (_rotl(controller->flags, 30) & 1) != 0;
}

extern "C" long user_interface_controller_get_rumble_enabled(long user_index)
{
  long result = -1;
  if (user_index != -1) {
    long index;
    for (index = 0; index != -1; index = controller_next(index)) {
      c_controller_interface *controller = controller_get((e_controller_index)index);
      bool active = ((const c_controller_interface *)controller)->is_signed_in_to_machine() ||
                    user_interface_controller_is_unsigned_in_user(controller);
      if (active && controller->user_index == user_index)
        break;
    }
    result = index;
  }
  return result;
}

bool user_interface_controller_is_player_profile_valid(e_controller_index index)
{
  c_controller_interface *controller = controller_get(index);
  return controller_in_use(controller);
}

void user_interface_controller_clear_signin_cache(void)
{
  memset(&g_controller_signin_cache, 0, sizeof(g_controller_signin_cache));
}

static __forceinline e_network_interface_user_state network_session_interface_get_local_user_state(long user_index)
{
  return (e_network_interface_user_state)g_network_session_interface_local_users[user_index].state;
}

void user_interface_controller_update_network_properties(e_controller_index controller_index)
{
  c_controller_interface *controller = controller_get(controller_index);
  long user_index = controller->get_user_index();
  if (user_index != -1 && network_session_interface_get_local_user_state(user_index) == _network_session_interface_user_state_exists) {
    s_player_identifier controller_user_identifier;
    unsigned long voice_settings = ::voice_get_controller_settings(controller_index);
#if defined(HALO3_64BIT)
    s_network_player_configuration player_configuration;
    user_interface_controller_get_player_configuration(controller_index, &controller_user_identifier, player_configuration);
#else
    s_player_configuration player_configuration;
    user_interface_controller_get_player_configuration(controller_index, &controller_user_identifier, &player_configuration);
#endif
    if (network_session_interface_get_local_user_identifier(user_index, &controller_user_identifier, false)) {
      network_session_interface_set_local_user_properties(user_index, controller_index, &player_configuration, voice_settings);
#if defined(HALO3_64BIT)
      c_network_session *session = nullptr;
      if (network_life_cycle_try_and_get_squad_session(&session) && session && session->established() && session->is_host())
      {
        auto &membership = session->m_session_membership;
        const long peer = membership.local_peer_index();
        const long player_index = peer != NONE && membership.is_peer_valid(peer) ?
            membership.get_peer(peer)->user_player_indices[user_index] : NONE;
        if (player_index != NONE && membership.is_player_valid(player_index))
        {
          auto &published = membership.get_player(player_index)->configuration.profile;
          if (memcmp(&published, &player_configuration.profile, sizeof(published)) != 0)
          {
            published = player_configuration.profile;
            membership.player_data_updated();
          }
        }
      }
#endif
    }
  }
}

static __forceinline bool user_interface_controller_xbox_live_account_signed_in(e_controller_index controller_index)
{
  return controller_get(controller_index)->is_silver_or_gold_live();
}

static __forceinline bool user_interface_controller_xbox_live_is_guest_account(e_controller_index controller_index)
{
  return controller_get(controller_index)->is_guest();
}

e_controller_index user_interface_controller_get_first_xbox_live_signed_in_non_guest(void)
{
  e_controller_index result = _controller_none;
  for (long index = 0; index != -1; index = controller_next(index)) {
    if (user_interface_controller_xbox_live_account_signed_in((e_controller_index)index) &&
        !user_interface_controller_xbox_live_is_guest_account((e_controller_index)index)) {
      result = (e_controller_index)index;
      break;
    }
  }
  return result;
}

const wchar_t *user_interface_controller_get_player_profile_name(e_controller_index index)
{
  c_controller_interface *controller = controller_get(index);
  if (controller_in_use(controller))
    return controller_display_name(controller);
  else
    return (const wchar_t *)L"";
}


void user_interface_set_last_campaign_level(e_campaign_id campaign_id, e_map_id map_id)
{
  // Initialize each stored mode independently of the outer setup storage.
  unsigned char last_game_setup_storage[sizeof(s_gui_game_setup_storage)];
  s_gui_game_setup_storage *last_game_setup = reinterpret_cast<s_gui_game_setup_storage *>(last_game_setup_storage);
  last_game_setup->multiplayer_settings.s_gui_game_setup_storage::s_multiplayer_settings::s_multiplayer_settings();
  last_game_setup->map_editor_settings.map_variant.c_map_variant::c_map_variant();
  last_game_setup->theater_settings.options.game_options::game_options();
  global_preferences_get_last_game_setup(last_game_setup);
  last_game_setup->campaign_settings.campaign_id = campaign_id;
  last_game_setup->campaign_settings.map_id = map_id;
  last_game_setup->campaign_settings.valid = static_cast<unsigned long>(last_game_setup->campaign_settings.difficulty_level) <= 3;
  global_preferences_set_last_game_setup(last_game_setup);
}





static __forceinline bool user_interface_controller_is_allowed_communications(const c_controller_interface *controller, bool *friends_only)
{
  short flags = (short)((const c_controller_interface *)controller)->flags;
  *friends_only = (bool)(_rotl(flags, 26) & 1);
  bool allowed = (bool)(_rotl(flags, 26) & 1) || (bool)(_rotl(flags, 27) & 1);
  return allowed;
}

static __forceinline unsigned long user_interface_controller_get_ban_flags(e_controller_index controller_index)
{
  s_network_banhammer_controller_data *controller = &g_network_banhammer_globals.controllers[controller_index];
  unsigned long result = 0;
  if (controller->flags & 1)
    result = controller->ban_flags | g_network_banhammer_globals.ban_flags;
  return result;
}

bool user_interface_controller_voice_allowed(e_controller_index controller_index)
{
  bool result = false;
  if (network_squad_session_get_session_class() == 1) {
    result = true;
  } else {
    c_controller_interface *controller = controller_get(controller_index);
    bool friends_only = false;
    result = !controller->is_guest() && user_interface_controller_is_allowed_communications(controller, &friends_only);
    if (result && network_life_cycle_in_matchmaking()) {
      unsigned long ban_flags = user_interface_controller_get_ban_flags(controller_index);
      if (ban_flags & 128)
        result = false;
      else
        result = true;
    }
  }
  return result;
}

bool user_interface_controller_voice_is_for_friends_only(e_controller_index controller_index)
{
  bool result = false;
  if (network_squad_session_get_session_class() != 1) {
    c_controller_interface *controller = controller_get(controller_index);
    bool friends_only = false;
    result = user_interface_controller_voice_allowed(controller_index) && user_interface_controller_voice_communications(controller, &friends_only);
    result = result && friends_only;
  }
  return result;
}

extern "C" unsigned char user_interface_controller_has_blocked_communications(void)
{
  bool result = false;
  if (network_squad_session_get_session_class() != 1) {
    for (long controller_index = 0; controller_index != -1; controller_index = controller_next(controller_index)) {
      c_controller_interface *controller = controller_get((e_controller_index)controller_index);
      bool friends_only = false;
      if (controller->is_signed_in_to_machine() && controller->is_signed_in_to_live() && !controller->is_guest() &&
          !user_interface_controller_is_allowed_communications(controller, &friends_only)) {
        result = true;
        break;
      }
    }
  }
  return result;
}

extern "C" unsigned char user_interface_controller_has_friends_only_communications(void)
{
  bool result = false;
  if (network_squad_session_get_session_class() != 1) {
    for (long controller_index = 0; controller_index != -1; controller_index = controller_next(controller_index)) {
      c_controller_interface *controller = controller_get((e_controller_index)controller_index);
      bool friends_only = false;
      if (controller->is_signed_in_to_machine() && controller->is_signed_in_to_live() && !controller->is_guest() &&
          user_interface_controller_is_allowed_communications(controller, &friends_only) && friends_only) {
        result = true;
        break;
      }
    }
  }
  return result;
}

class c_window_manager;

enum e_gamepad_stick;
enum e_controller_component;
extern "C" {
// @address 0x119a508 g_event_manager_tab_active
bool g_event_manager_tab_active[4];
// @address 0x119a50c g_event_manager_last_tab_times
unsigned long g_event_manager_last_tab_times[4];
// @address 0x119a51c g_event_manager_repeat_start_times
unsigned long g_event_manager_repeat_start_times[4];
// @address 0x119a52c g_event_manager_previous_stick
point2d g_event_manager_previous_stick[4];
// @address 0x119a53c g_event_manager_tab_enabled
bool g_event_manager_tab_enabled;
}

static __forceinline long event_manager_abs(long value)
{
  return value >= 0 ? value : -value;
}

// @address 0x470a18 ?event_manager_tab@@YAXW4e_gamepad_stick@@W4e_controller_index@@PBTpoint2d@@KW4e_controller_component@@@Z
// match: 0x470a18: pointer __restrict qualifier prevents alias reload
void event_manager_tab(e_gamepad_stick gamepad_stick, e_controller_index controller_index, const point2d *__restrict point,
    unsigned long timestamp, e_controller_component controller_component)
{
  const s_user_interface_shared_globals *shared_globals = ::user_interface_shared_tag_globals_try_and_get();
  if (!shared_globals)
    return;
  bool moved[2]; bool previous_moved[2];
  long x = point->x;
  moved[0] = event_manager_abs(x) >= 15000;
  previous_moved[0] = event_manager_abs(g_event_manager_previous_stick[controller_index].x) > 15000;
  long y = point->y;
  moved[1] = event_manager_abs(y) >= 15000;
  previous_moved[1] = event_manager_abs(g_event_manager_previous_stick[controller_index].y) > 15000;
  bool repeating = g_event_manager_repeat_start_times[controller_index] != 0 &&
      timestamp - g_event_manager_repeat_start_times[controller_index] >= (unsigned long)shared_globals->repeat_delay;
  bool held = false;
  if (g_event_manager_last_tab_times[controller_index] != 0)
    held = timestamp - g_event_manager_last_tab_times[controller_index] >=
        (unsigned long)(repeating ? shared_globals->repeat_interval : shared_globals->hold_delay);
  bool tab;
  if (g_event_manager_tab_enabled) {
    bool fresh_x = moved[0] && !previous_moved[0];
    bool fresh_y = moved[1] && !previous_moved[1];
    tab = (fresh_x | held) | fresh_y;
  } else {
    bool tab_x = moved[0] && (!previous_moved[0] || held) && !moved[1] && !previous_moved[1];
    tab = tab_x | (moved[1] && (!previous_moved[1] || held) && !moved[0] && !previous_moved[0]);
  }
  if (x == 0 && y == 0) {
    g_event_manager_last_tab_times[controller_index] = 0;
    g_event_manager_repeat_start_times[controller_index] = 0;
  } else {
    // ODST dispatches each qualifying axis, with a synthetic press even when tab repeat is gated.
    const bool right_stick = gamepad_stick == k_ui_right_stick;
    const long axes[] = { x, y };
    const e_event_type positive[] = { _event_type_tab_right, _event_type_tab_up };
    const e_event_type negative[] = { _event_type_tab_left, _event_type_tab_down };
    const e_controller_component left_components[] = {
      _controller_component_left_stick_left, _controller_component_left_stick_right,
      _controller_component_left_stick_down, _controller_component_left_stick_up
    };
    const e_controller_component right_components[] = {
      _controller_component_right_stick_left, _controller_component_right_stick_right,
      _controller_component_right_stick_down, _controller_component_right_stick_up
    };
    for (long axis = 0; axis < NUMBEROF(axes); ++axis) {
      if (!moved[axis])
        continue;
      const bool forward = axes[axis] > 0;
      if (tab) {
        const long type = (forward ? positive[axis] : negative[axis]) +
            (right_stick ? _event_type_alt_tab_up - _event_type_tab_up : 0);
        s_event_record event = { type, controller_index, controller_component, -1 };
        g_window_manager.handle_global_controller_event(&event);
        g_event_manager_last_tab_times[controller_index] = timestamp;
        if (g_event_manager_repeat_start_times[controller_index] == 0)
          g_event_manager_repeat_start_times[controller_index] = timestamp;
      }
      const long direction = 2 * axis + forward;
      long component = controller_component;
      if (right_stick)
        component = right_components[direction];
      else if (controller_component == _controller_component_left_stick)
        component = left_components[direction];
      s_event_record event = { _event_type_button_press, controller_index, component, -1 };
      g_window_manager.handle_global_controller_event(&event);
    }
  }
  g_event_manager_previous_stick[controller_index] = *point;
}

void event_manager_button_pressed(e_controller_index controller_index, unsigned char button)
{
  s_event_record event;
  event.type = 13;
  event.controller = controller_index;
  switch (button) {
  case k_ui_button_a: event.component = 0; break;
  case k_ui_button_b: event.component = 1; break;
  case k_ui_button_x: event.component = 2; break;
  case k_ui_button_y: event.component = 3; break;
  case k_ui_button_left_shoulder: event.component = 5; break;
  case k_ui_button_right_shoulder: event.component = 4; break;
  case k_ui_button_left_trigger: event.component = 6; break;
  case k_ui_button_right_trigger: event.component = 7; break;
  case k_ui_button_start: event.component = 12; break;
  case k_ui_button_back: event.component = 13; break;
  case k_ui_button_left_thumb: event.component = 14; break;
  case k_ui_button_right_thumb: event.component = 15; break;
  // match: 0x470d70: __assume(0) keeps the button switch an unchecked jump table; without it c2 emits a cmplwi-15 guard plus a default store.
  default: __assume(0);
  }
  event.value = 255;
  g_window_manager.handle_global_controller_event(&event);
}

// @address 0x8974d0 g_user_interface_controller_globals
extern "C" { s_user_interface_controller_globals g_user_interface_controller_globals; }
static __forceinline void user_interface_controller_activate_as_unsigned_in_user(short controller_index, bool activate)
{
  if (controller_index >= 0 && controller_index < 4) {
    c_controller_interface *controller = controller_get((e_controller_index)controller_index);
    if (activate) {
      if (!user_interface_controller_is_unsigned_in_user(controller) && !controller->is_signed_in_to_machine())
        controller->set_as_unsigned_in_user(activate);
    } else {
      if (user_interface_controller_is_unsigned_in_user(controller))
        controller->set_as_unsigned_in_user(activate);
    }
  }
}
static __forceinline void user_interface_controller_switch_to_offline(e_controller_index controller_index)
{
  s_user_interface_controller *controller = &g_user_interface_controller_globals.controllers[controller_index];
  controller->hopper_access_flags = 0;
  controller->flags = 0;
  controller->griefer = 0;
  controller->notification_pending = 0;
  controller->reserved10 = 0;
  memset(controller->reserved11, 0, sizeof(controller->reserved11));
}

extern "C" {

}

#if defined(HALO3_64BIT)
static long user_interface_controller_profile_completion(const c_player_profile_interface &profile, long mode);
#endif

void user_interface_controller_update(void)
{
  unsigned long milliseconds = g_user_interface_globals.milliseconds.value;
  __lwsync();
  if (game_in_progress()) {
#if defined(HALO3_64BIT)
    gui_widget_begin_player_control_frame();
#endif
    s_user_interface_controller_globals *ui_globals = &g_user_interface_controller_globals;
    if (ui_globals->events[0].type) {
      g_window_manager.handle_global_controller_event(&ui_globals->events[0]);
      ui_globals->events[0] = ui_globals->events[1];
      ui_globals->events[1] = ui_globals->events[2];
      ui_globals->events[2] = ui_globals->events[3];
      memset(&ui_globals->events[3], 0, sizeof(ui_globals->events[3]));
    } else if (!ui_globals->inhibited) {
      event_manager_update(milliseconds);
    }
#if defined(HALO3_64BIT)
    carnage_report_update_loading(milliseconds);
    // ODST 0x82099684 reads the levels unlock mask after enumeration
    // completes. The port keeps that byte as pad703.
    const bool enumerating_levels = g_level_globals.enumeration_task_id != -1 &&
      g_level_globals.enumeration_complete.peek() == 0;
    const unsigned int unlock_dirty = enumerating_levels ? 0 : g_level_globals.pad703;
    for (long index = 0; index != -1; index = controller_next(index)) {
      const auto controller_index = (e_controller_index)index;
      auto *controller = controller_get(controller_index);
      const long user_index = controller->get_user_index();
      if (user_index < 0 || user_index >= 4)
        continue;

      s_player_configuration configuration;
      if (!network_session_interface_get_local_user_properties(user_index, nullptr, &configuration, nullptr))
        continue;

      auto *profile = controller->get_player_profile_interface();
      s_player_appearance appearance;
      profile->get_player_appearance(&appearance);
      // The port exposes unlocks through completion and the available armor
      // permutations. Compare the values that would actually be published.
      const unsigned int controller_bit = 1u << index;
      const bool unlock_changed = !enumerating_levels && ((unlock_dirty & controller_bit) != 0 ||
        user_interface_controller_get_player_campaign_completion(configuration, false) !=
          user_interface_controller_profile_completion(*profile, 0) ||
        user_interface_controller_get_player_campaign_completion(configuration, true) !=
          user_interface_controller_profile_completion(*profile, 1) ||
        memcmp(appearance.selections, configuration.client.appearance.selections, sizeof(appearance.selections)) != 0);
      if (wcsncmp(configuration.client.appearance.service_tag, appearance.service_tag,
          NUMBEROF(appearance.service_tag)) != 0 || unlock_changed)
      {
        user_interface_controller_update_network_properties(controller_index);
        if (unlock_dirty & controller_bit)
          g_level_globals.pad703 &= ~controller_bit;
      }
    }
#endif
  }
  controller_update_all(milliseconds);
}


void user_interface_controller_update_profile_error(e_controller_index controller_index)
{
  if (user_interface_controller_is_player_profile_valid(controller_index) &&
      (user_interface_controller_is_unsigned_in_user(controller_get(controller_index)) ||
       !simulation_starting_up() || tls_game_globals()->options.game_mode != 3)) {
    g_user_interface_controller_globals.error_posted[controller_index] = 1;
    g_gui_error_manager.post_error_with_custom_message(0x20014, 0, 0, controller_index, true, true);
  } else {
    g_user_interface_controller_globals.error_posted[controller_index] = 0;
  }
  user_interface_controller_update_network_properties(controller_index);
}

// @address 0x89490 ?down_msec@c_abstract_button@@QAAGXZ
// match: 0x470398: inline lets event_manager_update inline down_msec; out of line it shifts the register allocation
#if defined(_XBOX) && !defined(__clang__)
inline unsigned short c_abstract_button::down_msec()
#else
unsigned short c_abstract_button::down_msec()
#endif
{
  unsigned short milliseconds = 0;
  if (!latched() && access_valid())
    milliseconds = m_down_milliseconds;
  return milliseconds;
}

extern "C" {
// @address 0x119a508 g_event_manager_tab_active

}

static __forceinline void input_abstraction_get_input_state(e_controller_index controller_index, s_game_input_state **input_state)
{
  *input_state = &input_abstraction_globals.input_states[controller_index];
}

static __forceinline long event_manager_sign(long value)
{
  return value != 0 ? (value < 0 ? -1 : 1) : 0;
}

static __forceinline void event_manager_stick_moved(e_controller_index controller_index, const point2d *vector, e_controller_component component)
{
  s_event_record event;
  event.controller = controller_index;
  event.component = component;
  event.value = -1;
  if (event_manager_abs(vector->x) >= 15000) {
    event.type = event_manager_sign(vector->x) > 0 ? 8 : 6;
    g_window_manager.handle_global_controller_event(&event);
  }
  if (event_manager_abs(vector->y) >= 15000) {
    event.type = event_manager_sign(vector->y) > 0 ? 5 : 7;
    g_window_manager.handle_global_controller_event(&event);
  }
}

// 0x470398
void event_manager_update(unsigned long milliseconds)
{
  // Retail emits releases for B and X with the preceding held-frame count.
  static unsigned char previous_button_frames[k_number_of_controllers][2];
  const long release_buttons[] = { k_ui_button_b, k_ui_button_x };
  const e_controller_component release_components[] = { _controller_component_button_b, _controller_component_button_x };
  for (long controller = 0; controller != -1; controller = controller_next(controller)) {
    e_controller_index controller_index = (e_controller_index)controller;
    s_game_input_state *input_state;
    input_abstraction_get_input_state(controller_index, &input_state);
    e_controller_component component = (e_controller_component)k_ui_component_left_stick;
    bool stop = true;
    point2d vector = { 0 };
    bool input_ignored = false;
    if (!input_ignored) {
      if (input_state->buttons[k_ui_button_a].down_frames() == 1) {
        event_manager_button_pressed(controller_index, k_ui_button_a);
      } else if (input_state->buttons[k_ui_button_b].down_frames() == 1) {
        event_manager_button_pressed(controller_index, k_ui_button_b);
      } else if (input_state->buttons[k_ui_button_x].down_frames() == 1) {
        event_manager_button_pressed(controller_index, k_ui_button_x);
      } else if (input_state->buttons[k_ui_button_y].down_frames() == 1) {
        event_manager_button_pressed(controller_index, k_ui_button_y);
      } else if (input_state->buttons[k_ui_button_left_shoulder].down_frames() == 1) {
        event_manager_button_pressed(controller_index, k_ui_button_left_shoulder);
      } else if (input_state->buttons[k_ui_button_right_shoulder].down_frames() == 1) {
        event_manager_button_pressed(controller_index, k_ui_button_right_shoulder);
      } else if (input_state->buttons[k_ui_button_start].down_frames() == 1) {
        event_manager_button_pressed(controller_index, k_ui_button_start);
      } else if (input_state->buttons[k_ui_button_back].down_frames() == 1) {
        event_manager_button_pressed(controller_index, k_ui_button_back);
      } else if (input_state->buttons[k_ui_button_left_trigger].down_frames() == 1) {
        event_manager_button_pressed(controller_index, k_ui_button_left_trigger);
      } else if (input_state->buttons[k_ui_button_right_trigger].down_frames() == 1) {
        event_manager_button_pressed(controller_index, k_ui_button_right_trigger);
      } else if (input_state->buttons[k_ui_button_left_thumb].down_frames() == 1) {
        event_manager_button_pressed(controller_index, k_ui_button_left_thumb);
      } else if (input_state->buttons[k_ui_button_right_thumb].down_frames() == 1) {
        event_manager_button_pressed(controller_index, k_ui_button_right_thumb);
      } else {
        stop = false;
        if (input_state->thumbsticks[0].x != 0 || input_state->thumbsticks[0].y != 0) {
          vector.x = event_manager_abs(input_state->thumbsticks[0].x) >= 15000 ? input_state->thumbsticks[0].x : 0;
          vector.y = event_manager_abs(input_state->thumbsticks[0].y) >= 15000 ? input_state->thumbsticks[0].y : 0;
        }
        if (vector.x == 0 && vector.y == 0) {
          long direction_count = 0;
          if (user_interface_controller_test_button_hold(_controller1,
                  input_state->buttons[k_ui_button_dpad_up].down_frames(),
                  input_state->buttons[k_ui_button_dpad_up].down_msec())) {
            vector.x = 0;
            vector.y = 1;
            component = (e_controller_component)k_ui_component_dpad_up;
            direction_count++;
          }
          if (user_interface_controller_test_button_hold(_controller1,
                  input_state->buttons[k_ui_button_dpad_down].down_frames(),
                  input_state->buttons[k_ui_button_dpad_down].down_msec())) {
            vector.x = 0;
            vector.y = -1;
            component = (e_controller_component)k_ui_component_dpad_down;
            direction_count++;
          }
          if (user_interface_controller_test_button_hold(_controller0,
                  input_state->buttons[k_ui_button_dpad_right].down_frames(),
                  input_state->buttons[k_ui_button_dpad_right].down_msec())) {
            vector.x = 1;
            vector.y = 0;
            component = (e_controller_component)k_ui_component_dpad_right;
            direction_count++;
          }
          if (user_interface_controller_test_button_hold(_controller0,
                  input_state->buttons[k_ui_button_dpad_left].down_frames(),
                  input_state->buttons[k_ui_button_dpad_left].down_msec())) {
            vector.x = -1;
            vector.y = 0;
            component = (e_controller_component)k_ui_component_dpad_left;
            direction_count++;
          }
          if (direction_count > 1) {
            vector.x = 0;
            vector.y = 0;
          }
          if (vector.x != 0 || vector.y != 0) {
            vector.x *= 32767;
            vector.y *= 32767;
          }
        }
        if (vector.x != 0 || vector.y != 0) {
          event_manager_tab((e_gamepad_stick)k_ui_left_stick, controller_index, &vector, milliseconds, component);
          g_event_manager_tab_active[controller] = true;
        } else if (g_event_manager_tab_active[controller]) {
          event_manager_tab((e_gamepad_stick)k_ui_left_stick, controller_index, &vector, milliseconds, component);
          g_event_manager_tab_active[controller] = false;
        }
        if (input_state->thumbsticks[1].x != 0 || input_state->thumbsticks[1].y != 0) {
          vector.x = event_manager_abs(input_state->thumbsticks[1].x) >= 15000 ? input_state->thumbsticks[1].x : 0;
          vector.y = event_manager_abs(input_state->thumbsticks[1].y) >= 15000 ? input_state->thumbsticks[1].y : 0;
          if (vector.x != 0 || vector.y != 0) {
            event_manager_tab((e_gamepad_stick)k_ui_right_stick, controller_index, &vector, milliseconds, component);
            event_manager_stick_moved(controller_index, &vector, component);
          }
        }
      }
    } else {
      stop = false;
    }
    for (long button = 0; button < NUMBEROF(release_buttons); ++button) {
      unsigned char &previous_frames = previous_button_frames[controller][button];
      const unsigned char frames = input_state->buttons[release_buttons[button]].down_frames();
      if (!frames && previous_frames) {
        s_event_record event = { _event_type_button_release, controller_index, release_components[button], previous_frames };
        g_window_manager.handle_global_controller_event(&event);
      }
      previous_frames = frames;
    }
    if (stop)
      break;
  }
}

void user_interface_controller_reset(e_controller_index controller_index)
{
  c_controller_interface *controller = controller_get(controller_index);
  user_interface_controller_is_player_profile_valid(controller_index);
  user_interface_controller_switch_to_offline(controller_index);
  if (controller_in_use(controller))
    network_session_interface_remove_local_user(controller->get_user_index());
  if (user_interface_controller_is_unsigned_in_user(controller))
    user_interface_controller_activate_as_unsigned_in_user((short)controller_index, false);
  controller->reset_user_index();
}

// match: 0x46f9b8: #pragma function keeps bl memset out-of-line; without it c2 inlines the zeroing as a stw/bdnz store loop.
#pragma function(memset)
static __forceinline void user_interface_controller_configuration_initialize(s_player_configuration *configuration)
{
  memset(configuration, 0, sizeof(*configuration));
  memset(&configuration->client.appearance, 0, sizeof(configuration->client.appearance));
  configuration->host.team_index = 0;
  configuration->client.desired_team_index = 0;
  configuration->client.repeated_play_coefficient = -1;
}
// match: 0x46f9b8: restores intrinsic memset so the later name-clearing memset inlines as stores; without it c2 emits bl memset and swaps r24/r25.
#pragma intrinsic(memset)
static __forceinline bool user_interface_controller_user_valid(long user_index)
{
  return user_index >= 0 && user_index < 4;
}
static __forceinline unsigned long user_interface_controller_cheats(e_controller_index index)
{
  unsigned long result = 0;
  s_network_banhammer_controller_data *controller = &g_network_banhammer_globals.controllers[index];
  if (controller->flags & 1)
    result = g_network_banhammer_globals.controllers[index].cheats | g_network_banhammer_globals.cheats;
  return result;
}
static __forceinline long user_interface_controller_repeated_play(e_controller_index index)
{
  long result = 0;
  s_network_banhammer_controller_data *controller = &g_network_banhammer_globals.controllers[index];
  if (controller->flags & 1)
    result = controller->repeated_play_index;
  return result;
}
static __forceinline bool user_interface_controller_growth_banned(e_controller_index index)
{
  bool result = 0;
  s_network_banhammer_controller_data *controller = &g_network_banhammer_globals.controllers[index];
  if (controller->flags & 1)
    result = (controller->flags >> 1) & 1;
  return result;
}
static __forceinline void user_interface_controller_name_copy(wchar_t *destination, const wchar_t *source)
{
  for (long index = 0; index <= 15; index++, source++) {
    if ((destination[index] = *source) == 0)
      break;
  }
  destination[15] = 0;
}

#if defined(HALO3_64BIT)
static void user_interface_controller_build_high_score(
    const s_player_profile_high_score &best, bool firefight, s_player_high_score &score)
{
    if (best.map_id <= 0)
        return;
    score.map_id = best.map_id;
    score.insertion_point = best.insertion_point;
    score.score = best.score;
    score.player_count = best.player_count;
    if (firefight && VALID_INDEX(best.insertion_point, k_levels_maximum_insertion_points))
    {
        levels_insertion_datum level;
        if (levels_try_and_get_insertion(best.map_id, &level) &&
            best.insertion_point < level.insertion_count && level.names[best.insertion_point][0])
        {
            memcpy(score.level_name, level.names[best.insertion_point], sizeof(level.names[0]));
            return;
        }
    }
    s_datum level;
    if (g_level_globals.map_levels && levels_try_and_get_datum(g_level_globals.map_levels, best.map_id, &level))
        memcpy(score.level_name, level.display_name, sizeof(level.display_name));
}

static long user_interface_controller_profile_completion(const c_player_profile_interface &profile, long mode)
{
    const auto &maps = profile.campaign.map_completed_flags[mode];
    const long count = levels_get_main_campaign_map_count(1);
    if (count <= 0 || count > NUMBEROF(maps))
        return 4;

    long partial = 4;
    for (long difficulty = 3; difficulty >= 0; --difficulty)
    {
        const unsigned long mask = 0xfu & (0xfu << difficulty);
        long completed = 0;
        for (long map = 0; map < count; ++map)
            completed += (maps[map] & mask) != 0;
        if (completed == count)
            return difficulty;
        if (completed && partial == 4)
            partial = 5 + difficulty;
    }
    return partial;
}

// ODST has its own service-record fields. The full PC configuration packet
// already carries the retired Bungie.net user and displayed-statistics fields.
// The version nibble distinguishes ODST records from older clients' statistics.
static const unsigned long k_odst_configuration_version_mask = 0xf0000000u;
static const unsigned long k_odst_configuration_version = 0xa0000000u;
static const unsigned long k_odst_configuration_high_scores = 0x00008000u;
static const unsigned long k_odst_score_word_mask = 0x1ffffu;

static bool user_interface_controller_has_odst_records(const s_player_configuration_from_client &client)
{
    return ((unsigned long)client.bungienet_user & k_odst_configuration_version_mask) == k_odst_configuration_version;
}

static const s_player_configuration_profile *user_interface_controller_network_profile(const s_player_identifier *identifier)
{
    c_network_session *session = nullptr;
    if (!identifier || !network_life_cycle_try_and_get_squad_session(&session) || !session || !session->established())
        return nullptr;
    const long index = user_interface_session_get_player_index(identifier, session);
    return index != NONE ? &session->get_session_membership()->get_player(index)->configuration.profile : nullptr;
}

long user_interface_controller_get_player_campaign_completion(const s_player_configuration &configuration, bool cooperative,
    const s_player_identifier *identifier)
{
    const auto &client = configuration.client;
    long completion = client.bungienet_user_role;
    if (cooperative)
    {
        completion = 4;
        if (user_interface_controller_has_odst_records(client))
            completion = ((unsigned long)client.bungienet_user >> 24) & 0xf;
        else if (const auto *profile = user_interface_controller_network_profile(identifier))
        {
            if (profile->bungienet_secondary_role != 0 || profile->entries[0].identifier || profile->entries[1].identifier)
                completion = profile->bungienet_secondary_role;
        }
    }
    return VALID_INDEX(completion, 9) ? completion : 4;
}

template<typename t_profile_record>
static void user_interface_controller_export_high_score(t_profile_record &record, const s_player_high_score &score)
{
    if (score.map_id <= 0)
        return;
    record.identifier = score.map_id;
    for (long i = 0; i < NUMBEROF(record.text); ++i)
        record.text[i] = (unsigned short)score.level_name[i];
    memcpy(record.metadata, &score.score, sizeof(score.score));
}

static void user_interface_controller_export_odst_records(const c_player_profile_interface &profile,
    unsigned long controller_flags, s_player_configuration_from_client &client, s_player_configuration_profile *expanded)
{
    const bool had_odst_records = user_interface_controller_has_odst_records(client) &&
        (client.bungienet_user & k_odst_configuration_high_scores);
    client.bungienet_user_role = (signed char)user_interface_controller_profile_completion(profile, 0);
    const long coop_completion = user_interface_controller_profile_completion(profile, 1);
    unsigned long flags = (controller_flags & 0x7fffu) | k_odst_configuration_version | ((unsigned long)coop_completion << 24);
    auto &stats = client.displayed_statistics;
    if (had_odst_records)
        stats = {};
    client.bungienet_user = flags;
    if (expanded)
        expanded->bungienet_secondary_role = (signed char)coop_completion;
    if (stats.valid && !expanded)
        return;

    s_player_profile_high_scores scores;
    if (!profile.read_high_scores(&scores))
        return;
    if (expanded)
    {
        for (long type = 0; type < 2; ++type)
        {
            const auto &records = type ? scores.firefight : scores.campaign;
            s_player_high_score solo, coop;
            user_interface_controller_build_high_score(records[0], type != 0, solo);
            user_interface_controller_build_high_score(records[1], type != 0, coop);
            user_interface_controller_export_high_score(expanded->text[type], solo);
            user_interface_controller_export_high_score(expanded->entries[type], coop);
            expanded->entries[type].value = (short)coop.player_count;
        }
    }
    if (stats.valid)
        return;
    stats = {};
    stats.valid = true;
    flags |= k_odst_configuration_high_scores;
    long *const low[] = { &stats.ranked_completed, &stats.unranked_completed, &stats.custom_completed, &stats.ranked_won };
    long *const middle[] = { &stats.unranked_won, &stats.custom_won, &stats.ranked_played, &stats.unranked_played };
    unsigned long high[] = { 0, 0 };
    for (long mode = 0; mode < 4; ++mode)
    {
        const auto &score = mode < 2 ? scores.campaign[mode] : scores.firefight[mode - 2];
        if (score.map_id <= 0 || score.map_id >= (1 << 14) ||
            ((mode & 1) && (score.player_count < 2 || score.player_count > 4)))
            continue;
        unsigned long score_bits;
        memcpy(&score_bits, &score.score, sizeof(score_bits));
        const unsigned long insertion = VALID_INDEX(score.insertion_point, 15) ? score.insertion_point : 15;
        const unsigned long players = (mode & 1) ? score.player_count - 1 : 0;
        const unsigned __int64 record = score_bits | ((unsigned __int64)score.map_id << 32) |
            ((unsigned __int64)players << 46) | ((unsigned __int64)insertion << 48);
        *low[mode] = record & k_odst_score_word_mask;
        *middle[mode] = (record >> 17) & k_odst_score_word_mask;
        high[mode / 2] |= ((unsigned long)(record >> 34) & 0xffffu) << (16 * (mode % 2));
        flags |= (unsigned long)(record >> 50) << (16 + 2 * mode);
    }
    stats.first_played = high[0];
    stats.last_played = high[1];
    client.bungienet_user = flags;
}

// ODST 0x8253abf0 and 0x8253ad18 provide the Firefight map, score and co-op count.
void user_interface_controller_get_player_high_scores(const s_player_identifier &identifier,
    const s_player_configuration &configuration, s_player_high_scores *scores)
{
    *scores = {};
    const auto &client = configuration.client;
    const auto &stats = client.displayed_statistics;
    if (user_interface_controller_has_odst_records(client) &&
        (client.bungienet_user & k_odst_configuration_high_scores) && stats.valid)
    {
        const long low[] = { stats.ranked_completed, stats.unranked_completed, stats.custom_completed, stats.ranked_won };
        const long middle[] = { stats.unranked_won, stats.custom_won, stats.ranked_played, stats.unranked_played };
        const unsigned long high[] = { (unsigned long)stats.first_played, (unsigned long)stats.last_played };
        for (long mode = 0; mode < 4; ++mode)
        {
            const unsigned __int64 record = (low[mode] & k_odst_score_word_mask) |
                ((unsigned __int64)(middle[mode] & k_odst_score_word_mask) << 17) |
                ((unsigned __int64)((high[mode / 2] >> (16 * (mode % 2))) & 0xffffu) << 34) |
                ((unsigned __int64)(((unsigned long)client.bungienet_user >> (16 + 2 * mode)) & 3) << 50);
            const unsigned long score_bits = (unsigned long)record;
            if ((score_bits & 0xff800000u) >= 0x7f800000u)
                continue;
            s_player_profile_high_score best = {};
            memcpy(&best.score, &score_bits, sizeof(best.score));
            best.map_id = (record >> 32) & 0x3fff;
            best.player_count = (mode & 1) ? ((record >> 46) & 3) + 1 : 0;
            const short insertion = (record >> 48) & 0xf;
            best.insertion_point = insertion == 15 ? NONE : insertion;
            if (mode < 2)
                user_interface_controller_build_high_score(best, false, scores->campaign[mode]);
            else
                user_interface_controller_build_high_score(best, true, scores->firefight[mode - 2]);
        }
        return;
    }

    if (const auto *profile = user_interface_controller_network_profile(&identifier))
    {
        for (long type = 0; type < 2; ++type)
        {
            const auto &solo = profile->text[type];
            const auto &coop = profile->entries[type];
            s_player_high_score *pair = type ? scores->firefight : scores->campaign;
            if (solo.identifier)
            {
                pair[0].map_id = solo.identifier;
                memcpy(pair[0].level_name, solo.text, sizeof(solo.text));
                memcpy(&pair[0].score, solo.metadata, sizeof(pair[0].score));
            }
            if (coop.identifier && coop.value >= 2 && coop.value <= k_number_of_controllers)
            {
                pair[1].map_id = coop.identifier;
                pair[1].player_count = coop.value;
                memcpy(pair[1].level_name, coop.text, sizeof(coop.text));
                memcpy(&pair[1].score, coop.metadata, sizeof(pair[1].score));
            }
        }
        if (scores->campaign[0].map_id != NONE || scores->campaign[1].map_id != NONE ||
            scores->firefight[0].map_id != NONE || scores->firefight[1].map_id != NONE)
            return;
    }

    // Local service records can also be opened from a pre-ODST configuration.
    for (e_controller_index index = first_controller(); index != _controller_none; index = next_controller(index))
    {
        c_controller_interface *controller = controller_get(index);
        if (!controller->in_use())
            continue;
        s_player_identifier local_identifier;
        controller->get_player_identifier(&local_identifier);
        if (!player_identifier_compare(&identifier, &local_identifier))
            continue;
        s_player_profile_high_scores bests;
        if (controller->get_player_profile_interface()->read_high_scores(&bests))
        {
            for (long mode = 0; mode < NUMBEROF(scores->campaign); ++mode)
            {
                user_interface_controller_build_high_score(bests.campaign[mode], false, scores->campaign[mode]);
                user_interface_controller_build_high_score(bests.firefight[mode], true, scores->firefight[mode]);
            }
        }
        break;
    }
}
#endif

// @address 0x46f9b8 ?user_interface_controller_get_player_configuration@@YAXW4e_controller_index@@PAUs_player_identifier@@PAUs_player_configuration@@@Z
#if defined(HALO3_64BIT)
static void user_interface_controller_build_player_configuration(e_controller_index controller_index, s_player_identifier *identifier,
    s_player_configuration *configuration, s_player_configuration_profile *expanded)
#else
void user_interface_controller_get_player_configuration(
    e_controller_index controller_index, s_player_identifier *identifier, s_player_configuration *configuration)
#endif
{
  s_user_interface_controller *ui_controller = &g_user_interface_controller_globals.controllers[controller_index];
  c_controller_interface *controller = controller_get(controller_index);
  c_player_profile_interface *profile = controller->get_player_profile_interface();
  long user_index = controller->get_user_index();
  bool user_valid = user_interface_controller_user_valid(user_index);
  if (identifier)
    controller->get_player_identifier(identifier);
  if (configuration) {
    unsigned long voice_settings = 0;
    e_controller_index local_controller;
    s_player_configuration *result = configuration;
    user_interface_controller_configuration_initialize(result);
    if (!user_valid || !network_session_interface_get_local_user_properties(user_index, &local_controller, configuration, &voice_settings))
      user_interface_controller_configuration_initialize(result);
    memset(result, 0, sizeof(result->client.name));
    user_interface_controller_name_copy(result->client.name, controller_display_name(controller));
    profile->get_player_appearance(&result->client.appearance);
    result->client.gamer_zone = profile->gamer_zone;
    result->client.gamer_region = profile->gamer_region;
    memcpy(&result->client.is_griefer, &ui_controller->griefer, sizeof(result->client.is_griefer));
    result->client.hopper_access_flags = ui_controller->hopper_access_flags;
#if defined(HALO3_64BIT)
    user_interface_controller_export_odst_records(*profile, ui_controller->flags, result->client, expanded);
#else
    result->client.bungienet_user = ui_controller->flags;
    result->client.bungienet_user_role = (unsigned char)user_interface_controller_get_campaign_progress(profile);
#endif
    result->client.is_content_creator = ((c_controller_interface *)controller)->flags & 1;
    result->client.desired_team_index = -1;
    memcpy(&result->client.ready, &ui_controller->desires_veto, sizeof(result->client.ready));
    memcpy(&result->client.desires_rematch, &ui_controller->desires_rematch, sizeof(result->client.desires_rematch));
    result->client.cheat_flags = user_interface_controller_cheats(controller_index);
    result->client.player_flags = user_interface_controller_get_ban_flags(controller_index);
    result->client.repeated_play_coefficient = user_interface_controller_repeated_play(controller_index);
    result->client.experience_growth_banned = user_interface_controller_growth_banned(controller_index);
  }
}

#if defined(HALO3_64BIT)
void user_interface_controller_get_player_configuration(
    e_controller_index controller_index, s_player_identifier *identifier, s_player_configuration *configuration)
{
    user_interface_controller_build_player_configuration(controller_index, identifier, configuration, nullptr);
}

// ODST 0x825391d8 also exports the full service record for callers with
// storage for the expanded configuration.
void user_interface_controller_get_player_configuration(e_controller_index controller_index, s_player_identifier *identifier,
    s_network_player_configuration &configuration)
{
    configuration.profile = {};
    configuration.profile.bungienet_secondary_role = 4;
    if (!VALID_INDEX(controller_index, k_number_of_controllers))
    {
        user_interface_controller_configuration_initialize(&configuration);
        configuration.client.bungienet_user_role = 4;
        return;
    }

    user_interface_controller_build_player_configuration(controller_index, identifier, &configuration, &configuration.profile);
}
#endif

static __forceinline bool user_interface_controller_progress_test(const c_player_profile_interface *profile, long table, long level, long difficulty)
{
  bool result = false;
  if ((level == -1 || level >= 0 && level < sizeof(profile->campaign.map_completed_flags[table])) && difficulty >= 0 && difficulty < 4)
    result = level != -1 ? (profile->campaign.map_completed_flags[table][level] & (1 << difficulty)) != 0 : false;
  return result;
}



// @address 0x470f68 user_interface_controller_get_campaign_progress
extern "C" long user_interface_controller_get_campaign_progress(c_player_profile_interface *configuration_profile)
{
  long result = 4;
  long map_count = levels_get_main_campaign_map_count(1);
  if (0 < map_count) {
    bool completed[4][64];
    bool any_completed[4];
    bool all_completed[4];
    for (long difficulty = 3; difficulty >= 0; difficulty--) {
      long level = 0;
      any_completed[difficulty] = false;
      all_completed[difficulty] = true;
      if (map_count <= 0)
        continue;
      do {
        completed[difficulty][level] = user_interface_controller_progress_test(configuration_profile, 0, level, difficulty) ||
            user_interface_controller_progress_test(configuration_profile, 1, level, difficulty);
        bool higher = false;
        any_completed[difficulty] = any_completed[difficulty] || completed[difficulty][level];
        for (long higher_difficulty = difficulty; higher_difficulty < 4; higher_difficulty++)
          higher = higher || completed[higher_difficulty][level];
        all_completed[difficulty] = all_completed[difficulty] && higher;
        level++;
      } while (level < map_count);
    }
    if (all_completed[3])
      result = 3;
    else if (all_completed[2])
      result = 2;
    else if (all_completed[1])
      result = 1;
    else if (all_completed[0])
      result = 0;
    else if (any_completed[3])
      result = 8;
    else if (any_completed[2])
      result = 7;
    else if (any_completed[1])
      result = 6;
    else if (any_completed[0])
      result = 5;
  }
  return result;
}

long c_main_menu_screen_widget::get_signed_in_controller_count(e_controller_index *first_controller_index)
{
  long count = 0;
  if (first_controller_index)
    *first_controller_index = _controller_none;
  for (long index = 0; index < 4; index++) {
    if (controller_in_use(controller_get((e_controller_index)index))) {
      if (first_controller_index && *first_controller_index == _controller_none)
        *first_controller_index = (e_controller_index)index;
      count++;
    }
  }
  return count;
}
