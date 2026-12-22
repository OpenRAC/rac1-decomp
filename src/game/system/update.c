/*
 * Two things that do not belong together: where a box of the level is on the screen, and the shopkeeper robot of
 * the vendor (its text line, its talking and its idle moves). The robot's screens are in ui/vendor.c.
 *
 * update.cpp in the original source; text 0x238D88-0x239628. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/vector.h"
#include "enums/cheat.h"
#include "structs/records.h"
#include "structs/moby.h"
#include "structs/hero.h"
#include "structs/misc.h"
#include "structs/camera.h"
#include "structs/display.h"
#include "structs/music.h"
#include "structs/vendor.h"
#include "structs/view.h"
#include "asm_functions/executable.h"
#include "data/executable.h"
#include "game/moby/mobyutil.h"
#include "game/moby/mobyfunc.h"
#include "game/audio/music.h"

extern char camera_position[];

extern void truncate_float_to_s32(float);

/* Does nothing. */
void noop_graphics_callback(void) {
}

extern ViewParams view_context;
extern ScreenExtent g_screen_extent;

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
    transform_vector(&p, &p, CAMERA_FROM(cam, pos, screen_matrix));
    transform_vector(q, q, CAMERA_FROM(cam, pos, screen_matrix));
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
    *x = ((int (*)(float))truncate_float_to_s32)(p.f[0] * 0.25f + (float)g_screen_extent.half_width);
    *y = ((int (*)(float))truncate_float_to_s32)(p.f[1] * 0.25f + (float)g_screen_extent.half_height);
    *w = ((int (*)(float))truncate_float_to_s32)((o.f[0] - p.f[0]) * 0.25f);
    *h = ((int (*)(float))truncate_float_to_s32)((q->f[1] - p.f[1]) * 0.25f);
}

/* As project_graphics_bounds, in parts of a pixel. */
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
    transform_vector(&p, &p, CAMERA_FROM(cam, pos, screen_matrix));
    transform_vector(q, q, CAMERA_FROM(cam, pos, screen_matrix));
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
    *x = p.f[0] * 0.25f + (float)g_screen_extent.half_width;
    *y = p.f[1] * 0.25f + (float)g_screen_extent.half_height;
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
extern Manip resident_cheat_scale_manip;

#define BORED_FRAMES 600

/* One frame of the shopkeeper robot in the vendor. It greets, says something when nothing was picked for ten
   seconds, reacts to the player, and stands in between. The talking animation waits
   until the voice is loaded, and starts the voice at its own moment. With the cheat its head is big.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/gameplay/vendor/fun_00237ed0.c, FUN_00237ed0. */
void update_resident_dialogue_animation_state(Moby *moby) {
    int remark;
    int anim;

    if (gCheats[CHEAT_BIG_HEAD_NPCS] != 0) {
        if (resident_cheat_scale_manip.attached == 0) {
            AttachManipulator(moby, 0, &resident_cheat_scale_manip);
        }
        resident_cheat_scale_manip.scale.f[0] = 2.37f;
        resident_cheat_scale_manip.scale.f[1] = 2.37f;
        resident_cheat_scale_manip.scale.f[2] = 2.37f;
    } else if (resident_cheat_scale_manip.attached != 0) {
        DetachManipulator(moby, &resident_cheat_scale_manip);
    }
    switch (moby->state) {
        case SHOPKEEPER_STANDS:
            if (vendor_state.idle_timer > scale_game_frame_count(BORED_FRAMES)) {
                remark = random_integer_below(2);
                vendor_state.remark = remark;
                queued_dialogue_id = SHOPKEEPER_VOICE(remark, SHOPKEEPER_LINE_IS_BORED, vendor_state.voice_language);
                resident_dialogue_started = 1;
                resident_stream_pending = 0;
                if (moby->next_seq != SHOPKEEPER_ANIM_STAND_AFTER_TALK) {
                    MobyBlendAnimation(moby, SHOPKEEPER_ANIM_STAND_AFTER_TALK, 0, scale_game_frame_count(18));
                }
                moby->state = SHOPKEEPER_IS_BORED_WAIT;
                vendor_state.idle_timer = 0;
            }
            vendor_state.idle_timer++;
            break;
        case SHOPKEEPER_STANDS_AFTER_TALK:
            if (vendor_state.idle_timer > scale_game_frame_count(BORED_FRAMES)) {
                if (moby->next_seq != SHOPKEEPER_ANIM_IDLE_MOVE) {
                    MobyBlendAnimation(moby, SHOPKEEPER_ANIM_IDLE_MOVE, 0, scale_game_frame_count(18));
                }
                moby->state = SHOPKEEPER_IDLE_MOVE;
                vendor_state.idle_timer = 0;
            }
            vendor_state.idle_timer++;
            break;
        case SHOPKEEPER_IDLE_MOVE:
            if (moby->anim_flags & 2) {
                if (moby->next_seq != SHOPKEEPER_ANIM_STAND) {
                    MobyBlendAnimation(moby, SHOPKEEPER_ANIM_STAND, 0, scale_game_frame_count(18));
                }
                moby->state = SHOPKEEPER_STANDS;
            }
            break;
        case SHOPKEEPER_GREETS:
            if (moby_anim_passes_frame(
                    moby, (&resident_dialogue_after_completion_wait_thresholds)[vendor_state.remark]) != 0 &&
                resident_stream_pending != 0) {
                resident_stream_pending = 0;
                continue_audio_stream_if_ready();
            }
            if (moby->anim_flags & 2) {
                if (moby->next_seq != SHOPKEEPER_ANIM_STAND_AFTER_TALK) {
                    MobyBlendAnimation(moby, SHOPKEEPER_ANIM_STAND_AFTER_TALK, 0, scale_game_frame_count(18));
                }
                moby->state = SHOPKEEPER_STANDS_AFTER_TALK;
                vendor_state.idle_timer = 0;
            }
            break;
        case SHOPKEEPER_IS_BORED:
            if (moby_anim_passes_frame(moby, (&resident_dialogue_after_start_wait_thresholds)[vendor_state.remark]) !=
                    0 &&
                resident_stream_pending != 0) {
                resident_stream_pending = 0;
                continue_audio_stream_if_ready();
            }
            if (moby->anim_flags & 2) {
                if (moby->next_seq != SHOPKEEPER_ANIM_STAND_AFTER_TALK) {
                    MobyBlendAnimation(moby, SHOPKEEPER_ANIM_STAND_AFTER_TALK, 0, scale_game_frame_count(18));
                }
                moby->state = SHOPKEEPER_STANDS_AFTER_TALK;
                vendor_state.idle_timer = 0;
            }
            break;
        case SHOPKEEPER_REACTS:
            if (moby_anim_passes_frame(
                    moby, (&resident_dialogue_before_timed_idle_restore_thresholds)[vendor_state.remark]) != 0 &&
                resident_stream_pending != 0) {
                resident_stream_pending = 0;
                continue_audio_stream_if_ready();
            }
            if (moby->anim_flags & 2) {
                if (moby->next_seq != SHOPKEEPER_ANIM_STAND_AFTER_TALK) {
                    MobyBlendAnimation(moby, SHOPKEEPER_ANIM_STAND_AFTER_TALK, 0, scale_game_frame_count(18));
                }
                moby->state = SHOPKEEPER_STANDS_AFTER_TALK;
                vendor_state.idle_timer = 0;
            }
            break;
        case SHOPKEEPER_GREETS_WAIT:
            if (dialogue_playback_phase == STREAM_READY && resident_dialogue_started != 0) {
                resident_dialogue_started = 0;
                resident_stream_pending = 1;
            }
            if (moby->anim_flags & 2) {
                anim = SHOPKEEPER_ANIM_TALK(vendor_state.remark, SHOPKEEPER_LINE_GREETS);
                if (moby->next_seq != anim) {
                    MobyBlendAnimation(moby, anim, 0, scale_game_frame_count(12));
                }
                moby->state = SHOPKEEPER_GREETS;
            }
            break;
        case SHOPKEEPER_IS_BORED_WAIT:
            if (dialogue_playback_phase == STREAM_READY && resident_dialogue_started != 0) {
                resident_stream_pending = 1;
                resident_dialogue_started = 0;
                anim = SHOPKEEPER_ANIM_TALK(vendor_state.remark, SHOPKEEPER_LINE_IS_BORED);
                if (moby->next_seq != anim) {
                    MobyBlendAnimation(moby, anim, 0, scale_game_frame_count(18));
                }
                moby->state = SHOPKEEPER_IS_BORED;
            }
            break;
        case SHOPKEEPER_REACTS_WAIT:
            if (dialogue_playback_phase == STREAM_READY && resident_dialogue_started != 0) {
                resident_stream_pending = 1;
                resident_dialogue_started = 0;
                anim = SHOPKEEPER_ANIM_TALK(vendor_state.remark, SHOPKEEPER_LINE_REACTS);
                if (moby->next_seq != anim) {
                    MobyBlendAnimation(moby, anim, 0, scale_game_frame_count(18));
                }
                moby->state = SHOPKEEPER_REACTS;
            }
            break;
    }
}

LINKER_REMNANT("asm/remnants/text", func_00239610);
