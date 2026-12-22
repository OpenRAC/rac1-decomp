/*
 * The controller. UpdatePad reads it once a frame into g_controller_state (PadState, include/structs/pad.h): the
 * buttons with what was pressed and let go since the last frame, and the sticks from -1 to 1. Only the first port
 * is read. The motors stay off.
 *
 * pad.cpp in the original source; text 0x217F68-0x218928. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/pad.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "game/math/fastfunc.h"
#include "core/mc/memory_card.h"
#include "core/input/vib_profile.h"

extern char g_controller_state[];

void ClearPadInput(PadState *p);

#define PAD_STATE_STABLE 1 /* what sce_pad2_get_state returns when the controller can be read */
#define PROFILE_ALL_BUTTONS 0xFFFFFFFF /* all buttons tell how hard they are pressed */

/* PadState.profile_state */
enum PadProfileState { PROFILE_ASK = 0, PROFILE_OK = 1, PROFILE_BAD = 2 };

/* Reads a controller. The first time it is there its profile comes first: which buttons tell how hard they are
   pressed, and which motors it has. The motors are never used: their levels are only set to 0.
   KEPT: two loops for each profile. */
void poll_pad_device_state(void *controller) {
    PadState *pad = controller;
    unsigned char data[64];
    int size, i, state;

    pad->held = 0;
    pad->prev_held = pad->last_held;
    pad->prev_raw_held = pad->raw_held;
    pad->raw_held = 0;
    pad->device_state = sce_pad2_get_state(pad->socket);
    if (pad->device_state == PAD_STATE_STABLE) {
        switch (state = pad->profile_state) {
            case PROFILE_ASK:
                size = sce_pad2_get_button_profile(pad->socket, data);
                if (*(unsigned int *)data == PROFILE_ALL_BUTTONS) {
                    pad->model = PAD_DUALSHOCK2;
                } else {
                    pad->model = 0;
                }
                if (size <= 4) {
                    for (i = 0; i < size; i++) {
                        pad->profile[i] = data[i];
                    }
                    pad->profile_state = PROFILE_OK;
                } else {
                    size = 0;
                    pad->profile_state = PROFILE_BAD;
                }
                for (i = size; i < 4; i++) {
                    pad->profile[i] = data[i];
                }
                size = sce_vib_get_profile(pad->socket, data);
                if (size <= 4) {
                    for (i = 0; i < size; i++) {
                        pad->act[i] = data[i];
                    }
                } else {
                    size = 0;
                }
                for (i = size; i < 4; i++) {
                    pad->act[i] = data[i];
                }
                ClearPadInput(pad);
                pad->ignore_polls = 2;
                break;
            case PROFILE_OK:
                size = scePad2Read(pad->socket, data);
                process_pad_input(pad, data, size);
                if (pad->ignore_polls != 0) {
                    pad->ignore_polls--;
                }
                break;
            case PROFILE_BAD:
                ClearPadInput(pad);
                pad->ignore_polls = state;
                break;
        }
    } else {
        ClearPadInput(pad);
        pad->profile_state = PROFILE_ASK;
    }
    pad->small_motor = 0;
    pad->large_motor = 0;
}

/* the next function starts at a multiple of 8 */
__asm__(".section .text\n\tnop\n");

/* Nothing is pressed. KEPT: the order. */
void ClearPadInput(PadState *pad) {
    int i;

    pad->raw_held = 0;
    pad->held = 0;
    pad->pressed = 0;
    pad->released = 0;
    pad->no_buttons = 1;
    pad->raw_pressed = 0;
    pad->raw_released = 0;
    pad->held_unmasked = 0;
    pad->pressed_unmasked = 0;
    pad->released_unmasked = 0;
    pad->no_direction = 1;
    pad->stick_moved = 0;
    for (i = 0; i < 16; i++) {
        pad->analog[i] = 0.0f;
        pad->analog_prev[i] = 0.0f;
    }
}

/* gCheats. KEPT: a struct, for how it is read. */
struct PadOptions {
    s32 other_cheats;
    u8 mirror; /* CHEAT_MIRRORED_LEVELS */
    u8 pad5[7];
};
extern struct PadOptions gCheats MACRO_ADDR;
extern PadState g_controller_state_r __asm__("D_0013CA40");

void func_002181F0_r(PadState *p, u8 *buf, s32 len) __asm__("func_002181F0");

#define STICK_MIDDLE 127
#define STICK_DEAD_ZONE 48
#define STICK_FULL (76 + STICK_DEAD_ZONE)

/* PadState.mode: what does not count in the next poll. */
enum PadMode {
    PAD_MODE_NO_MOVES = 1, /* not up and down, Triangle, Circle, and not the right stick */
    PAD_MODE_MENU_ONLY = 2 /* only Start and Select */
};

/* Reads what a controller sent. The left stick counts as the four directions too. With mirrored levels left and right
   change places, but not in the values for the menus (..._unmasked). It also finds quick moves of the left stick
   (PAD_STICK_FLICK): pushed within 4 frames, or turned by 55 degrees within 5; and it repeats a button that is held,
   for pads with rep_rate.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/input/pad/process_pad_input.c, process_pad_input.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/input/pad/process_pad_input.c, process_pad_input. */
void func_002181F0_r(PadState *pad, u8 *data, s32 size) {
    float stick[2];
    s32 i, j, k;
    s32 held;
    float push, angle;

    pad->raw_held = pad->held = ((data[0] << 8) | data[1]) ^ 0xFFFF;
    for (i = 15; i >= 0; i--) {
        pad->analog[i] = 0;
    }
    if (size >= 6) {
        for (i = 0; i < 4; i++) {
            s32 distance = data[i + 2] - STICK_MIDDLE;
            if (distance < 0)
                distance = -distance;
            if (distance >= STICK_DEAD_ZONE) {
                float value = IntToFloat(distance - STICK_DEAD_ZONE) / IntToFloat(STICK_FULL - STICK_DEAD_ZONE);
                pad->analog[i] = value;
                if (value > 1.0f) {
                    pad->analog[i] = 1.0f;
                }
                if (data[i + 2] < STICK_MIDDLE) {
                    pad->analog[i] = -pad->analog[i];
                }
            }
        }
    }
    if (size >= 18) {
        for (i = 4; i < 16; i++) {
            pad->analog[i] = IntToFloat(data[i + 2]) * (1.0f / 255.0f);
        }
    }
    if (gCheats.mirror) {
        pad->analog[LEFT_X] = -pad->analog[LEFT_X];
        pad->analog[RIGHT_X] = -pad->analog[RIGHT_X];
        if (pad->held & PAD_LEFT) {
            pad->held = (pad->held & ~PAD_LEFT) | PAD_RIGHT;
        } else if (pad->held & PAD_RIGHT) {
            pad->held = (pad->held & ~PAD_RIGHT) | PAD_LEFT;
        }
        pad->raw_held = pad->held;
    }
    {
        float *to = pad->analog_prev, *from = pad->analog;
        for (i = 15; i >= 0; i--) {
            *to++ = *from++;
        }
    }
    if (pad->analog[LEFT_X] != 0.0f || pad->analog[LEFT_Y] != 0.0f) {
        pad->stick_moved = 1;
    } else {
        pad->stick_moved = 0;
    }
    if (pad->analog[LEFT_X] < 0.0f)
        pad->held |= PAD_LEFT;
    if (pad->analog[LEFT_X] > 0.0f)
        pad->held |= PAD_RIGHT;
    if (pad->analog[LEFT_Y] < 0.0f)
        pad->held |= PAD_UP;
    if (pad->analog[LEFT_Y] > 0.0f)
        pad->held |= PAD_DOWN;
    if (g_controller_state_r.ignore_polls != 0) {
        pad->pressed = 0;
        pad->released = 0;
    } else {
        pad->pressed = ~pad->prev_held & pad->held;
        pad->released = ~pad->held & pad->prev_held;
    }
    pad->no_buttons = pad->held == 0;
    pad->no_direction = (pad->held & PAD_DIRECTIONS) == 0;
    pad->raw_pressed = ~pad->prev_held & pad->raw_held;
    pad->raw_released = ~pad->held & pad->prev_raw_held;
    pad->pressed_unmasked = pad->pressed;
    pad->released_unmasked = pad->released;
    pad->held_unmasked = pad->held;
    pad->last_held = pad->held;
    if (gCheats.mirror) {
        pad->analog_prev[LEFT_X] = -pad->analog_prev[LEFT_X];
        pad->analog_prev[RIGHT_X] = -pad->analog_prev[RIGHT_X];
        if (((s32)pad->held_unmasked) & PAD_LEFT) {
            pad->held_unmasked = (((s32)pad->held_unmasked) & ~PAD_LEFT) | PAD_RIGHT;
        } else if (((s32)pad->held_unmasked) & PAD_RIGHT) {
            pad->held_unmasked = (((s32)pad->held_unmasked) & ~PAD_RIGHT) | PAD_LEFT;
        }
        if (((s32)pad->pressed_unmasked) & PAD_LEFT) {
            pad->pressed_unmasked = (((s32)pad->pressed_unmasked) & ~PAD_LEFT) | PAD_RIGHT;
        } else if (((s32)pad->pressed_unmasked) & PAD_RIGHT) {
            pad->pressed_unmasked = (((s32)pad->pressed_unmasked) & ~PAD_RIGHT) | PAD_LEFT;
        }
        if (((s32)pad->released_unmasked) & PAD_LEFT) {
            pad->released_unmasked = (((s32)pad->released_unmasked) & ~PAD_LEFT) | PAD_RIGHT;
        } else if (((s32)pad->released_unmasked) & PAD_RIGHT) {
            pad->released_unmasked = (((s32)pad->released_unmasked) & ~PAD_RIGHT) | PAD_LEFT;
        }
    }
    if (pad->mode == PAD_MODE_NO_MOVES) {
        pad->held &= ~(PAD_UP | PAD_DOWN | PAD_TRIANGLE | PAD_CIRCLE);
        pad->pressed &= ~(PAD_UP | PAD_DOWN | PAD_TRIANGLE | PAD_CIRCLE);
        pad->released &= ~(PAD_UP | PAD_DOWN | PAD_TRIANGLE | PAD_CIRCLE);
        pad->analog[RIGHT_X] = 0.0f;
        pad->analog[RIGHT_Y] = 0.0f;
        pad->mode = 0;
    }
    if (pad->mode == PAD_MODE_MENU_ONLY) {
        pad->held &= (PAD_START | PAD_SELECT);
        pad->pressed &= (PAD_START | PAD_SELECT);
        pad->released &= (PAD_START | PAD_SELECT);
        pad->raw_held &= (PAD_START | PAD_SELECT);
        pad->no_direction = 1;
        pad->analog[LEFT_X] = 0.0f;
        pad->analog[LEFT_Y] = 0.0f;
        pad->mode = 0;
    }
    stick[0] = pad->analog[LEFT_X];
    stick[1] = pad->analog[LEFT_Y];
    push = vector_length_xy(stick);
    angle = fast_arc_tan(stick[0], stick[1]);
    pad->hist_mag[pad->hist_idx] = push;
    pad->hist_ang[pad->hist_idx] = angle;
    if (push > 0.9f) {
        for (j = 1; j < scale_game_frame_count(4); j++) {
            float old_push = pad->hist_mag[(pad->hist_idx - j + PAD_HISTORY) % PAD_HISTORY];
            if (old_push > 0.9f)
                break;
            if (old_push < 0.25f) {
                pad->pressed |= PAD_STICK_FLICK;
                break;
            }
        }
        if (!(pad->pressed & PAD_STICK_FLICK)) {
            for (k = 1; k < scale_game_frame_count(5); k++) {
                if (FastDiffRots(pad->hist_ang[(pad->hist_idx - k + PAD_HISTORY) % PAD_HISTORY], angle) > DEG(55)) {
                    pad->pressed |= PAD_STICK_FLICK;
                    break;
                }
            }
        }
    }
    pad->hist_btn[pad->hist_idx] = pad->pressed;
    pad->hist_idx = (pad->hist_idx + 1) % PAD_HISTORY;
    if (++pad->hist_count > PAD_HISTORY) {
        pad->hist_count = PAD_HISTORY;
    }
    if (pad->rep_rate) {
        held = pad->held;
        if (held != 0 && held == pad->prev_held) {
            u8 left = --pad->rep_timer;
            if (0 == left || left == 255) {
                pad->rep_timer = pad->rep_rate;
                pad->pressed = held;
            }
        } else {
            pad->rep_timer = pad->rep_delay;
        }
    }
}

extern void poll_pad_device_state(void *);

/* Reads the controller. */
void UpdatePad(void) {
    poll_pad_device_state(g_controller_state);
}
