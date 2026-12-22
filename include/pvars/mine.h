#ifndef PVARS_MINE_H
#define PVARS_MINE_H

#include "structs/moby.h"
#include "structs/vector.h"

/* Bits of Moby.state of a mine; 0 it is still in the hand. */
enum MineState {
    MINE_THROWN = 1,
    MINE_ARMED = 2, /* looks for something to go after */
    MINE_RESTS = 4, /* lies on the ground */
    MINE_CHASES = 16
};

#define MINE_GOES_OFF 1 /* Moby.command: it explodes in this frame */

/* Mine, the thing that the Mine Glove throws */
typedef struct MineVars {
    Vec4 velocity; /* 0x00 per frame */
    Vec4 landing; /* 0x10 where it will come down */
    Vec4 landing_normal; /* 0x20 the slope there */
    Moby *owner; /* 0x30 the glove */
    s16 arm_timer; /* 0x34 frames until it is armed */
    s16 released; /* 0x36 the glove let go: the mark on the ground is no longer needed */
    f32 spin_a; /* 0x38 an angle per frame; only written, as the next one */
    f32 spin_b; /* 0x3C */
    f32 chase_speed; /* 0x40 per frame */
    u8 pad44[4];
    s32 hop_timer; /* 0x48 */
    Moby *carrier; /* 0x4C the moving ground that it lies on, 0 none */
    s16 under_water; /* 0x50 */
    s16 hop; /* 0x52 the hop before it chases: 1 up, 2 down, 0 over */
    Moby *target; /* 0x54 what it chases */
    s32 chase_frames; /* 0x58 it goes off after these */
    s32 spawn_frame; /* 0x5C -1: it must go, there are too many */
    f32 sway_phase_a; /* 0x60 */
    f32 sway_phase_b; /* 0x64 */
    s32 voice; /* 0x68 the sound of the chase, -1 none */
    f32 bob_height; /* 0x6C it goes up and down this much */
    f32 bob_phase; /* 0x70 */
    s32 bob_start; /* 0x74 frame in which that began */
    Moby *taunter; /* 0x78 the Taunter that calls it: it sees further */
} MineVars;

/* What the thing that is thrown may come down on (predict_mine_impact, predict_throw_landing). */
enum PredictMode {
    PREDICT_MOVING_GROUND = 0, /* only a moby that moves as ground; the speed of the hero's own ground does not count */
    PREDICT_ANY = 1,
    PREDICT_HIDE_ON_MOVING_GROUND = 2 /* as ANY, but there the mark does not show */
};

#endif /* PVARS_MINE_H */
