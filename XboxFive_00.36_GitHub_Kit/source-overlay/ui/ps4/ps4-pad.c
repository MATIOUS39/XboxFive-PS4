/*
 * xemu-ps4: the DualShock 4 as an SDL gamepad. SDL has no PS4 joystick driver; its virtual
 * gamepad stands in, fed from ScePad each time SDL updates its joysticks, so xemu-input.c binds,
 * maps and rumbles it like any desktop gamepad (auto-bound to the first free Xbox port).
 *
 *   Cross/Circle/Square/Triangle   A/B/X/Y
 *   L1/R1                          white/black (SDL's shoulders, as xemu maps them)
 *   L2/R2                          left/right trigger (analog)
 *   Options                        Start
 *   touchpad click                 Back
 *   L3+R3 together                 the quick menu (ps4-hud.cc), not passed to the Xbox
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#include "qemu/osdep.h"
#include "ps4-frontend.h"

#include <SDL3/SDL.h>
#include <orbis/Pad.h>
#include <orbis/UserService.h>

void ps4_boot_trace(const char *line); /* port/ps4_crashlog.cpp */

typedef struct PS4Pad {
    int user;
    int handle;
    SDL_JoystickID id;
    SDL_Joystick *joystick;
    /* reads since start: for the monitor (v00.12: SDL stopped seeing the pad change) */
    unsigned reads, failures, disconnected, reopens;
    int last_error;
    uint32_t last_buttons;
    unsigned failures_in_a_row;
    /* the quick menu: the previous read's buttons, presses for the menu, and buttons held when it
     * closed (kept from the Xbox until released) */
    uint32_t prev_buttons;
    uint32_t menu_pressed;
    uint32_t held_from_menu;
} PS4Pad;

static PS4Pad pad = { .user = -1, .handle = -1 };

static const struct {
    uint32_t ps4;
    SDL_GamepadButton sdl;
} button_map[] = {
    { ORBIS_PAD_BUTTON_CROSS, SDL_GAMEPAD_BUTTON_SOUTH },
    { ORBIS_PAD_BUTTON_CIRCLE, SDL_GAMEPAD_BUTTON_EAST },
    { ORBIS_PAD_BUTTON_SQUARE, SDL_GAMEPAD_BUTTON_WEST },
    { ORBIS_PAD_BUTTON_TRIANGLE, SDL_GAMEPAD_BUTTON_NORTH },
    { ORBIS_PAD_BUTTON_TOUCH_PAD, SDL_GAMEPAD_BUTTON_BACK },
    { ORBIS_PAD_BUTTON_OPTIONS, SDL_GAMEPAD_BUTTON_START },
    { ORBIS_PAD_BUTTON_L3, SDL_GAMEPAD_BUTTON_LEFT_STICK },
    { ORBIS_PAD_BUTTON_R3, SDL_GAMEPAD_BUTTON_RIGHT_STICK },
    { ORBIS_PAD_BUTTON_L1, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER },
    { ORBIS_PAD_BUTTON_R1, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER },
    { ORBIS_PAD_BUTTON_UP, SDL_GAMEPAD_BUTTON_DPAD_UP },
    { ORBIS_PAD_BUTTON_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN },
    { ORBIS_PAD_BUTTON_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT },
    { ORBIS_PAD_BUTTON_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT },
};

/* The pad's reads are marked "intercepted" (bit 31) while the system has the input */
#define PS4_PAD_INTERCEPTED 0x80000000u

uint32_t ps4_pad_menu_pressed(void)
{
    const uint32_t b = pad.menu_pressed;
    pad.menu_pressed = 0;
    return b;
}

/* 0..255, centre 128 -> SDL's -32768..32767 */
static Sint16 stick_axis(uint8_t v)
{
    int a = ((int)v - 128) * 256;
    return (Sint16)MAX(-32768, MIN(32767, a));
}

/* 0..255 -> SDL's trigger range 0..32767 */
static Sint16 trigger_axis(uint8_t v)
{
    return (Sint16)(v * 32767 / 255);
}

static void SDLCALL pad_update(void *userdata)
{
    OrbisPadData data;
    memset(&data, 0, sizeof(data));
    if (pad.joystick == NULL) {
        return;
    }
    int r = scePadReadState(pad.handle, &data);
    if (r != 0) {
        pad.failures++;
        pad.last_error = r;
        /* a handle gone bad (the pad reconnected, ...): open it again after a second */
        if (++pad.failures_in_a_row >= 60) {
            scePadClose(pad.handle);
            pad.handle = scePadOpen(pad.user, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
            if (pad.handle < 0) {
                pad.handle = scePadGetHandle(pad.user, ORBIS_PAD_PORT_TYPE_STANDARD, 0);
            }
            pad.reopens++;
            pad.failures_in_a_row = 0;
        }
        return;
    }
    pad.failures_in_a_row = 0;
    pad.reads++;
    pad.last_buttons = data.buttons;
    if (!data.connected) {
        pad.disconnected++;
        data.buttons = 0;
        data.leftStick.x = data.leftStick.y = 128;
        data.rightStick.x = data.rightStick.y = 128;
        data.analogButtons.l2 = data.analogButtons.r2 = 0;
    }
    /* L3+R3: the quick menu; its presses don't reach the Xbox */
    {
        uint32_t buttons = data.buttons & ~PS4_PAD_INTERCEPTED;
        const uint32_t combo = ORBIS_PAD_BUTTON_L3 | ORBIS_PAD_BUTTON_R3;
        const bool menus = ps4_menu_open || ps4_launcher_active;
        if (menus) {
            /* in the menus the left stick steps like the d-pad */
            buttons |= data.leftStick.x < 48 ? ORBIS_PAD_BUTTON_LEFT : 0;
            buttons |= data.leftStick.x > 208 ? ORBIS_PAD_BUTTON_RIGHT : 0;
            buttons |= data.leftStick.y < 48 ? ORBIS_PAD_BUTTON_UP : 0;
            buttons |= data.leftStick.y > 208 ? ORBIS_PAD_BUTTON_DOWN : 0;
        }
        const bool was_open = ps4_menu_open || ps4_launcher_active;
        if ((buttons & combo) == combo && (pad.prev_buttons & combo) != combo) {
            ps4_menu_open = !ps4_menu_open;
            pad.menu_pressed = 0;
        } else if (menus) {
            pad.menu_pressed |= buttons & ~pad.prev_buttons;
        }
        pad.prev_buttons = buttons;
        if (was_open || ps4_menu_open || ps4_launcher_active) {
            pad.held_from_menu = buttons;
        }
        pad.held_from_menu &= buttons;
        if (ps4_menu_open || ps4_launcher_active || (buttons & combo) == combo) {
            data.buttons = 0;
            data.leftStick.x = data.leftStick.y = 128;
            data.rightStick.x = data.rightStick.y = 128;
            data.analogButtons.l2 = data.analogButtons.r2 = 0;
        } else {
            data.buttons &= ~pad.held_from_menu;
        }
    }
    for (size_t i = 0; i < ARRAY_SIZE(button_map); i++) {
        SDL_SetJoystickVirtualButton(pad.joystick, button_map[i].sdl,
                                     (data.buttons & button_map[i].ps4) != 0);
    }
    SDL_SetJoystickVirtualAxis(pad.joystick, SDL_GAMEPAD_AXIS_LEFTX, stick_axis(data.leftStick.x));
    SDL_SetJoystickVirtualAxis(pad.joystick, SDL_GAMEPAD_AXIS_LEFTY, stick_axis(data.leftStick.y));
    SDL_SetJoystickVirtualAxis(pad.joystick, SDL_GAMEPAD_AXIS_RIGHTX, stick_axis(data.rightStick.x));
    SDL_SetJoystickVirtualAxis(pad.joystick, SDL_GAMEPAD_AXIS_RIGHTY, stick_axis(data.rightStick.y));
    SDL_SetJoystickVirtualAxis(pad.joystick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER,
                               trigger_axis(data.analogButtons.l2));
    SDL_SetJoystickVirtualAxis(pad.joystick, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER,
                               trigger_axis(data.analogButtons.r2));
}

static bool SDLCALL pad_rumble(void *userdata, Uint16 low, Uint16 high)
{
    OrbisPadVibeParam param = { .lgMotor = low >> 8, .smMotor = high >> 8 };
    return scePadSetVibration(pad.handle, &param) == 0;
}

void ps4_pad_init(void)
{
    char line[128];
    sceUserServiceInitialize(NULL);
    scePadInit();
    int user = -1;
    if (sceUserServiceGetInitialUser(&user) != 0 || user < 0) {
        ps4_boot_trace("pad: no initial user");
        return;
    }
    pad.user = user;
    pad.handle = scePadOpen(user, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
    if (pad.handle < 0) {
        snprintf(line, sizeof(line), "pad: scePadOpen(user %x) failed (%x)", user,
                 (unsigned)pad.handle);
        ps4_boot_trace(line);
        return;
    }

    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.vendor_id = 0x054c;    /* Sony */
    desc.product_id = 0x09cc;   /* DualShock 4 (v2) */
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1;
    /* every button and axis the pad has, in SDL's gamepad order: index == SDL_GamepadButton */
    desc.button_mask = (1u << (SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1)) - 1;
    desc.axis_mask = (1u << SDL_GAMEPAD_AXIS_COUNT) - 1;
    desc.name = "DualShock 4";
    desc.Update = pad_update;
    desc.Rumble = pad_rumble;

    pad.id = SDL_AttachVirtualJoystick(&desc);
    if (pad.id == 0) {
        snprintf(line, sizeof(line), "pad: SDL_AttachVirtualJoystick: %s", SDL_GetError());
        ps4_boot_trace(line);
        return;
    }
    /* the gamepad layer opens it for xemu-input; this keeps the virtual device's state */
    pad.joystick = SDL_OpenJoystick(pad.id);
    snprintf(line, sizeof(line),
             "pad: DualShock 4 of user %x (handle %d) as SDL joystick %u, gamepad: %s",
             user, pad.handle, (unsigned)pad.id, SDL_IsGamepad(pad.id) ? "yes" : "NO");
    ps4_boot_trace(line);
}

SDL_JoystickID ps4_pad_joystick_id(void)
{
    return pad.id;
}

/* sceSystemServiceGetStatus's result (Sony's SceSystemServiceStatus; OpenOrbis declares the
 * function without it) */
typedef struct PS4SystemStatus {
    int32_t event_count;
    bool system_ui_overlaid;
    bool in_background;
    bool cpu_mode7_normal;
    bool live_streaming;
    bool out_of_vr_area;
    uint8_t reserved[125];
} PS4SystemStatus;
int sceSystemServiceGetStatus(PS4SystemStatus *status);

/* (PS4_PAD_INTERCEPTED, above: the system has the input - its UI is over the app, the app is in
 * the background, ... - and reports no buttons to us) */

bool ps4_pad_intercepted(void)
{
    return (pad.last_buttons & PS4_PAD_INTERCEPTED) != 0;
}

void ps4_pad_stats(char *out, size_t size)
{
    PS4SystemStatus status;
    memset(&status, 0, sizeof(status));
    int r = sceSystemServiceGetStatus(&status);
    snprintf(out, size, "pad: %u reads, %u failed (last %x), %u disconnected, %u reopens, "
             "buttons %x%s | system: %s%s%s (%x, %d events)", pad.reads, pad.failures,
             (unsigned)pad.last_error, pad.disconnected, pad.reopens, pad.last_buttons,
             ps4_pad_intercepted() ? " INTERCEPTED" : "",
             status.system_ui_overlaid ? "UI overlaid " : "",
             status.in_background ? "in background " : "",
             !status.system_ui_overlaid && !status.in_background ? "foreground" : "",
             (unsigned)r, status.event_count);
}
