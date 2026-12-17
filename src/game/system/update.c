#include "common.h"
#include "callees.h"
#include "structs/vector.h"
#include "enums/cheat.h"
#include "structs/records.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "data/executable.h"
#include "game/moby/mobyutil.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/music.h"

/*
 * update.cpp in the original source; text 0x238D88-0x239628.
 * Name and boundary from the NTSC split of this game, mapped to PAL by matching function
 * sizes -- see docs/history/decomp-progress.md. Compiled as C for now.
 */

extern char camera_position[];

extern void truncate_float_to_s32(float);

/* Empty debug profiler hook. */
void noop_graphics_callback(void) {
}

typedef struct {
    char unk_000[400];
    float scale[2];
} ViewCtx;
typedef struct {
    int unk_00;
    int unk_04;
    int half_w;
    int half_h;
} ScreenExt;
extern ViewCtx view_context;
extern ScreenExt g_screen_extent;

/* Turns two corners of a box in the level into a place (x, y) and a size (w, h) on the screen, in whole pixels. */
void project_graphics_bounds(Vec4 *a, Vec4 *b, int *w, int *h, int *x, int *y) {
    Vec4 p;
    Vec4 o;
    Vec4 *q;
    float sx;
    float sy;
    char *cam;

    q = &o;
    p.q = a->q;
    q->q = b->q;
    cam = camera_position;
    FastVecSub(&p, &p, cam);
    FastVecSub(q, q, cam);
    /* FAKEMATCH: adds 0, also below; it keeps the address in another register. */
    cam = cam + (*(unsigned char *)x >> 8);
    FastVecScale(&p, &p, 1024.0f);
    FastVecScale(q, q, 1024.0f);
    q->f[3] = 1.0f;
    p.f[3] = 1.0f;
    transform_vector(&p, &p, cam - 0x40); /* KEPT: screen_matrix of gCamera, through its pos */
    transform_vector(q, q, cam - 0x40); /* KEPT: the same */
    p.f[0] *= 1.0f / p.f[3];
    p.f[1] *= 1.0f / p.f[3];
    q->f[0] *= 1.0f / q->f[3];
    q->f[1] *= 1.0f / q->f[3];
    sx = view_context.scale[0];
    sy = view_context.scale[1];
    p.f[0] *= sx;
    p.f[1] *= sy;
    q->f[0] *= sx;
    q->f[1] *= sy;
    q = (Vec4 *)((char *)&o + (*(unsigned char *)x >> 8));
    *x = ((int (*)(float))truncate_float_to_s32)(p.f[0] * 0.25f + (float)g_screen_extent.half_w);
    *y = ((int (*)(float))truncate_float_to_s32)(p.f[1] * 0.25f + (float)g_screen_extent.half_h);
    *w = ((int (*)(float))truncate_float_to_s32)((o.f[0] - p.f[0]) * 0.25f);
    *h = ((int (*)(float))truncate_float_to_s32)((q->f[1] - p.f[1]) * 0.25f);
}

/* The same in parts of a pixel. */
void project_graphics_bounds_float(Vec4 *a, Vec4 *b, float *w, float *h, float *x, float *y) {
    Vec4 p;
    Vec4 o;
    Vec4 *q;
    float sx;
    float sy;
    char *cam;

    q = &o;
    p.q = a->q;
    q->q = b->q;
    cam = camera_position;
    FastVecSub(&p, &p, cam);
    FastVecSub(q, q, cam);
    /* FAKEMATCH: adds 0, also below; it keeps the address in another register. */
    cam = cam + (*(unsigned char *)x >> 8);
    FastVecScale(&p, &p, 1024.0f);
    FastVecScale(q, q, 1024.0f);
    q->f[3] = 1.0f;
    p.f[3] = 1.0f;
    transform_vector(&p, &p, cam - 0x40); /* KEPT: screen_matrix of gCamera, through its pos */
    transform_vector(q, q, cam - 0x40); /* KEPT: the same */
    p.f[0] *= 1.0f / p.f[3];
    p.f[1] *= 1.0f / p.f[3];
    q->f[0] *= 1.0f / q->f[3];
    q->f[1] *= 1.0f / q->f[3];
    sx = view_context.scale[0];
    sy = view_context.scale[1];
    p.f[0] *= sx;
    p.f[1] *= sy;
    q->f[0] *= sx;
    q = (Vec4 *)((char *)&o + (*(unsigned char *)x >> 8));
    q->f[1] *= sy;
    *x = p.f[0] * 0.25f + (float)g_screen_extent.half_w;
    *y = p.f[1] * 0.25f + (float)g_screen_extent.half_h;
    *w = (o.f[0] - p.f[0]) * 0.25f;
    q = (Vec4 *)((char *)q + (*(unsigned char *)x >> 8));
    *h = (q->f[1] - p.f[1]) * 0.25f;
}

LINKER_REMNANT("asm/remnants/text", func_00239180);

extern char scrolling_status_message_format[];

/* Sets the text that scrolls over the top screen of the vendor, and starts it from the right. */
void set_scrolling_status_message(int text) {
    VendorState *vendor = &vendor_state;

    sprintf(vendor->status, scrolling_status_message_format, text);
    vendor->status_scroll = 0;
}

extern s32 queued_dialogue_id;
extern s16 dialogue_playback_phase NOT_SDA;
extern u8 gCheats[] MACRO_ADDR;
extern s32 resident_dialogue_after_completion_wait_thresholds SDATA(resident_dialogue_after_completion_wait_thresholds);
extern s32 resident_dialogue_after_start_wait_thresholds SDATA(resident_dialogue_after_start_wait_thresholds);
extern s32 resident_dialogue_before_timed_idle_restore_thresholds
    SDATA(resident_dialogue_before_timed_idle_restore_thresholds);
extern s32 resident_dialogue_started MACRO_ADDR;
extern s32 resident_stream_pending MACRO_ADDR;
extern struct HeroManipulator resident_cheat_scale_manip;

/* One frame of the shopkeeper robot in the vendor. It greets (states 10, 4), says something when nothing was picked
   for ten seconds (12, 5), reacts to the player (11, 6), and stands (0, 2, 3) in between. The talking animation waits
   until the voice is loaded, and starts the voice at its own moment. With the cheat its head is big.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/gameplay/vendor/fun_00237ed0.c, FUN_00237ed0. */
void update_resident_dialogue_animation_state(Moby *moby) {
    int remark;
    int anim;

    if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        if (resident_cheat_scale_manip.attached == 0) {
            AttachManipulator(moby, 0, &resident_cheat_scale_manip);
        }
        resident_cheat_scale_manip.scale3.f[0] = 2.37f;
        resident_cheat_scale_manip.scale3.f[1] = 2.37f;
        resident_cheat_scale_manip.scale3.f[2] = 2.37f;
    } else if (resident_cheat_scale_manip.attached != 0) {
        DetachManipulator(moby, &resident_cheat_scale_manip);
    }
    switch (moby->state) {
        case 0:
            if (vendor_state.idle_timer > scale_game_frame_count(600)) {
                remark = random_integer_below(2);
                vendor_state.remark = remark;
                queued_dialogue_id = (remark * 3 + 1) * 6 + vendor_state.voice_language + 10000;
                resident_dialogue_started = 1;
                resident_stream_pending = 0;
                if (moby->prev_seq != 2) {
                    MobyBlendAnimation(moby, 2, 0, scale_game_frame_count(18));
                }
                moby->state = 12;
                vendor_state.idle_timer = 0;
            }
            vendor_state.idle_timer++;
            break;
        case 2:
            if (vendor_state.idle_timer > scale_game_frame_count(600)) {
                if (moby->prev_seq != 3) {
                    MobyBlendAnimation(moby, 3, 0, scale_game_frame_count(18));
                }
                moby->state = 3;
                vendor_state.idle_timer = 0;
            }
            vendor_state.idle_timer++;
            break;
        case 3:
            if (moby->anim_flags & 2) {
                if (moby->prev_seq != 0) {
                    MobyBlendAnimation(moby, 0, 0, scale_game_frame_count(18));
                }
                moby->state = 0;
            }
            break;
        case 4:
            if (is_value_within_interpolated_window(
                    moby, (&resident_dialogue_after_completion_wait_thresholds)[vendor_state.remark]) != 0 &&
                resident_stream_pending != 0) {
                resident_stream_pending = 0;
                continue_audio_stream_if_ready();
            }
            if (moby->anim_flags & 2) {
                if (moby->prev_seq != 2) {
                    MobyBlendAnimation(moby, 2, 0, scale_game_frame_count(18));
                }
                moby->state = 2;
                vendor_state.idle_timer = 0;
            }
            break;
        case 5:
            if (is_value_within_interpolated_window(
                    moby, (&resident_dialogue_after_start_wait_thresholds)[vendor_state.remark]) != 0 &&
                resident_stream_pending != 0) {
                resident_stream_pending = 0;
                continue_audio_stream_if_ready();
            }
            if (moby->anim_flags & 2) {
                if (moby->prev_seq != 2) {
                    MobyBlendAnimation(moby, 2, 0, scale_game_frame_count(18));
                }
                moby->state = 2;
                vendor_state.idle_timer = 0;
            }
            break;
        case 6:
            if (is_value_within_interpolated_window(
                    moby, (&resident_dialogue_before_timed_idle_restore_thresholds)[vendor_state.remark]) != 0 &&
                resident_stream_pending != 0) {
                resident_stream_pending = 0;
                continue_audio_stream_if_ready();
            }
            if (moby->anim_flags & 2) {
                if (moby->prev_seq != 2) {
                    MobyBlendAnimation(moby, 2, 0, scale_game_frame_count(18));
                }
                moby->state = 2;
                vendor_state.idle_timer = 0;
            }
            break;
        case 10:
            if (dialogue_playback_phase == 3 && resident_dialogue_started != 0) {
                resident_dialogue_started = 0;
                resident_stream_pending = 1;
            }
            if (moby->anim_flags & 2) {
                anim = vendor_state.remark * 3 + 4;
                if (moby->prev_seq != anim) {
                    MobyBlendAnimation(moby, anim, 0, scale_game_frame_count(12));
                }
                moby->state = 4;
            }
            break;
        case 12:
            if (dialogue_playback_phase == 3 && resident_dialogue_started != 0) {
                resident_stream_pending = 1;
                resident_dialogue_started = 0;
                anim = vendor_state.remark * 3 + 5;
                if (moby->prev_seq != anim) {
                    MobyBlendAnimation(moby, anim, 0, scale_game_frame_count(18));
                }
                moby->state = 5;
            }
            break;
        case 11:
            if (dialogue_playback_phase == 3 && resident_dialogue_started != 0) {
                resident_stream_pending = 1;
                resident_dialogue_started = 0;
                anim = vendor_state.remark * 3 + 6;
                if (moby->prev_seq != anim) {
                    MobyBlendAnimation(moby, anim, 0, scale_game_frame_count(18));
                }
                moby->state = 6;
            }
            break;
    }
}

LINKER_REMNANT("asm/remnants/text", func_00239610);
