#ifndef STRUCTS_DATA_GAME_RENDER_EFFECTS_H
#define STRUCTS_DATA_GAME_RENDER_EFFECTS_H

#include "common.h"

/* A box in a level with its own fog. "negative" is the side where the fog begins, "positive" the other one
   (assumed). */
struct CameraEnvironmentRegion {
    u8 pad0[80];
    s32 flags; /* 0x50 */
    s32 negative_color;
    s32 positive_color;
    f32 negative_near; /* 0x5C in units of the level */
    f32 negative_near_fog; /* 1 is all fog */
    f32 negative_far;
    f32 negative_far_fog;
    f32 positive_near;
    f32 positive_near_fog;
    f32 positive_far;
    f32 positive_far_fog;
    u8 pad7C[4];
};

#endif /* STRUCTS_DATA_GAME_RENDER_EFFECTS_H */
