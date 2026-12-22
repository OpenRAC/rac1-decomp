#ifndef PAD_H
#define PAD_H

/*
 * The controller state. One definition for every source file, in place of
 * the private copies candidates carried to land without clashing with
 * their files.
 *
 * Adapted from Lombyte's project (GPL-3.0), the US decompilation:
 * include/rnc/input/pad_state.h at 42adb529, refreshed from the NTSC decomp
 * (the same project, GPL-3.0) at 4e1f255e. Function and data names in
 * the comments are Lombyte's, from the US build. See THIRD_PARTY_NOTICES.md.
 */

#include "common.h"

/*
 * Controller state D_0013CA40 (US D_0013C940), polled each frame by poll_pad_device_state
 * (state machine on profile_state) and filled by process_pad_input;
 * socket set up by init_pads.
 *
 * Button masks: process_pad_input ORs left-stick directions into `held`
 * (0x8000/0x2000 x, 0x1000/0x4000 y) and swaps 0x8000/0x2000 when the
 * mirror flag gCheatMirroredLevels is set. The *_unmasked copies are taken before the
 * `mode` 1/2 masks and have that swap undone; menus read them.
 */
/* Button bits of held / pressed (DualShock order). */
#define PAD_L2 0x0001
#define PAD_R2 0x0002
#define PAD_L1 0x0004
#define PAD_R1 0x0008
#define PAD_TRIANGLE 0x0010
#define PAD_CIRCLE 0x0020
#define PAD_CROSS 0x0040
#define PAD_SQUARE 0x0080
#define PAD_SELECT 0x0100
#define PAD_L3 0x0200
#define PAD_R3 0x0400
#define PAD_START 0x0800
#define PAD_UP 0x1000
#define PAD_RIGHT 0x2000
#define PAD_DOWN 0x4000
#define PAD_LEFT 0x8000
#define PAD_STICK_FLICK 0x10000 /* pressed only: the left stick was pushed or turned fast */
#define PAD_DIRECTIONS (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)
/* Any direction, or a flick of the stick */
#define PAD_MOVE (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT | PAD_STICK_FLICK)

/* PadState.model */
#define PAD_DUALSHOCK2 121
/* PadState.analog: how hard the button is pressed */
#define PAD_PRESSURE_CROSS 10
#define PAD_PRESSURE_SQUARE 11

/* PadState.analog: the sticks, -1 to 1. After them how hard each button is pressed, 0 to 1. */
enum PadAxis { RIGHT_X = 0, RIGHT_Y = 1, LEFT_X = 2, LEFT_Y = 3 };

#define PAD_HISTORY 30 /* PadState.hist_... */

struct PadState {
    u8 pad_0[256] __attribute__((aligned(16)));
    f32 analog[16];                     /* 0x100: [0..3] stick axes (-1..1), [4..15] pressure (0..1) */
    f32 analog_unmasked[16];                /* 0x140: analog as the player moved the sticks,
                                           without the swap of mirrored levels and the masks of `mode` */
    u8 profile[4];                      /* 0x180: button profile block (sce_pad2_get_button_profile) */
    u8 act[4];                          /* 0x184: actuator block (sce_vib_get_profile) */
    /* 0x188, 0x189: vibration levels, cleared by every poll. Going Commando's poll sends them with sceVibSetActParam
       (small motor on or off, large motor 0..255); this game never sends them: sceVibSetActParam was dead-stripped
       (src/core/input/vib_profile.c). */
    u8 small_motor; /* 0x188 */
    u8 large_motor; /* 0x189: copied by metal_detector_update on spawn */
    u8 pad_18A[2];
    s16 ignore_polls; /* 0x18C: polls in which pressed and released stay 0 */
    s16 hist_idx; /* 0x18E: next slot of the 30-poll history; cleared with hist_count by reset_pad_history */
    s32 hist_count; /* 0x190: history entries filled, up to 30 */
    s32 socket; /* 0x194: scePad2CreateSocket(&param, &D_0013C940) result, init_pads */
    s32 profile_state; /* 0x198: 0 query profile, 1 read pad, 2 profile too long */
    s32 device_state; /* 0x19C: scePad2GetState result */
    s32 held; /* 0x1A0: buttons down, plus stick directions */
    s32 pressed; /* 0x1A4: newly down this frame (~prev_held & held), or repeated (rep_rate); PAD_STICK_FLICK */
    s32 released; /* 0x1A8: ~held & prev_held */
    s32 prev_held; /* 0x1AC */
    s32 raw_held; /* 0x1B0: buttons only, no stick directions */
    s32 raw_pressed; /* 0x1B4: ~prev_held & raw_held; saving_data_menu pad_buttons source */
    s32 raw_released; /* 0x1B8: ~held & prev_raw_held; weapon swap tests 0x10 */
    s32 prev_raw_held; /* 0x1BC: raw_held of the previous poll */
    u32 held_unmasked; /* 0x1C0 */
    u32 pressed_unmasked; /* 0x1C4: before the flick and the repeats are added; for the menus */
    u32 released_unmasked; /* 0x1C8 */
    s32 mode; /* 0x1CC: 1 masks off 0x5030 and the right stick, 2 keeps only 0x900 and no left stick; reset to 0 */
    s32 no_buttons; /* 0x1D0: held == 0 */
    s32 no_direction; /* 0x1D4: (held & 0xF000) == 0 */
    s32 stick_moved; /* 0x1D8: analog[2] or analog[3] nonzero */
    s32 model; /* 0x1DC: PAD_DUALSHOCK2 when all buttons tell how hard they are pressed, else 0 */
    s32 hist_btn[PAD_HISTORY]; /* 0x1E0: pressed, per poll, for the stick flick detector */
    f32 hist_ang[PAD_HISTORY]; /* 0x258: stick angle, per poll */
    f32 hist_mag[PAD_HISTORY]; /* 0x2D0: stick magnitude, per poll */
    s32 last_held; /* 0x348: held before the masks of `mode`; prev_held of the next poll */
    u8 pad_34C;
    u8 rep_delay; /* 0x34D: key repeat: polls before the first repeat */
    u8 rep_rate; /* 0x34E: polls between repeats; 0: a held button does not repeat */
    u8 rep_timer; /* 0x34F */
};

typedef struct PadState PadState;

/*
 * The two button pairs as doublewords: retail reads held/pressed (0x1A0) and
 * held_unmasked/pressed_unmasked (0x1C0) with a single ld in
 * update_debug_camera and trespasser_pad_update, and the pair comes out as one
 * long. Only a union member of a struct the pad is cast to gives GCC 2.95
 * that load with retail's schedule (a cast of the field's address does not),
 * so those two readers cast the pad to this view.
 */
typedef struct {
    u8 pad_0[416];
    union {
        s64 l;
        s32 i;
        struct {
            s32 lo;
            s32 hi;
        } w;
    } held_pressed; /* 0x1A0: held (lo), pressed (hi) */
    u8 pad_1A8[24];
    union {
        s64 l;
        s32 i;
        struct {
            s32 lo;
            s32 hi;
        } w;
    } unmasked; /* 0x1C0: held_unmasked (lo), pressed_unmasked (hi) */
} PadDwords;

#endif /* PAD_H */
