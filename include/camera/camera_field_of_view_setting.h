#ifndef CAMERA_CAMERA_FIELD_OF_VIEW_SETTING_H
#define CAMERA_CAMERA_FIELD_OF_VIEW_SETTING_H

// PC: the Field of View setting ([display] field_of_view, ODST_FOV; live: Start Menu > Settings > Gameplay / HUD).
//
// The setting is in degrees across a 4:3 frame, from ODST's own player view (PORT_FIELD_OF_VIEW_ORIGINAL in
// port/sdk/runtime/port_config.h) to 20 wider. It multiplies the player's horizontal view by degrees / ODST's own,
// zoom levels included (a 2x zoom is 2x of the wider view):
// - first_person_camera.cpp: on foot and in first-person seats;
// - following_camera.cpp: the third-person vehicle camera.
// The weapon in hand widens with it, as the game draws it: its camera is the player's view narrowed by
// c_first_person_view::m_fov_scale, so a wider view shows it smaller. The reticle stays on the aim at any width:
// observer_result_compute_parameters places it by the view's tangent. A screen effect's lens (VISR's) works on ODST's
// own view and is widened with it: render_objects_screen_effect_field_of_view. Cinematics, the dead camera and the flying
// cameras are left as they were.

#if !defined(_XBOX) || defined(__clang__)
extern "C" float __cdecl port_config_field_of_view_scale(void); // 1 at ODST's own

static inline float camera_field_of_view_setting_scale(void)
{
    return port_config_field_of_view_scale();
}
#else
static inline float camera_field_of_view_setting_scale(void) { return 1.0f; }
#endif

#endif // CAMERA_CAMERA_FIELD_OF_VIEW_SETTING_H
