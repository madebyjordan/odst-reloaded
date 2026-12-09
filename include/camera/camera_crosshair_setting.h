#ifndef CAMERA_CAMERA_CROSSHAIR_SETTING_H
#define CAMERA_CAMERA_CROSSHAIR_SETTING_H

// PC: the Crosshair Position setting ([display] crosshair_position, ODST_CROSSHAIR_POSITION; live: Start Menu >
// Settings > Gameplay / HUD). The same as Halo 3 Reloaded's.
//
// The game places the first-person reticle below center by setting command->focus_offset.j (the observer's vertical
// view offset) to global_game_globals->player_control[0].crosshair_location.y in c_first_person_camera::update. That
// one offset drives the camera's upward tilt and direction_error (observer_result_compute_parameters), the HUD's
// crosshair projection, the first-person weapon's downward pitch (first_person_weapons_compute_view_offset_matrix)
// and motion blur's center. Centered sets it to zero, which centers the camera, the aim and the reticle and keeps
// focus_offset.i (1.0f, the HUD's perspective opacity).
//
// The first-person weapon and arm meshes were made for that downward pitch: without it the gun points level and the
// unfinished left forearm and elbow can come into view. Centered keeps the gun level (its barrel and muzzle markers
// parallel to the centered aim) and drops it a little in the camera's space, which keeps the elbow off the screen.

#if !defined(_XBOX) || defined(__clang__)
extern "C" int __cdecl port_config_centered_crosshair(void); // 0 lowered (ODST's own), 1 centered

static inline float camera_crosshair_setting_vertical_offset(float lowered_y)
{
    return port_config_centered_crosshair() ? 0.0f : lowered_y;
}

static inline float camera_crosshair_setting_viewmodel_z_offset(void)
{
    return port_config_centered_crosshair() ? -0.018f : 0.0f;
}
#else
static inline float camera_crosshair_setting_vertical_offset(float lowered_y) { return lowered_y; }
static inline float camera_crosshair_setting_viewmodel_z_offset(void) { return 0.0f; }
#endif

#endif // CAMERA_CAMERA_CROSSHAIR_SETTING_H
