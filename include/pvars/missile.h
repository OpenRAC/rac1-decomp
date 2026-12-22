#ifndef PVARS_MISSILE_H
#define PVARS_MISSILE_H

#include "structs/moby.h"
#include "structs/vector.h"

/* Moby.command of a missile: the Devastator, Giant Clank, the RYNO, the Visibomb and others. It sets it itself, and
   explodes in the same frame. */
enum MissileCommand {
    MISSILE_FLIES = 0,
    MISSILE_HIT_WALL = 1, /* or its time is over */
    MISSILE_HIT_MOBY = 2
};

/* A missile that follows its target: those of the Devastator and of Giant Clank. */
typedef struct MissileVars {
    Vec4A aim_pos; /* 0x00 where the target was in the last frame, aim_height above its place */
    Moby *owner; /* 0x10 */
    s32 life; /* 0x14 frames left */
    Moby *target; /* 0x18 0 none */
    f32 aim_height; /* 0x1C */
    f32 speed; /* 0x20 per frame; it goes towards full_speed */
    f32 yaw_velocity; /* 0x24 */
    f32 pitch_velocity; /* 0x28 */
    f32 yaw; /* 0x2C */
    f32 pitch; /* 0x30 */
    f32 full_speed; /* 0x34 */
    s32 aims_ahead; /* 0x38 1: it aims at where the target will be */
    s16 carry_timer; /* 0x3C while it runs the missile also moves along with the hero, less and less */
    s16 carry_frames; /* 0x3E what carry_timer began with */
    s32 bounce_count; /* 0x40 of the gold Devastator */
    s32 bounce_timer; /* 0x44 */
    f32 range; /* 0x48 how far from the hero it gets */
} MissileVars;

#endif /* PVARS_MISSILE_H */
