#ifndef PVARS_SPATIAL_TRIGGER_H
#define PVARS_SPATIAL_TRIGGER_H

#include "common.h"

/* Variables of a spatial trigger (class 258), all from the level. The hero or the camera is inside when it is in one of
   its places: near the trigger, in the outline of a path, or in a volume. */
typedef struct SpatialTriggerVars {
    s32 path; /* 0x00 number of a path that goes round the place, -1 none */
    f32 radius; /* 0x04 round the trigger itself, 0 or below none */
    s32 volumes[6]; /* 0x08 numbers of cuboids, -1 none */
    s32 groups[12]; /* 0x20 groups of mobys that it switches, -1 none */
    s32 mobys[11]; /* 0x50 single mobys that it switches, -1 none */
    /* What it switches: 1 is on inside and off outside, -1 the other way round, 0 leaves it. */
    s8 updates; /* 0x7C they run */
    s8 shows; /* 0x7D they are drawn */
    s8 by_camera; /* 0x7E not 0: tests the camera, not the hero */
    s8 collides; /* 0x7F */
} SpatialTriggerVars;
typedef char spatial_trigger_vars_size[(sizeof(SpatialTriggerVars) == 0x80) ? 1 : -1];

/* Moby.state */
enum SpatialTriggerState { SPATIAL_TRIGGER_STARTS = 0, SPATIAL_TRIGGER_OUTSIDE = 1, SPATIAL_TRIGGER_INSIDE = 2 };

/* Classes that a trigger never hides: the water plate (902), pool tiles of Gemlik (1263 and 1393), and 942, whose
   object is not known. They draw their own surface (assumed). Those of TRIGGER_KEEPS_RUNNING are not stopped either
   when the target is outside. With updates -1 the trigger stops them inside all the same. */
#define TRIGGER_KEEPS_SHOWN(oclass) ((oclass) == 902 || (oclass) == 942 || (oclass) == 1263 || (oclass) == 1393)
#define TRIGGER_KEEPS_RUNNING(oclass) ((oclass) == 902 || (oclass) == 942 || (oclass) == 1263)

#endif /* PVARS_SPATIAL_TRIGGER_H */
