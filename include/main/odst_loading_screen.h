#ifndef MAIN_ODST_LOADING_SCREEN_H
#define MAIN_ODST_LOADING_SCREEN_H

// Halo 3: ODST's retail loading screen (port/probe/extra/odst_loading_screen.cpp). Its data comes from the user's ODST
// Disc 1 at startup; when it cannot (or HALO3_ODST_LOADING_SCREEN=0) odst_loading_screen_available() is false and
// Halo 3's ring loading screen draws as before.

// Installs the retail Bink pixel shader in shared slot 1 and loading shaders in slots 2 through 7.
void odst_loading_screen_initialize_shared_shaders();
bool odst_bink_uses_retail_shader();
// c_rasterizer::initialize: the screen's vertex declaration, quad, textures.
void odst_loading_screen_initialize();
bool odst_loading_screen_available();

// main_render_loading_frame / main_render_update_loading: a load starts (render_initialize_loading_screen's place).
void odst_loading_screen_begin();
// main_render_update_loading_progress (0x821aedc8)
void odst_loading_screen_update_progress(float value);
// main_render_draw_loading_screen (0x821aeb00), after its device-owner checks
void odst_loading_screen_draw();
// render_is_loading_complete (0x821aec00); *outro_started when it just reached 90% (the window manager fades in)
bool odst_loading_screen_is_complete(bool *outro_started);
// render_is_load_recently_complete (0x821aed48)
bool odst_loading_screen_recently_complete();
// main_render_update_loading once no load is on (0x821aefe0)
void odst_loading_screen_end();

#endif
