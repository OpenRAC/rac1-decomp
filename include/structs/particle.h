#ifndef STRUCTS_PARTICLE_H
#define STRUCTS_PARTICLE_H

#include "structs/vector.h"

/* A particle (create_part returns one, KillPart frees it): 64 bytes. The second half is the type's own data; each type
   reads it through its own view. docs/game/effects.md. */
struct PartBase {
    u8 type; /* 0x00: PART_TYPE_* */
    u8 shape; /* 0x01: 0 faces the camera, 1 lies flat, 2 and 3 are a line between two places; bit 5: it was
                 in view when it was last drawn; bit 7: it is gone */
    u8 texture; /* 0x02: from the type's texture table */
    u8 blend; /* 0x03: PART_* */
    s32 color; /* 0x04: RGBA, alpha in the top byte */
    u8 spin; /* 0x08: rotation as a byte angle */
    /* 0x09: where it is drawn: low half, not nearer than this / 4 units; high half, not further than this * 32 units */
    u8 draw_range;
    s16 timer; /* 0x0A: frames left (FastDecTimer) */
    f32 size; /* 0x0C */
    Vec4 pos; /* 0x10 */
    u8 data[32]; /* 0x20: the own data of the type */
};
typedef struct PartBase Particle;

/* PartBase.blend */
#define PART_BLENDS 68 /* over what is behind it */
#define PART_ADDS 72 /* it makes that brighter */

#define PART_RGB 0xFFFFFF /* PartBase.color without its alpha */
#define PART_SIZE_ONE 210000.0f /* PartBase.size for a size of 1 */
#define PART_FULL_TURN 255.0f /* PartBase.spin for a whole turn, as most types use it */

/* A kind of spawn_weather_particle */
enum WeatherKind { WEATHER_SMALL = 0, WEATHER_BIG = 1 /* and fainter */ };

#endif /* STRUCTS_PARTICLE_H */
