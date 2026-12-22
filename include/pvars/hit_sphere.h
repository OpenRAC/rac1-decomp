#ifndef PVARS_HIT_SPHERE_H
#define PVARS_HIT_SPHERE_H

#include "common.h"

/* The ball of a hit of Giant Clank: it grows, and hits what it touches. */
typedef struct HitSphereVars {
    f32 growth; /* 0x00 per frame */
    s32 life; /* 0x04 what timer began with; not read */
    s32 timer; /* 0x08 frames left; it fades in the last 40 ticks */
    f32 damage; /* 0x0C */
} HitSphereVars;

#endif /* PVARS_HIT_SPHERE_H */
