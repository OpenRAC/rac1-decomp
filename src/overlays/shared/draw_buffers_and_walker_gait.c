/* Two things that have nothing to do with each other: the copy of the picture on the screen that the menus use as their
   background, and how the big robot of Eudora with two legs walks, runs, climbs steps and jumps (structs/walker_rig.h;
   the rest of it is in walker_rig_gait.c). Starts at 0x002A21A8. */
#include "common.h"
#include "callees.h"
#include "include_asm.h"
#include "structs/moby.h"
#include "core/gs/load_image.h"
#include "core/gs/store_image.h"
#include "asm_functions/shared_levels.h"
#include "game/moby/mobyutil.h"
#include "asm_functions/executable.h"
#include "game/moby/mobyfunc.h"
#include "game/math/fastfunc.h"
#include "overlays/shared/moby_frame_packet.h"
#include "game/system/stub.h"
#include "core/gs/vif1_gif_reset.h"
#include "core/gs/def_load_image.h"
#include "overlays/shared/moby_ground_collision.h"
#include "structs/gs_packet.h"
#include "structs/walker_rig.h"

/* ---- Copy of the screen ---- */

/* The picture goes in pieces of 64 by 64 pixels of 32 bits, which are 0x4000 bytes, two pages of the memory of the GS.
   */
#define SCREEN_PIECE 0x4000
#define SCREEN_PIECE_SIDE 64

/* Copies a picture from the memory of the GS, at byte `from`, to `to` in main memory. It waits until all is there. */
void save_screen_picture(int to, int from, int size) {
    char image[112]; /* a sceGsStoreImage */
    int i;
    size = (size + (SCREEN_PIECE - 1)) & -SCREEN_PIECE;
    for (i = 0; size > 0; size -= SCREEN_PIECE) {
        /* The GS counts in blocks of 256 bytes. KEPT: as two shifts, which make a short number of it. */
        int block = from + i;
        block <<= 8;
        block >>= 16;
        sceGsSetDefStoreImage(image, block, 1, 0, 0, 0, SCREEN_PIECE_SIDE, SCREEN_PIECE_SIDE);
        flush_cache(0);
        sceGsExecStoreImage(image, to + i);
        i += SCREEN_PIECE;
        wait_for_graphics_pipeline_idle(0, 0);
    }
}

extern int *dma_packet_cursor MACRO_ADDR;

/* Adds to the draw list the way back: `size` bytes of a picture at `from` in main memory go to byte `to` of the memory
   of the GS. For each piece, six quadwords that tell the GS what comes, and then the piece itself. */
void append_restore_screen_picture(int from, int to, int size) {
    int i;
    int left = (size + (SCREEN_PIECE - 1)) & -SCREEN_PIECE;
    for (i = 0; left > 0;) {
        int *load_image;
        dma_packet_cursor[0] = DMA_CNT(6);
        dma_packet_cursor[1] = 0;
        dma_packet_cursor[2] = 0;
        dma_packet_cursor[3] = VIF_DIRECT(6);
        left -= SCREEN_PIECE;
        sceGsSetDefLoadImage(dma_packet_cursor = dma_packet_cursor + 4, (to + i) >> 8, 1, 0, 0, 0, SCREEN_PIECE_SIDE,
                             SCREEN_PIECE_SIDE);
        load_image = dma_packet_cursor;
        dma_packet_cursor = load_image + 24;
        load_image[24] = DMA_REF(SCREEN_PIECE / 16);
        dma_packet_cursor[1] = from + i;
        i += SCREEN_PIECE;
        dma_packet_cursor[2] = 0;
        dma_packet_cursor[3] = VIF_DIRECT(SCREEN_PIECE / 16);
        dma_packet_cursor = dma_packet_cursor + 4;
    }
}
LINKER_REMNANT("asm/overlays", func_L00_002A2668);
/* ---- Walker ---- */

#define NEVER 100000.0f

/* Which points of the legs are on the ground at a frame of an animation: WALKER_LEG_* added together. When nothing is,
   WALKER_LEFT_GROUND_*, but not in the one frame of lift_frame.
   Adapted from Lombyte's project (GPL-3.0) for PAL: src/overlays/shared/runtime_dma_002a13d8.c, FUN_L00_002a13f0. */
int walker_gait_mask(struct WalkAnim *anim, float frame) {
    int bit = 1;
    int touches = 0;
    int i;
    float *p = ((float *)anim) + 12; /* KEPT: front.to; back.from is 4 further on, and so on */
    for (i = 0; i < WALKER_LEGS; i++, p++) {
        float from = p[4], to = p[6];
        if (from <= to) {
            if (from <= frame && frame <= to)
                touches |= bit;
        } else {
            if (from <= frame || frame <= to)
                touches |= bit;
        }
        bit <<= 1;
        from = p[-2];
        to = p[0];
        if (from <= to) {
            if (from <= frame && frame <= to)
                touches |= bit;
        } else {
            if (from <= frame || frame <= to)
                touches |= bit;
        }
        bit <<= 1;
    }
    if (touches == 0) {
        if (frame < anim->lift_frame[0] || anim->lift_frame[0] + 1.0f < frame)
            touches |= bit;
        if (frame < anim->lift_frame[1] || anim->lift_frame[1] + 1.0f < frame)
            touches |= bit << 1;
    }
    return touches;
}

/* Lets go of the turns that fit the legs to the ground: a new animation starts. */
void reset_walker_leg_turns(char *rig) {
    int i;
    for (i = 0; i < WALKER_LEGS; i++) {
        /* KEPT: legs[0] of a rig that is moved by a leg. */
        WalkerRig *leg = (WalkerRig *)(rig + i * sizeof(WalkerLeg));
        if (leg->legs[0].upper_manip.attached != 0)
            build_axis_rotation_quaternion(&leg->legs[0].upper_manip.quat, 2, 0.0f);
        if (leg->legs[0].lower_manip.attached != 0)
            build_axis_rotation_quaternion(&leg->legs[0].lower_manip.quat, 2, 0.0f);
        leg->legs[0].upper_turn = 0;
        leg->legs[0].lower_turn = 0;
    }
}

/* How many frames a walker in a jump needs to the height of its target; NEVER when it does not get that high. */
float compute_walker_time_to_landing(char *moby, char *vars) {
    WalkerRig *rig = (WalkerRig *)vars;
    float gravity = rig->gravity;
    float above = ((Moby *)moby)->pos.z - rig->jump_target.f[2];
    float rise = rig->rise_speed + gravity * 0.5f;
    float root = rise * rise + (gravity + gravity) * above;
    float frames;
    if (root > 0.0f) {
        root = square_root(root);
        if (root <= rise) {
            frames = rise - root;
        } else {
            frames = rise + root;
        }
        frames = frames / rig->gravity;
    } else {
        frames = NEVER;
    }
    return frames;
}
extern int truncate_float_to_s32(float);

extern float g_frame_time MACRO_ADDR;
extern float inv_frame_scale MACRO_ADDR;
extern int walker_gait_animation_index_by_state[];
extern char walker_jump_distance_debug_format[];

/* An animation starts an eighth into the time that a leg is on the ground, and blends in for a quarter of that time.
   Slower than the animation, all of it takes longer. */
#define START_GAIT(number, leg, new_gait)                                                                        \
    {                                                                                                            \
        int blend =                                                                                              \
            truncate_float_to_s32(d->anims[number]->back.span[leg] * 0.25f / (speed / d->anims[number]->speed)); \
        int frame = truncate_float_to_s32(d->anims[number]->back.from[leg] +                                     \
                                          d->anims[number]->back.span[leg] * 0.125f - d->anims[number]->start) % \
                    truncate_float_to_s32(d->anims[number]->length);                                             \
        WalkAnim *gait_anim = d->anims[number];                                                                  \
        int entry = find_nearest_animation_sequence_entry(m->pclass->seqs[gait_anim->id], (float)frame);         \
        MobyBlendAnimation(m, gait_anim->id, entry, blend);                                                      \
        reset_walker_leg_turns((char *)d);                                                                       \
        d->gait = new_gait;                                                                                      \
    }

/* How far the ground at the next foot is above (or below) the slope that the walker stands on. */
#define STEP_AHEAD ((ground - ahead[2]) + d->anims[anim]->stride * 0.5f * FastSin(d->tilt))
#define STEP_PART 0.75f
#define RUN_WHEN 0.375f /* of the speeds of walking and running together: it starts to run above that */
#define WALK_WHEN 0.35f /* and walks again below that */

/* Picks what the walker does next (WalkerRig.gait), from the speed and the yaw it is told, and from the height of the
   ground where the next foot goes. Steps and jumps start only in the frame in which a leg comes down (`landed_now`:
   WALKER_LEG_* that are new in this frame). Then it knows whether a step comes, up or down, and with which leg; or it
   jumps, when that was asked for (WALKER_SHALL_JUMP). */
void walker_update_gait(Moby *m, WalkerRig *d, int landed_now, float speed, float yaw, float accel) {
    float ahead[4];

    switch (d->gait) {
        /* Runs or walks when the speed asks for it. It also walks to turn, after 4 frames. */
        case WALKER_STANDS:
            d->ground_ahead = 0.0f;
            if (accel > 0.0008f && speed > d->anims[WALKER_ANIM_WALK]->speed * 1.35f) {
                {
                    WalkAnim *gait_anim = d->anims[WALKER_ANIM_RUN];
                    int entry = find_nearest_animation_sequence_entry(m->pclass->seqs[gait_anim->id],
                                                                      (float)gait_anim->entry_frame);
                    MobyBlendAnimation(m, gait_anim->id, entry, 10);
                    reset_walker_leg_turns((char *)d);
                }
                d->gait = WALKER_RUNS;
                d->touches = walker_gait_mask(d->anims[WALKER_ANIM_RUN], (float)d->anims[WALKER_ANIM_RUN]->entry_frame);
                d->walk_frames = 0;
            } else if (speed > g_frame_time * 0.21f || FastDiffRots(m->rot.z, yaw) > DEG(6)) {
                d->walk_frames++;
                if (d->walk_frames >= 4) {
                    {
                        WalkAnim *gait_anim = d->anims[WALKER_ANIM_WALK];
                        int entry = find_nearest_animation_sequence_entry(m->pclass->seqs[gait_anim->id],
                                                                          (float)gait_anim->entry_frame);
                        MobyBlendAnimation(m, gait_anim->id, entry, 10);
                        reset_walker_leg_turns((char *)d);
                    }
                    d->gait = WALKER_WALKS;
                    d->touches =
                        walker_gait_mask(d->anims[WALKER_ANIM_WALK], (float)d->anims[WALKER_ANIM_WALK]->entry_frame);
                    d->walk_frames = 0;
                }
            }
            break;
        /* All kinds of walking, with and without steps. */
        case WALKER_WALKS:
        case WALKER_STEP_UP_1:
        case WALKER_STEP_UP_0:
        case WALKER_STAIRS_UP:
        case WALKER_LAST_UP_1:
        case WALKER_LAST_UP_0:
            if (landed_now & (WALKER_LEG_0 | WALKER_LEG_1)) {
                d->flags &= 0xFFFF ^ WALKER_STEPS_DOWN;
            }
            /* fall through */
        case WALKER_STEP_DOWN_1:
        case WALKER_STEP_DOWN_0:
        case WALKER_STAIRS_DOWN:
        case WALKER_LAST_DOWN_1:
        case WALKER_LAST_DOWN_0: {
            int anim = walker_gait_animation_index_by_state[d->gait];
            /* So slow that it stands. */
            if (m->anim_speed < 0.25f && FastDiffRots(m->rot.z, yaw) < 0.09239978f && speed < g_frame_time * 0.19f) {
                MobyBlendAnimation(m, d->stand_seq, 0, 10);
                reset_walker_leg_turns((char *)d);
                d->gait = WALKER_STANDS;
            } else if (m->seq == d->anims[anim]->id) {
                /* Fast enough to run. Else, when a foot comes down, it jumps or looks at the height of the next step.
                   */
                float t = (d->anims[WALKER_ANIM_RUN]->speed + d->anims[WALKER_ANIM_WALK]->speed) * RUN_WHEN;
                if (speed > t && d->speed > t &&
                    !(d->touches &
                      (WALKER_LEG_0_FRONT | WALKER_LEG_1_FRONT | WALKER_LEFT_GROUND_0 | WALKER_LEFT_GROUND_1))) {
                    float cur = get_moby_anim_frame(m);
                    /* It goes on with the leg that leaves the ground first. */
                    int left_0 = truncate_float_to_s32(d->anims[anim]->back.to[0] - cur + d->anims[anim]->length) %
                                 truncate_float_to_s32(d->anims[anim]->length);
                    int left_1 = truncate_float_to_s32(d->anims[anim]->back.to[1] - cur + d->anims[anim]->length) %
                                 truncate_float_to_s32(d->anims[anim]->length);
                    int entry;
                    int blend;
                    if (left_0 < left_1) {
                        entry = truncate_float_to_s32(d->anims[WALKER_ANIM_RUN]->back.to[0] -
                                                      d->anims[WALKER_ANIM_RUN]->start);
                    } else {
                        entry = truncate_float_to_s32(d->anims[WALKER_ANIM_RUN]->back.to[1] -
                                                      d->anims[WALKER_ANIM_RUN]->start);
                    }
                    entry = (entry + truncate_float_to_s32(d->anims[WALKER_ANIM_RUN]->length)) %
                            truncate_float_to_s32(d->anims[WALKER_ANIM_RUN]->length);
                    blend = truncate_float_to_s32(10.0f / (speed / d->anims[WALKER_ANIM_RUN]->speed));
                    {
                        float at_frame = (float)entry;
                        WalkAnim *gait_anim = d->anims[WALKER_ANIM_RUN];
                        int entry = find_nearest_animation_sequence_entry(m->pclass->seqs[gait_anim->id], at_frame);
                        MobyBlendAnimation(m, gait_anim->id, entry, blend);
                        reset_walker_leg_turns((char *)d);
                    }
                    d->gait = WALKER_RUNS;
                } else if (landed_now & (WALKER_LEG_0 | WALKER_LEG_1)) {
                    if (d->flags & WALKER_SHALL_JUMP) {
                        d->flags = (d->flags & (0xFFFF ^ WALKER_SHALL_JUMP)) | WALKER_JUMPS;
                        d->ground_ahead = m->pos.z;
                        if (landed_now & WALKER_LEG_0) {
                            START_GAIT(WALKER_ANIM_JUMP_0, 0, WALKER_JUMPS_OFF_0);
                        } else {
                            START_GAIT(WALKER_ANIM_JUMP_1, 1, WALKER_JUMPS_OFF_1);
                        }
                    } else {
                        float ground;
                        ahead[0] = FastCos(yaw) * d->anims[anim]->stride * 0.5f;
                        ahead[1] = FastSin(yaw) * d->anims[anim]->stride * 0.5f;
                        ahead[2] = 0.0f;
                        if (landed_now & WALKER_LEG_0) {
                            FastVecAdd(ahead, ahead, &d->points[1]);
                        } else {
                            FastVecAdd(ahead, ahead, &d->points[3]);
                        }
                        ground = probe_ground_height(ahead, 0, 0.5f);
                        d->ground_ahead = ground;
                        /* The ground of the next step is higher, lower or level: this decides which step it takes. A
                           step down after a step up needs no walk in between. */
                        switch (d->gait) {
                            case WALKER_WALKS:
                                if (STEP_AHEAD > d->step_height * STEP_PART) {
                                    if (landed_now & WALKER_LEG_0) {
                                        START_GAIT(WALKER_ANIM_STEP_UP_0, 0, WALKER_STEP_UP_0);
                                    } else {
                                        START_GAIT(WALKER_ANIM_STEP_UP_1, 1, WALKER_STEP_UP_1);
                                    }
                                } else if (STEP_AHEAD < -d->step_height * STEP_PART) {
                                    d->flags |= WALKER_STEPS_DOWN;
                                    if (landed_now & WALKER_LEG_0) {
                                        START_GAIT(WALKER_ANIM_STEP_DOWN_0, 0, WALKER_STEP_DOWN_0);
                                    } else {
                                        START_GAIT(WALKER_ANIM_STEP_DOWN_1, 1, WALKER_STEP_DOWN_1);
                                    }
                                }
                                break;
                            case WALKER_STEP_UP_1:
                                if (STEP_AHEAD < -d->step_height * STEP_PART) {
                                    d->flags |= WALKER_STEPS_DOWN;
                                    START_GAIT(WALKER_ANIM_STEP_DOWN_0, 0, WALKER_STEP_DOWN_0);
                                } else if (STEP_AHEAD < d->step_height * STEP_PART) {
                                    d->gait = WALKER_LAST_UP_1;
                                } else {
                                    START_GAIT(WALKER_ANIM_STAIRS_UP, 0, WALKER_STAIRS_UP);
                                }
                                break;
                            case WALKER_STEP_UP_0:
                                if (STEP_AHEAD < -d->step_height * STEP_PART) {
                                    d->flags |= WALKER_STEPS_DOWN;
                                    START_GAIT(WALKER_ANIM_STEP_DOWN_1, 1, WALKER_STEP_DOWN_1);
                                } else if (STEP_AHEAD < d->step_height * STEP_PART) {
                                    d->gait = WALKER_LAST_UP_0;
                                } else {
                                    START_GAIT(WALKER_ANIM_STAIRS_UP, 1, WALKER_STAIRS_UP);
                                }
                                break;
                            case WALKER_STAIRS_UP:
                                if (STEP_AHEAD < -d->step_height * STEP_PART) {
                                    d->flags |= WALKER_STEPS_DOWN;
                                    if (landed_now & WALKER_LEG_0) {
                                        START_GAIT(WALKER_ANIM_STEP_DOWN_0, 0, WALKER_STEP_DOWN_0);
                                    } else {
                                        START_GAIT(WALKER_ANIM_STEP_DOWN_1, 1, WALKER_STEP_DOWN_1);
                                    }
                                } else if (STEP_AHEAD < d->step_height * STEP_PART) {
                                    if (landed_now & WALKER_LEG_0) {
                                        START_GAIT(WALKER_ANIM_STEP_UP_1, 0, WALKER_LAST_UP_1);
                                    } else {
                                        START_GAIT(WALKER_ANIM_STEP_UP_0, 1, WALKER_LAST_UP_0);
                                    }
                                }
                                break;
                            case WALKER_LAST_UP_1:
                                if (STEP_AHEAD < -d->step_height * STEP_PART) {
                                    d->flags |= WALKER_STEPS_DOWN;
                                    START_GAIT(WALKER_ANIM_STEP_DOWN_1, 1, WALKER_STEP_DOWN_1);
                                } else if (STEP_AHEAD > d->step_height * STEP_PART) {
                                    d->gait = WALKER_STEP_UP_1;
                                } else {
                                    START_GAIT(WALKER_ANIM_WALK, 1, WALKER_WALKS);
                                }
                                break;
                            case WALKER_LAST_UP_0:
                                if (STEP_AHEAD < -d->step_height * STEP_PART) {
                                    d->flags |= WALKER_STEPS_DOWN;
                                    START_GAIT(WALKER_ANIM_STEP_DOWN_0, 0, WALKER_STEP_DOWN_0);
                                } else if (STEP_AHEAD > d->step_height * STEP_PART) {
                                    d->gait = WALKER_STEP_UP_0;
                                } else {
                                    START_GAIT(WALKER_ANIM_WALK, 0, WALKER_WALKS);
                                }
                                break;
                            case WALKER_STEP_DOWN_1:
                                if (STEP_AHEAD > d->step_height * STEP_PART) {
                                    START_GAIT(WALKER_ANIM_STEP_UP_0, 0, WALKER_STEP_UP_0);
                                } else if (STEP_AHEAD > -d->step_height * STEP_PART) {
                                    d->gait = WALKER_LAST_DOWN_1;
                                } else {
                                    START_GAIT(WALKER_ANIM_STAIRS_DOWN, 0, WALKER_STAIRS_DOWN);
                                }
                                break;
                            case WALKER_STEP_DOWN_0:
                                if (STEP_AHEAD > d->step_height * STEP_PART) {
                                    START_GAIT(WALKER_ANIM_STEP_UP_1, 1, WALKER_STEP_UP_1);
                                } else if (STEP_AHEAD > -d->step_height * STEP_PART) {
                                    d->gait = WALKER_LAST_DOWN_0;
                                } else {
                                    START_GAIT(WALKER_ANIM_STAIRS_DOWN, 1, WALKER_STAIRS_DOWN);
                                }
                                break;
                            case WALKER_STAIRS_DOWN:
                                if (STEP_AHEAD > d->step_height * STEP_PART) {
                                    if (landed_now & WALKER_LEG_0) {
                                        START_GAIT(WALKER_ANIM_STEP_UP_0, 0, WALKER_STEP_UP_0);
                                    } else {
                                        START_GAIT(WALKER_ANIM_STEP_UP_1, 1, WALKER_STEP_UP_1);
                                    }
                                } else if (STEP_AHEAD > -d->step_height * STEP_PART) {
                                    if (landed_now & WALKER_LEG_0) {
                                        START_GAIT(WALKER_ANIM_STEP_DOWN_1, 0, WALKER_LAST_DOWN_1);
                                    } else {
                                        START_GAIT(WALKER_ANIM_STEP_DOWN_0, 1, WALKER_LAST_DOWN_0);
                                    }
                                }
                                break;
                            case WALKER_LAST_DOWN_1:
                                if (STEP_AHEAD > d->step_height * STEP_PART) {
                                    START_GAIT(WALKER_ANIM_STEP_UP_1, 1, WALKER_STEP_UP_1);
                                } else if (STEP_AHEAD < -d->step_height * STEP_PART) {
                                    d->gait = WALKER_STEP_DOWN_1;
                                } else {
                                    int blend = truncate_float_to_s32(d->anims[WALKER_ANIM_WALK]->back.span[1] /
                                                                      (speed / d->anims[WALKER_ANIM_WALK]->speed));
                                    int frame = truncate_float_to_s32(d->anims[WALKER_ANIM_WALK]->back.from[1] +
                                                                      d->anims[WALKER_ANIM_WALK]->back.span[1] * 0.5f -
                                                                      d->anims[WALKER_ANIM_WALK]->start) %
                                                truncate_float_to_s32(d->anims[WALKER_ANIM_WALK]->length);
                                    WalkAnim *gait_anim = d->anims[WALKER_ANIM_WALK];
                                    int entry = find_nearest_animation_sequence_entry(m->pclass->seqs[gait_anim->id],
                                                                                      (float)frame);
                                    MobyBlendAnimation(m, gait_anim->id, entry, blend);
                                    reset_walker_leg_turns((char *)d);
                                    d->gait = WALKER_WALKS;
                                }
                                break;
                            case WALKER_LAST_DOWN_0:
                                if (STEP_AHEAD > d->step_height * STEP_PART) {
                                    START_GAIT(WALKER_ANIM_STEP_UP_0, 0, WALKER_STEP_UP_0);
                                } else if (STEP_AHEAD < -d->step_height * STEP_PART) {
                                    d->gait = WALKER_STEP_DOWN_0;
                                } else {
                                    int blend = truncate_float_to_s32(d->anims[WALKER_ANIM_WALK]->back.span[0] /
                                                                      (speed / d->anims[WALKER_ANIM_WALK]->speed));
                                    int frame = truncate_float_to_s32(d->anims[WALKER_ANIM_WALK]->back.from[0] +
                                                                      d->anims[WALKER_ANIM_WALK]->back.span[0] * 0.5f -
                                                                      d->anims[WALKER_ANIM_WALK]->start) %
                                                truncate_float_to_s32(d->anims[WALKER_ANIM_WALK]->length);
                                    WalkAnim *gait_anim = d->anims[WALKER_ANIM_WALK];
                                    int entry = find_nearest_animation_sequence_entry(m->pclass->seqs[gait_anim->id],
                                                                                      (float)frame);
                                    MobyBlendAnimation(m, gait_anim->id, entry, blend);
                                    reset_walker_leg_turns((char *)d);
                                    d->gait = WALKER_WALKS;
                                }
                                break;
                        }
                    }
                }
            }
            break;
        }
        /* Walks again when it is slow. When a foot comes down it jumps, or looks at the height of the ground ahead. */
        case WALKER_RUNS: {
            float t = (d->anims[WALKER_ANIM_RUN]->speed + d->anims[WALKER_ANIM_WALK]->speed) * WALK_WHEN;
            if (m->seq == d->anims[WALKER_ANIM_RUN]->id &&
                !(d->touches & (WALKER_LEFT_GROUND_0 | WALKER_LEFT_GROUND_1))) {
                if (speed < t && d->speed <= t) {
                    int frame;
                    if (d->touches & (WALKER_LEG_0 | WALKER_LEG_0_FRONT)) {
                        frame = truncate_float_to_s32(d->anims[WALKER_ANIM_WALK]->back.span[0] * 2.0f / 3.0f +
                                                      d->anims[WALKER_ANIM_WALK]->back.from[0] -
                                                      d->anims[WALKER_ANIM_WALK]->start) %
                                truncate_float_to_s32(d->anims[WALKER_ANIM_WALK]->length);
                    } else {
                        frame = truncate_float_to_s32(d->anims[WALKER_ANIM_WALK]->back.span[1] * 2.0f / 3.0f +
                                                      d->anims[WALKER_ANIM_WALK]->back.from[1] -
                                                      d->anims[WALKER_ANIM_WALK]->start) %
                                truncate_float_to_s32(d->anims[WALKER_ANIM_WALK]->length);
                    }
                    {
                        WalkAnim *gait_anim = d->anims[WALKER_ANIM_WALK];
                        float at_frame = (float)frame;
                        int entry = find_nearest_animation_sequence_entry(m->pclass->seqs[gait_anim->id], at_frame);
                        MobyBlendAnimation(m, gait_anim->id, entry, 10);
                        reset_walker_leg_turns((char *)d);
                    }
                    d->gait = WALKER_WALKS;
                } else if (landed_now & (WALKER_LEG_0 | WALKER_LEG_1)) {
                    if (d->flags & WALKER_SHALL_JUMP) {
                        d->flags = (d->flags & (0xFFFF ^ WALKER_SHALL_JUMP)) | WALKER_JUMPS;
                        d->ground_ahead = m->pos.z;
                        if (landed_now & WALKER_LEG_0) {
                            START_GAIT(WALKER_ANIM_JUMP_0, 0, WALKER_JUMPS_OFF_0);
                        } else {
                            START_GAIT(WALKER_ANIM_JUMP_1, 1, WALKER_JUMPS_OFF_1);
                        }
                    } else {
                        ahead[0] = FastCos(yaw) * d->anims[WALKER_ANIM_WALK]->stride * 0.5f;
                        ahead[1] = FastSin(yaw) * d->anims[WALKER_ANIM_WALK]->stride * 0.5f;
                        ahead[2] = 0.0f;
                        if (landed_now & WALKER_LEG_0) {
                            FastVecAdd(ahead, ahead, &d->points[1]);
                        } else {
                            FastVecAdd(ahead, ahead, &d->points[3]);
                        }
                        ahead[2] += 1.0f;
                        d->ground_ahead = probe_ground_height(ahead, 0, 0.5f);
                    }
                }
            }
            if (d->speed < t) {
                d->speed = t;
            }
            break;
        }
        /* One frame, then it stands. */
        case WALKER_STOPS:
            MobyBlendAnimation(m, d->stand_seq, 0, 10);
            reset_walker_leg_turns((char *)d);
            d->gait = WALKER_STANDS;
            break;
        /* Leaves the ground with the speed that brings it to jump_target. Flies at the end of the animation, or gets
           ready to land when it falls already. */
        case WALKER_JUMPS_OFF_0:
            if (landed_now & (WALKER_LEFT_GROUND_0 | WALKER_LEFT_GROUND_1)) {
                float dist = vec_distance_xy(&m->pos, &d->jump_target);
                STUB_printf(walker_jump_distance_debug_format, dist);
                d->rise_speed = get_jump_rise_speed((float *)&m->pos, &d->jump_target, 0, d->speed, -d->gravity);
                d->flags |= WALKER_IN_AIR;
                d->jump_target.f[3] = fast_atan2(d->jump_target.f[0] - m->pos.x, d->jump_target.f[1] - m->pos.y);
            }
            if (get_moby_anim_frame(m) >=
                d->anims[WALKER_ANIM_JUMP_0]->start + d->anims[WALKER_ANIM_JUMP_0]->length - m->anim_speed) {
                MobyBlendAnimation(m, d->air_seq, 0, 10);
                reset_walker_leg_turns((char *)d);
                d->gait = WALKER_FLIES;
            } else if ((d->flags & WALKER_IN_AIR) && d->rise_speed < 0.0f) {
                float t = compute_walker_time_to_landing((char *)m, (char *)d);
                float len = (d->anims[WALKER_ANIM_LAND_0]->back.from[1] - d->anims[WALKER_ANIM_LAND_0]->start) * 2.0f;
                if (t < len + 15.0f) {
                    int blend = truncate_float_to_s32(t - len) >> 1;
                    WalkAnim *gait_anim;
                    int entry;
                    if (blend < 0) {
                        blend = 0;
                    }
                    gait_anim = d->anims[WALKER_ANIM_LAND_0];
                    entry = find_nearest_animation_sequence_entry(m->pclass->seqs[gait_anim->id], 0.0f);
                    MobyBlendAnimation(m, gait_anim->id, entry, blend);
                    reset_walker_leg_turns((char *)d);
                    d->gait = WALKER_LANDS_0;
                }
            }
            break;
        /* As WALKER_JUMPS_OFF_0, for the other leg. */
        case WALKER_JUMPS_OFF_1:
            if (landed_now & (WALKER_LEFT_GROUND_0 | WALKER_LEFT_GROUND_1)) {
                float dist = fast_vec_dist(&m->pos, &d->jump_target);
                STUB_printf(walker_jump_distance_debug_format, dist);
                d->rise_speed = get_jump_rise_speed((float *)&m->pos, &d->jump_target, 0, d->speed, -d->gravity);
                d->flags |= WALKER_IN_AIR;
                d->jump_target.f[3] = fast_atan2(d->jump_target.f[0] - m->pos.x, d->jump_target.f[1] - m->pos.y);
            }
            if (get_moby_anim_frame(m) >=
                d->anims[WALKER_ANIM_JUMP_1]->start + d->anims[WALKER_ANIM_JUMP_1]->length - m->anim_speed) {
                MobyBlendAnimation(m, d->air_seq, 0, 10);
                reset_walker_leg_turns((char *)d);
                d->gait = WALKER_FLIES;
            } else if ((d->flags & WALKER_IN_AIR) && d->rise_speed < 0.0f) {
                float t = compute_walker_time_to_landing((char *)m, (char *)d);
                float len = (d->anims[WALKER_ANIM_LAND_1]->back.from[1] - d->anims[WALKER_ANIM_LAND_1]->start) * 2.0f;
                if (t < len + 15.0f) {
                    int blend = truncate_float_to_s32(t - len) >> 1;
                    WalkAnim *gait_anim;
                    int entry;
                    if (blend < 0) {
                        blend = 0;
                    }
                    gait_anim = d->anims[WALKER_ANIM_LAND_1];
                    entry = find_nearest_animation_sequence_entry(m->pclass->seqs[gait_anim->id], 0.0f);
                    MobyBlendAnimation(m, gait_anim->id, entry, blend);
                    reset_walker_leg_turns((char *)d);
                    d->gait = WALKER_LANDS_1;
                }
            }
            break;
        /* Until it is time for the animation of landing. */
        case WALKER_FLIES:
            if (m->seq == d->air_seq) {
                float t = compute_walker_time_to_landing((char *)m, (char *)d);
                float len = (d->anims[WALKER_ANIM_LAND_0]->back.from[1] - d->anims[WALKER_ANIM_LAND_0]->start) * 2.0f;
                if (t < len + 15.0f) {
                    int blend = truncate_float_to_s32(t - len) >> 1;
                    WalkAnim *gait_anim = d->anims[WALKER_ANIM_LAND_0];
                    int entry = find_nearest_animation_sequence_entry(m->pclass->seqs[gait_anim->id], 0.0f);
                    MobyBlendAnimation(m, gait_anim->id, entry, blend);
                    reset_walker_leg_turns((char *)d);
                    d->gait = WALKER_LANDS_0;
                }
            }
            break;
        /* The speed of the animation is set so that the foot is down when it lands. */
        case WALKER_LANDS_0:
            if (m->seq == d->anims[WALKER_ANIM_LAND_0]->id) {
                float t = compute_walker_time_to_landing((char *)m, (char *)d);
                if (t > 1.0f) {
                    float base = IntToFloat(m->frame) + m->anim_time;
                    t = d->anims[WALKER_ANIM_LAND_0]->back.from[1] + 2.0f - t * 0.5f -
                        d->anims[WALKER_ANIM_LAND_0]->start;
                    if (t < base + 0.1f) {
                        t = base + 0.1f;
                    }
                    m->anim_speed = inv_frame_scale * (t - base);
                } else {
                    float base = IntToFloat(m->frame) + m->anim_time;
                    t = d->anims[WALKER_ANIM_LAND_0]->back.from[1] - d->anims[WALKER_ANIM_LAND_0]->start;
                    if (t < base + 0.1f) {
                        t = base + 0.1f;
                    }
                    m->anim_speed = inv_frame_scale * (t - base);
                    {
                        int landed = WALKER_LANDED_0;
                        int touches = WALKER_LEG_1;
                        d->touches = touches;
                        d->gait = landed;
                    }
                    d->flags &= 0xFFFF ^ WALKER_IN_AIR;
                }
            }
            break;
        /* As WALKER_LANDS_0, for the other leg. */
        case WALKER_LANDS_1:
            if (m->seq == d->anims[WALKER_ANIM_LAND_1]->id) {
                float t = compute_walker_time_to_landing((char *)m, (char *)d);
                if (t > 1.0f) {
                    float base = IntToFloat(m->frame) + m->anim_time;
                    t = d->anims[WALKER_ANIM_LAND_1]->back.from[1] + 2.0f - t * 0.5f -
                        d->anims[WALKER_ANIM_LAND_1]->start;
                    if (t < base + 0.1f) {
                        t = base + 0.1f;
                    }
                    m->anim_speed = inv_frame_scale * (t - base);
                } else {
                    float base = IntToFloat(m->frame) + m->anim_time;
                    t = d->anims[WALKER_ANIM_LAND_1]->back.from[1] - d->anims[WALKER_ANIM_LAND_1]->start;
                    if (t < base + 0.1f) {
                        t = base + 0.1f;
                    }
                    m->anim_speed = inv_frame_scale * (t - base);
                    {
                        int landed = WALKER_LANDED_1;
                        int touches = WALKER_LEG_1;
                        d->touches = touches;
                        d->gait = landed;
                    }
                    d->flags &= 0xFFFF ^ WALKER_IN_AIR;
                }
            }
            break;
        /* Runs on when the foot comes down. */
        case WALKER_LANDED_0:
            if (landed_now & WALKER_LEG_0) {
                int blend = truncate_float_to_s32((d->anims[WALKER_ANIM_RUN]->back.span[0] * 0.25f + 2.0f) /
                                                  (speed / d->anims[WALKER_ANIM_RUN]->speed));
                int frame = truncate_float_to_s32(d->anims[WALKER_ANIM_RUN]->back.from[0] + 1.0f +
                                                  d->anims[WALKER_ANIM_RUN]->back.span[0] * 0.125f -
                                                  d->anims[WALKER_ANIM_RUN]->start) %
                            truncate_float_to_s32(d->anims[WALKER_ANIM_RUN]->length);
                WalkAnim *gait_anim = d->anims[WALKER_ANIM_RUN];
                int entry = find_nearest_animation_sequence_entry(m->pclass->seqs[gait_anim->id], (float)frame);
                MobyBlendAnimation(m, gait_anim->id, entry, blend);
                reset_walker_leg_turns((char *)d);
                d->rise_speed = 0.0f;
                d->gait = WALKER_RUNS;
                d->touches = WALKER_LEG_0;
                d->flags &= 0xFFFF ^ WALKER_JUMPS;
                ahead[0] = FastCos(yaw) * d->anims[WALKER_ANIM_RUN]->stride * 0.5f;
                ahead[1] = FastSin(yaw) * d->anims[WALKER_ANIM_RUN]->stride * 0.5f;
                ahead[2] = 0.0f;
                FastVecAdd(ahead, ahead, &d->points[1]);
                ahead[2] += 1.0f;
                d->ground_ahead = probe_ground_height(ahead, 0, 0.5f);
            }
            break;
        case WALKER_LANDED_1:
            /* BUG (assumed): leg 0 where the case above and START_GAIT would have leg 1, in half of the places. */
            if (landed_now & WALKER_LEG_0) {
                int blend = truncate_float_to_s32((d->anims[WALKER_ANIM_RUN]->back.span[1] * 0.25f + 2.0f) /
                                                  (speed / d->anims[WALKER_ANIM_RUN]->speed));
                int frame = truncate_float_to_s32(d->anims[WALKER_ANIM_RUN]->back.from[1] + 1.0f +
                                                  d->anims[WALKER_ANIM_RUN]->back.span[0] * 0.125f -
                                                  d->anims[WALKER_ANIM_RUN]->start) %
                            truncate_float_to_s32(d->anims[WALKER_ANIM_RUN]->length);
                WalkAnim *gait_anim = d->anims[WALKER_ANIM_RUN];
                int entry = find_nearest_animation_sequence_entry(m->pclass->seqs[gait_anim->id], (float)frame);
                MobyBlendAnimation(m, gait_anim->id, entry, blend);
                reset_walker_leg_turns((char *)d);
                d->rise_speed = 0.0f;
                d->gait = WALKER_RUNS;
                d->touches = WALKER_LEG_0;
                d->flags &= 0xFFFF ^ WALKER_JUMPS;
                ahead[0] = FastCos(yaw) * d->anims[WALKER_ANIM_RUN]->stride * 0.5f;
                ahead[1] = FastSin(yaw) * d->anims[WALKER_ANIM_RUN]->stride * 0.5f;
                ahead[2] = 0.0f;
                FastVecAdd(ahead, ahead, &d->points[1]);
                ahead[2] += 1.0f;
                d->ground_ahead = probe_ground_height(ahead, 0, 0.5f);
            }
            break;
    }
}
LINKER_REMNANT("asm/overlays", func_L00_002A4F50);
