#ifndef STRUCTS_WORLD_QUAD_H
#define STRUCTS_WORLD_QUAD_H

#include "common.h"

/* A picture with four corners, for draw_world_quad. */
typedef struct WorldQuad {
    f32 corner[4][4]; /* 0x00 */
    u32 color[4]; /* 0x40 of each corner: alpha, blue, green, red */
    f32 uv[4][2]; /* 0x50 the place in the texture, 0 to 1 */
    long clamp; /* 0x70 GS_REG_CLAMP */
    long tex0; /* 0x78 from GetEffectTex */
    long tex1; /* 0x80 GS_REG_TEX1 */
    long alpha; /* 0x88 GS_REG_ALPHA */
} WorldQuad;

/* WorldQuad with corners that are structs. Some functions need that for the same code. */
typedef struct QuadCorner {
    f32 f[4];
} __attribute__((aligned(16))) QuadCorner;
typedef struct CornerQuad {
    QuadCorner corner[4];
    u32 color[4];
    f32 uv[4][2];
    u64 clamp;
    u64 tex0;
    u64 tex1;
    u64 alpha;
} CornerQuad;

#endif /* STRUCTS_WORLD_QUAD_H */
