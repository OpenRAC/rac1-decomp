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

#endif /* STRUCTS_POINT_LIGHT_H */
