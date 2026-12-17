#ifndef PVARS_SUCK_CANNON_H
#define PVARS_SUCK_CANNON_H

#include "structs/moby.h"

/* Moby.state of the Suck Cannon */
enum SuckCannonState {
    CANNON_STARTS = 0,
    CANNON_IS_EMPTY = 1,
    CANNON_WARMS_UP = 2,
    CANNON_SUCKS = 3,
    CANNON_IS_LOADED = 4,
    CANNON_FIRES = 5,
    CANNON_STATE_6 = 6 /* does nothing */
};

/* Its animations */
enum SuckCannonAnim {
    CANNON_ANIM_EMPTY = 1,
    CANNON_ANIM_SUCK = 3,
    CANNON_ANIM_SWALLOW = 4,
    CANNON_ANIM_FIRE = 5,
    CANNON_ANIM_LOADED = 6
};

/* Suck Cannon (item) */
typedef struct SuckCannonVars {
    s32 unused;
    s32 voice; /* 0x04 of its sound, -1 none */
    s32 wait; /* 0x08 frames until it can do the next thing */
    s32 wait_for_release; /* 0x0C 1: the button must come up before it fires */
    Moby *target; /* 0x10 */
    s32 target_timer; /* 0x14 it forgets the target then */
    f32 target_height; /* 0x18 how far above its place to aim */
} SuckCannonVars;

#endif /* PVARS_SUCK_CANNON_H */
