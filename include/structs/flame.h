#ifndef STRUCTS_FLAME_H
#define STRUCTS_FLAME_H

#include "common.h"

struct PartBase;

#define FLAME_SHOTS 7

/* A flame thrower. Some of its particles are kept here: what those touch gets hit (fire_flame, hit_with_flame). */
typedef struct FlameShots {
    struct PartBase *shot[FLAME_SHOTS]; /* 0x00 0 none */
    s16 spark_timer; /* 0x1C frames to the next spark */
} FlameShots;

#endif /* STRUCTS_FLAME_H */
