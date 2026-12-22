#ifndef STRUCTS_LEVEL_RECORDS_H
#define STRUCTS_LEVEL_RECORDS_H

#include "common.h"
#include "structs/vector.h"
#include "structs/records.h"

/* The fog of a level, or the one under water (UpdateFog gives it to the view). */
typedef struct {
    unsigned char r, g, b, pad;
    float near; /* 0x04: 1024 to a unit, as `far` */
    float far;
    float near_intensity; /* 0x0C: 255 is no fog */
    float far_intensity;
} FogPreset;

#endif /* STRUCTS_LEVEL_RECORDS_H */
