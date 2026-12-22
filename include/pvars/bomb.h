#ifndef PVARS_BOMB_H
#define PVARS_BOMB_H

#include "structs/moby.h"
#include "structs/vector.h"

/* Moby.state of a bomb. */
enum BombState {
    BOMB_IN_HAND = 0,
    BOMB_FLIES = 1,
    BOMB_BLAST = 2 /* what is round it still gets hurt for a moment */
};

#define BOMB_GOES_OFF 1 /* Moby.command: it explodes in this frame */

/* Bomb, the thing that the Bomb Glove throws */
typedef struct BombVars {
    Vec4 velocity; /* 0x00 per frame */
    Vec4 landing; /* 0x10 where it will come down */
    Vec4 landing_normal; /* 0x20 the slope there */
    Vec4 target_pos; /* 0x30 where the target was in the last frame */
    Vec4 target_velocity; /* 0x40 */
    Moby *owner; /* 0x50 the glove */
    s16 fuse; /* 0x54 frames until it goes off by itself */
    s16 released; /* 0x56 the glove let go: the mark on the ground is no longer needed */
    f32 spin_a; /* 0x58 an angle per frame; only written, as the next one */
    f32 spin_b; /* 0x5C */
    Moby *target; /* 0x60 what the throw would hit */
    s32 target_frames; /* 0x64 for how long that has been the same */
    s16 water_frames; /* 0x68 how long it has been under water */
    s16 glow_timer; /* 0x6A for its colour */
    f32 yaw; /* 0x6C the way the hero looks; only written */
} BombVars;

#endif /* PVARS_BOMB_H */
