#ifndef PVARS_DOOM_BALL_H
#define PVARS_DOOM_BALL_H

#include "structs/moby.h"
#include "structs/vector.h"

/* Moby.state of the ball that the Glove of Doom throws. */
enum DoomBallState {
    DOOM_BALL_STARTS = 0,
    DOOM_BALL_IN_HAND = 1,
    DOOM_BALL_FLIES = 2,
    DOOM_BALL_OPENS = 3, /* the Doom Bots come out */
    DOOM_BALL_FADES = 4,
    DOOM_BALL_STATE_5 = 5 /* starts again; nothing sets it */
};

/* Doom Bot spawner: the ball that the Glove of Doom throws */
typedef struct DoomBallVars {
    Vec4 velocity; /* 0x00 per frame */
    Vec4 landing; /* 0x10 where it will come down */
    Vec4 landing_normal; /* 0x20 the slope there */
    Moby *owner; /* 0x30 the glove */
    s32 spark_timer; /* 0x34 */
    s16 timer; /* 0x38 flying: how long it has been lying still; open: frames until the next bot */
    s16 released; /* 0x3A the glove let go: the mark on the ground is no longer needed */
    s32 bot_count; /* 0x3C */
} DoomBallVars;

#define DOOM_BALL_GRAVITY 9.0f

#endif /* PVARS_DOOM_BALL_H */
