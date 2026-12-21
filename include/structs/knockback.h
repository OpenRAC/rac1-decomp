#ifndef STRUCTS_KNOCKBACK_H
#define STRUCTS_KNOCKBACK_H

#include "common.h"
#include "structs/vector.h"

/* Knockback.phase */
enum KnockbackPhase { KNOCK_RISES = 0, KNOCK_FALLS = 1, KNOCK_ON_GROUND = 2 };

/* Knockback.flags */
#define KNOCK_BLEND_SLOTS 0x2 /* as BLEND_WITH_SLOTS of blend_moby_animation_ex, when it starts */
#define KNOCK_NO_TURN 0x4 /* it does not turn to `yaw` */
#define KNOCK_STAYS_ON_LEDGE 0x10 /* it does not fly over an edge */
#define KNOCK_DEAD 0x20 /* it goes through other mobys */

/* What step_moby_motion returns, added together. */
#define KNOCK_HIT_GROUND 0x1
#define KNOCK_TOUCHES 0x2 /* ground or a wall */
#define KNOCK_ANIM_ENDED 0x40
#define KNOCK_LOST 0x100 /* outside of the level (assumed: also when it is dead and lies on another moby) */

/* A moby that a hit throws away (InitKnockback starts it, step_moby_motion does a frame). */
typedef struct Knockback {
    Vec4 velocity; /* 0x00 per frame */
    f32 gravity; /* 0x10 */
    f32 drag; /* 0x14 the speed over the ground goes down by this */
    f32 speed; /* 0x18 at the start, over the ground */
    f32 rise_speed; /* 0x1C at the start */
    s32 radius; /* 0x20 of the ball it is for collisions, in 1024ths */
    s32 flags; /* 0x24 KNOCK_* */
    f32 height; /* 0x28 of the middle of that ball */
    s16 timer; /* 0x2C */
    u8 burns; /* 0x2E 1: the last hit was fire, and it leaves particles */
    u8 burn_particles; /* 0x2F which ones, 0 none */
    f32 bounce; /* 0x30 off walls */
    f32 unk_34; /* 0x34 */
    f32 unk_38;
    u8 unk_3C;
    u8 unk_3D;
    s16 phase; /* 0x3E KNOCK_* */
    f32 yaw; /* 0x40 it turns to this: its back to where it goes */
    f32 turn_velocity; /* 0x44 */
    f32 turn_max; /* 0x48 */
    f32 end_speed; /* 0x4C over the ground */
    f32 top_anim_time; /* 0x50 where its animation must be at the top, -1 does not matter */
    f32 land_anim_time; /* 0x54 and when it lands */
    u8 pad_58[4];
    f32 splash; /* 0x5C not 0: it fell in water */
} Knockback;

#endif /* STRUCTS_KNOCKBACK_H */
