#ifndef STRUCTS_LEVEL_RAIL_H
#define STRUCTS_LEVEL_RAIL_H

#include "common.h"
#include "structs/spline.h"
#include "structs/vector.h"

/* A rail that the hero can grind on or hang from (level_rails, level_rail_count of them). Our names. */
typedef struct LevelRail {
    Vec4 sphere;           /* 0x00 the ball around all of it: middle, and radius in w */
    struct Spline *spline; /* 0x10 */
    s32 loops;             /* 0x14 its end is also its start */
    u8 pad_18[8];
} LevelRail;
typedef char level_rail_size[(sizeof(LevelRail) == 0x20) ? 1 : -1];

#endif /* STRUCTS_LEVEL_RAIL_H */
