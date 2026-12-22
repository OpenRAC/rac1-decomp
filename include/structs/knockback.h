#ifndef STRUCTS_KNOCKBACK_H
#define STRUCTS_KNOCKBACK_H

#include "common.h"
#include "structs/vector.h"

/* Knockback.phase */
enum KnockbackPhase { KNOCK_RISES = 0, KNOCK_FALLS = 1, KNOCK_ON_GROUND = 2 };

/* Knockback.flags. Many set 0x1 and 0x8 too, which InitKnockback and step_moby_motion do not look at. */
#define KNOCK_BLEND_SLOTS 0x2 /* the pose from which it starts keeps what the anim slots do; else it does not */
#define KNOCK_NO_TURN 0x4 /* it does not turn to `yaw` */
#define KNOCK_STAYS_ON_LEDGE 0x10 /* it does not fly over an edge */
#define KNOCK_DEAD 0x20 /* it has no health left; on the ground it is KNOCK_LOST when it touches a moby */

/* What step_moby_motion returns, added together. */
#define KNOCK_HIT_GROUND 0x1
#define KNOCK_TOUCHES 0x2 /* ground or a wall */
#define KNOCK_NEVER 0x20 /* many callers test it, but it is never returned */
#define KNOCK_ANIM_ENDED 0x40
#define KNOCK_LOST 0x100 /* outside of the level, or KNOCK_DEAD and on the ground at a moby that is no crate */

/* A moby that a hit throws away (InitKnockback starts it, step_moby_motion does a frame). */
typedef struct Knockback {
    Vec4 velocity; /* 0x00 per frame */
    f32 gravity; /* 0x10 per frame per frame */
    f32 drag; /* 0x14 the speed over the ground goes to end_speed, or to 0 on the ground, by this each frame */
    f32 speed; /* 0x18 at the start, over the ground */
    f32 rise_speed; /* 0x1C at the start; it never rises faster */
    s32 radius; /* 0x20 of the ball it is for collisions, in 1024ths */
    s32 flags; /* 0x24 KNOCK_* */
    f32 height; /* 0x28 of the middle of that ball */
    s16 timer; /* 0x2C only set: 300 ticks */
    u8 burns; /* 0x2E 1: the last hit was HIT_ROW_FIRE (not strong fire): flames all over it */
    u8 burn_particles; /* 0x2F on which of its collision shapes, a bit for each; 0 no flames */
    f32 bounce; /* 0x30 off walls: 0 it stops there, 1 it keeps all its speed */
    f32 unk_34; /* 0x34 only set: 0.5 or 1 */
    f32 unk_38; /* 0x38 only set: 0.65 or 1 */
    u8 unk_3C; /* 0x3C only set to 1 */
    u8 unk_3D; /* 0x3D only set: 0, some give 3 */
    s16 phase; /* 0x3E KNOCK_* */
    f32 yaw; /* 0x40 it turns to this: its back to where it goes */
    f32 turn_velocity; /* 0x44 */
    f32 turn_max; /* 0x48 */
    f32 end_speed; /* 0x4C over the ground */
    f32 top_anim_time; /* 0x50 frame of its animation at the top; -1 in one of the two: its speed is left alone */
    f32 land_anim_time; /* 0x54 and when it lands */
    u8 pad_58[4];
    f32 splash; /* 0x5C not 0: it fell in water; counts frames from 1 to 7 */
} Knockback;

#endif /* STRUCTS_KNOCKBACK_H */
