#ifndef STRUCTS_SWARM_H
#define STRUCTS_SWARM_H

#include "common.h"
#include "structs/vector.h"
#include "structs/records.h"

typedef struct {
    s32 count;
    u8 pad4[12];
    Vec4 points[1];
} SwarmPath;

typedef struct {
    s32 point;
    s8 direction;
    u8 pad5[11];
    SwarmPath *path;
    s32 path_id; /* index into D_L08_001B0CB0 */
    u8 pad18[24];
} SwarmPathFollower;

#endif /* STRUCTS_SWARM_H */
