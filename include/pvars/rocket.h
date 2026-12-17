#ifndef PVARS_ROCKET_H
#define PVARS_ROCKET_H

#include "structs/moby.h"
#include "structs/vector.h"

/* Rocket of a Blarg elite commando. */
typedef struct RocketVars {
    Vec4A velocity; /* 0x00 per frame */
    s32 sound_played; /* 0x10 the sound when it comes close */
    s32 life; /* 0x14 frames left */
    Moby *owner; /* 0x18 it cannot hit this moby */
} RocketVars;

#endif /* PVARS_ROCKET_H */
