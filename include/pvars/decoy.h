#ifndef PVARS_DECOY_H
#define PVARS_DECOY_H

#include "structs/color_fade.h"
#include "structs/moby.h"
#include "structs/vector.h"

/* Moby.state of a Decoy */
enum DecoyState {
    DECOY_STARTS = 0,
    DECOY_IN_HAND = 1,
    DECOY_FLIES = 2,
    DECOY_STANDS = 3, /* robots attack it */
    DECOY_AT_WALL = 4, /* it was thrown into a wall: for half a second */
    DECOY_FOLDS = 5,
    DECOY_SHRINKS = 6,
    DECOY_STATE_7 = 7 /* starts again; nothing sets it */
};

/* Decoy, normal and gold */
typedef struct DecoyVars {
    ColorFade fade; /* 0x00 */
    Vec4 velocity; /* 0x10 per frame */
    Vec4 landing; /* 0x20 where it will come down */
    Vec4 landing_normal; /* 0x30 the slope there */
    Moby *owner; /* 0x40 the glove */
    s16 timer; /* 0x44 */
    s16 released; /* 0x46 the glove let go: the mark on the ground is no longer needed */
    f32 health; /* 0x48 */
    f32 lean_x; /* 0x4C Moby.rot.x: it leans with the ground */
    f32 lean_y; /* 0x50 the same for Moby.rot.y */
    s32 age; /* 0x54 frames; the oldest one goes when there are too many */
    s32 attacker; /* 0x58 who hit it last */
    s32 attacker_timer; /* 0x5C frames in which that one does not count again */
    f32 push_speed; /* 0x60 the hero walks into it */
    f32 push_fall_speed; /* 0x64 */
    s32 is_pushed; /* 0x68 */
    s16 hit_timer; /* 0x6C frames in which it cannot be hurt */
    u8 hit_once; /* 0x6E 1: a weak hit came, and hit_timer runs for it */
    u8 sound_timer; /* 0x6F */
} DecoyVars;

#endif /* PVARS_DECOY_H */
