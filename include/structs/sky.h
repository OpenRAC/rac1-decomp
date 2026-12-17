#ifndef STRUCTS_SKY_H
#define STRUCTS_SKY_H

#include "common.h"
#include "structs/gs.h"

/* A star, or a spark that flies. */
typedef struct SkyStar {
    u8 is_spark; /* 0x00 */
    u8 unk01;
    u8 texture; /* 0x02 in Sky.textures */
    u8 flags; /* 0x03 */
    u32 color; /* 0x04 */
    f32 angle; /* 0x08 */
    union {
        struct {
            s16 yaw;
            s16 pitch;
        } place; /* of a star */
        u32 color; /* of a spark: it changes a bit in each frame */
    } u; /* 0x0C */
    f32 pos[3]; /* 0x10 */
    f32 size; /* 0x1C */
} SkyStar;

/* A part of a shell: what is drawn with one texture. */
typedef struct SkyPart {
    f32 bounds[4] __attribute__((aligned(16))); /* 0x00 sphere around it */
    s32 data; /* 0x10 */
    s16 vertex_count; /* 0x14 */
    s16 face_count; /* 0x16 */
    s16 vertices; /* 0x18 in data */
    s16 faces; /* 0x1A in data (assumed) */
    s16 corners; /* 0x1C in data: the colours, and the places in the texture (assumed) */
    s16 size; /* 0x1E of data */
} SkyPart;

/* The sky is made of shells around the level, one inside the other. */
typedef struct SkyShell {
    s32 part_count; /* 0x00 */
    s32 has_no_texture; /* 0x04 only colours */
    f32 turn; /* 0x08 */
    u8 pad0C[4];
    SkyPart parts[1]; /* 0x10 */
} SkyShell;

typedef struct Sky {
    s32 unk00;
    s16 is_new; /* 0x04 it was not drawn yet */
    s16 shell_count; /* 0x06 */
    s16 star_count; /* 0x08 */
    s16 unk0A;
    s16 texture_count; /* 0x0C */
    s16 unk0E;
    EffectTexture *textures; /* 0x10 */
    u8 *unk14;
    u8 *unk18;
    SkyStar *stars; /* 0x1C 0: none */
    SkyShell *shells[1]; /* 0x20 */
} Sky;

#endif /* STRUCTS_SKY_H */
