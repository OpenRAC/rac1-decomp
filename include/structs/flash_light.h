#ifndef STRUCTS_FLASH_LIGHT_H
#define STRUCTS_FLASH_LIGHT_H

#include "structs/vector.h"

/* A light that flares up and goes out again, for mine_camera_blast. */
typedef struct FlashLight {
    Vec4 offset; /* 0x00 from its place */
    u8 color[16]; /* 0x10 */
    f32 radius_start; /* 0x20 */
    f32 radius_max; /* 0x24 */
    f32 radius_min; /* 0x28 */
    f32 radius_rise; /* 0x2C */
    f32 radius_fall; /* 0x30 */
    u8 pad34[8];
    u8 draw_dist; /* 0x3C */
    u8 unk3D; /* 0x3D */
    u8 unk3E;
    u8 unk3F;
    u16 period_a; /* 0x40 */
    u16 period_b;
    u16 period_c;
    u8 pad46[2];
    u8 unk48; /* 0x48 */
    u8 pad49[7];
} FlashLight;

#endif /* STRUCTS_FLASH_LIGHT_H */
