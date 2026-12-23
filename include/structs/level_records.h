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

/* A class of the program itself: what a class that is loaded gets. The table is the vtbl record of a level. */
typedef struct ResidentClassDefaults {
    int oclass; /* -1 ends the table */
    int update; /* address of its update function, 0 none */
    void **callbacks;
} ResidentClassDefaults;

/* Which function each type of sound box has. The table is the sndvtbl record of a level. */
typedef struct SoundUpdaterType {
    int type; /* -1: the end */
    int update;
} SoundUpdaterType;

#endif /* STRUCTS_LEVEL_RECORDS_H */
