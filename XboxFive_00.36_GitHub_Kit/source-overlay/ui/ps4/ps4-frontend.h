/*
 * xemu-ps4: the PS4 frontend's pieces (xemu-ps4.c, ps4-present.cc, ps4-hud.cc)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef UI_PS4_PS4_FRONTEND_H
#define UI_PS4_PS4_FRONTEND_H

#include <stdbool.h>
#include <SDL3/SDL.h>
#include "hw/xbox/nv2a/nv2a_vk_ps4.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ps4-present.cc: VideoOut swapchain on the renderer's device, ImGui on top */
bool ps4_present_ready(void);
bool ps4_present_init(const NV2AVkDevice *dev);
/* Draws one frame: the display image (between nv2a_get/release_framebuffer_surface) scaled to
 * the screen, then the HUD's ImGui frame; returns once the GPU is done with the display image. */
void ps4_present_frame(bool have_display);
void ps4_present_shutdown(void);
/* frames presented so far, and those that had the emulated display in them */
void ps4_present_stats(uint64_t *frames, uint64_t *display_frames);

/* ps4-present.cc: an RGBA picture as an ImGui texture (an ImTextureID; 0 when it can't be made) */
unsigned long long ps4_present_texture(const unsigned char *rgba, int w, int h);

/* ps4-pad.c: the DualShock 4 as an SDL virtual gamepad (after SDL's gamepad subsystem) */
void ps4_pad_init(void);
/* its SDL joystick id (0 if it couldn't be set up) */
SDL_JoystickID ps4_pad_joystick_id(void);
/* reads, failures, reopens and the last buttons, for the monitor */
void ps4_pad_stats(char *out, size_t size);
/* the system holds the pad's input (its reads are marked intercepted) */
bool ps4_pad_intercepted(void);

/* xemu-ps4.c: the busiest threads over the last 5 s ("name N%, ..."), for the overlay */
extern char ps4_perf_threads[256];
/* xemu-ps4.c: how busy the GPU was over the last 5 s, in percent (-1: not known yet) */
extern int ps4_perf_gpu;

/* xemu-ps4.c: why the Xbox can't start (a BIOS mismatch, ...), NULL if nothing is known wrong */
extern const char *ps4_setup_problem;

/* ps4-pad.c: the quick menu's buttons (ORBIS_PAD_BUTTON_*) pressed since the last call; while
 * the menu is open the Xbox controller sees nothing pressed */
uint32_t ps4_pad_menu_pressed(void);
/* ps4-hud.cc: the quick menu is up (L3+R3 toggles it, ps4-pad.c) */
extern bool ps4_menu_open;
/* ps4-hud.cc: opens the menu on its game list (no disc at start) */
void ps4_hud_open_games(void);
void ps4_hud_open_settings(void);
void ps4_hud_open_store(void);
void ps4_hud_open_about(void);

/* xemu-ps4.c: persist and validate BIOS/HDD selections from the PS4 menu */
bool ps4_configure_bios_file(bool bootrom, const char *path);
bool ps4_configure_hdd_file(const char *path);

/* xemu-ps4.c: the menu's actions, called with the main loop lock */
bool ps4_load_disc(const char *path);
void ps4_eject_disc(void);
void ps4_request_reset(void);
void ps4_request_quit(void);
/* ps4-live.c: the live console (TCP), and the monitor's last line it reports */
void ps4_live_start(int port);
extern char ps4_live_last_monitor[1024];
/* xemu-ps4.c: an 8 s CPU profile of the emulation threads now (profiles/profile_N.txt) */
bool ps4_profile_now(const char *reason);

/* ps4-hud.cc: notifications, status and menus (ImGui), called with the main loop lock */
void ps4_hud_process_sdl_event(const SDL_Event *event);
void ps4_hud_update(void);
/* between ImGui::NewFrame and ImGui::Render (presenter) */
void ps4_hud_draw(void);

/* ps4-launcher.cc: the game library at start and from the quick menu (covers from the games'
 * own title images or /data/xemu/covers) */
extern bool ps4_launcher_active;
void ps4_launcher_open(void);
/* between ImGui::NewFrame and ImGui::Render; true while it covers the screen */
bool ps4_launcher_draw(void);
/* under the main loop lock: the game picked, if any (ps4_hud_update starts it) */
const char *ps4_launcher_take_pick(void);

/* xemu-ps4.c: start or switch to a game (under the main loop lock): the disc in, and the machine
 * started (from -S) or reset; pause/resume around the library */
bool ps4_launch_game(const char *path);
/* ps4-launcher.cc: an ISO's default.xbe title ID (0 if it has none) */
uint32_t ps4_iso_title_id(const char *path);
void ps4_pause_emulation(bool pause);
extern bool ps4_emulation_started;

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
struct ImFont;
extern ImFont *ps4_font_title, *ps4_font_small;
#endif

#endif
