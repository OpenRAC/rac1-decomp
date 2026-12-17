#ifndef PVARS_SHIP_SHOT_H
#define PVARS_SHIP_SHOT_H

#include "structs/moby.h"
#include "structs/vector.h"

/* The missile that the hero's jet fires (MOBY_CLASS_FIGHTER_JET_MISSILE) and the shot of a Blarg ship
   (MOBY_CLASS_BLARG_SHIP_SHOT). The shots of other ships start with the same fields. */
typedef struct ShipShotVars {
    Vec4 velocity; /* 0x00 per frame */
    f32 size; /* 0x10 1 at first; it shrinks when the time is over */
    s32 lifetime; /* 0x14 frames */
    s32 timer; /* 0x18 frames left */
    Moby *owner; /* 0x1C it flies through this one */
    union {
        f32 damage; /* 0x20 the shot of a Blarg ship */
        f32 target_pos[3]; /* 0x20 the missile: where its target was in the last frame */
    };
    Moby *target; /* 0x2C */
} ShipShotVars;

#endif /* PVARS_SHIP_SHOT_H */
