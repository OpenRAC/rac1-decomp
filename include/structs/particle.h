#ifndef STRUCTS_PARTICLE_H
#define STRUCTS_PARTICLE_H

#include "structs/vector.h"

/* The record every particle type starts with (create_part returns one, KillPart frees it).
   The type's own data starts at 0x20; each type reads it through its own view. */
struct PartBase {
    u8 unk_00;     /* 0x00 */
    u8 unk_01;     /* 0x01: 3 for a streak between two points, bit 7 when it is gone (assumed) */
    u8 texture;    /* 0x02: from the type's texture table */
    u8 blend;      /* 0x03: PART_* */
    s32 color;     /* 0x04: RGBA, alpha in the top byte */
    u8 spin;       /* 0x08: rotation as a byte angle */
    u8 unk_09;     /* 0x09: the low half is 4 or 2, and something else above that (not known) */
    s16 timer;     /* 0x0A: ticks left (FastDecTimer) */
    f32 size;      /* 0x0C */
    Vec4 pos;      /* 0x10 */
    u8 data[64];   /* 0x20: the own data of the type */
};
typedef struct PartBase Particle;

/* PartBase.blend */
#define PART_BLENDS 68 /* over what is behind it */
#define PART_ADDS 72 /* it makes that brighter */

#define PART_RGB 0xFFFFFF /* PartBase.color without its alpha */
#define PART_SIZE_ONE 210000.0f /* PartBase.size for a size of 1 */
#define PART_FULL_TURN 255.0f /* PartBase.spin for a whole turn, as most types use it */

#endif /* STRUCTS_PARTICLE_H */
