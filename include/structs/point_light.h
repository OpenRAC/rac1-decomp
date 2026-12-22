#ifndef STRUCTS_POINT_LIGHT_H
#define STRUCTS_POINT_LIGHT_H

#include "structs/vector.h"

/* A light at a place in the level (level_point_lights). */
typedef struct PointLight {
    f32 red; /* 0x00 1 is full */
    f32 green;
    f32 blue;
    f32 pad0C;
    Vec4A pos; /* 0x10 w is how far it shines */
} PointLight;

/* What a point light shines on: the numbers of the ties, the pieces of the ground and the shrubs. */
typedef struct PointLightTargets {
    s16 first_tie; /* 0x00 in `targets` */
    s16 tie_count;
    s16 first_shrub;
    s16 shrub_count;
    s16 first_tfrag; /* 0x08 */
    s16 tfrag_count;
    s16 *targets; /* 0x0C */
    s32 state; /* 0x10 enum PointLightState */
    u8 pad14[12];
    Vec4A pos; /* 0x20 where it was when the list was made */
} PointLightTargets;

enum PointLightState { POINT_LIGHT_OFF = 0, POINT_LIGHT_NEW = 1, POINT_LIGHT_ON = 2 };

#endif /* STRUCTS_POINT_LIGHT_H */
