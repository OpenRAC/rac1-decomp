#ifndef STRUCTS_WATER_LOOK_H
#define STRUCTS_WATER_LOOK_H

#include "common.h"

/* How the water pools of a level look (structs/water_pool.h). Its first part is what enum PoolLayout says. */
typedef struct WaterLook {
    f32 tile_width; /* 0x00 */
    f32 tile_height; /* 0x04 */
    f32 first_x; /* 0x08 from the middle of a tile to its first point */
    f32 first_y; /* 0x0C */
    f32 step_x; /* 0x10 from one point to the next */
    f32 step_y; /* 0x14 */
    f32 mirror_scale; /* 0x18 how much of the picture of the surroundings is used: 1 up to its edge; 0.9 */
    f32 damp_above; /* 0x1C 0.16: only waves of this height or more get smaller with time */
    f32 wave_rate; /* 0x20 steps of the waves in a frame */
    f32 pad_24; /* 0x24 */
    s32 texture; /* 0x28 */
    s32 second_texture; /* 0x2C drawn over it */
    f32 light_x; /* 0x30 which way the light falls */
    f32 light_y; /* 0x34 */
    f32 light_z; /* 0x38 */
    u8 second_alpha; /* 0x3C of PoolTile */
    u8 alpha; /* 0x3D */
} WaterLook;

#define WATER_TILE_SIZE 16.0f

#endif /* STRUCTS_WATER_LOOK_H */
