#ifndef STRUCTS_SKY_H
#define STRUCTS_SKY_H

#include "common.h"
#include "structs/gs.h"

/* A star, or a spark that flies. */
typedef struct SkyStar {
    u8 is_spark; /* 0x00 the levels have more kinds: SKY_STAR_* */
    u8 is_in_view; /* 0x01 1: SkySpriteProc has drawn it; 0 in the files */
    u8 texture; /* 0x02 in Sky.textures; from 128 on it is not drawn */
    u8 flags; /* 0x03 SKY_STAR_ADDS */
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

/* SkyStar.is_spark in the levels (src/overlays/shared/sky_particles.c) */
enum SkyStarKind {
    SKY_STAR_MOVES = 0, /* goes over the sky and blinks */
    SKY_STAR_TWINKLES = 1, /* stands still, and its colour flickers around u.color */
    SKY_STAR_PAIR = 2, /* one of two at the same place: one fades in while the other fades out */
    SKY_STAR_TWINKLES_2 = 3 /* the same as SKY_STAR_TWINKLES */
};

/* SkyStar.flags in all code: the number of GS_BLEND_ADD, so it makes brighter what is behind it (assumed). */
#define SKY_STAR_ADDS 72

/* A part of a shell, with a sphere around it. */
typedef struct SkyPart {
    f32 bounds[4] __attribute__((aligned(16))); /* 0x00 sphere around it */
    s32 data; /* 0x10 */
    s16 vertex_count; /* 0x14 */
    s16 face_count; /* 0x16 */
    s16 vertices; /* 0x18 in data: 8 bytes each, a place in s16 and an alpha */
    s16 colors; /* 0x1A in data: 4 bytes for each vertex: a colour, or its place in the texture */
    s16 faces; /* 0x1C in data: 4 bytes each: the numbers of three vertices, and the texture */
    s16 size; /* 0x1E of data */
} SkyPart;

/* The sky is made of shells around the camera, one inside the other. */
typedef struct SkyShell {
    s32 part_count; /* 0x00 */
    s32 has_no_texture; /* 0x04 only colours */
    f32 turn; /* 0x08 only for DrawSkyShellsScrolling: 10000 is a whole turn */
    u8 pad0C[4];
    SkyPart parts[1]; /* 0x10 */
} SkyShell;

typedef struct Sky {
    s32 unk_00; /* 0x00 0 or a colour (data); nothing reads it */
    s16 is_new; /* 0x04 it was not drawn yet */
    s16 shell_count; /* 0x06 */
    s16 star_count; /* 0x08 */
    s16 star_limit; /* 0x0A 256, or 128, in a sky with stars: as many as there is memory for; not read */
    s16 texture_count; /* 0x0C */
    s16 used_texture_count; /* 0x0E of used_textures; not read */
    EffectTexture *textures; /* 0x10 */
    u8 *texture_data; /* 0x14 the images and palettes of `textures`; not read here */
    u8 *used_textures; /* 0x18 numbers of textures (assumed); not read */
    SkyStar *stars; /* 0x1C 0: none */
    SkyShell *shells[1]; /* 0x20 */
} Sky;

#endif /* STRUCTS_SKY_H */
