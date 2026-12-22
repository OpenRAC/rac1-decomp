#ifndef STRUCTS_DATA_GAME_RENDER_EFFECTS_H
#define STRUCTS_DATA_GAME_RENDER_EFFECTS_H

#include "common.h"

/* A box in a level with its own fog. It goes over from "negative", at the end where the own x of the box is
   -1, to "positive" at the other end (find_camera_environment_region gives the part, 0 to 1). */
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
