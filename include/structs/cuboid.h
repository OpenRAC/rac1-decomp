#ifndef STRUCTS_CUBOID_H
#define STRUCTS_CUBOID_H

#include "common.h"
#include "structs/vector.h"

/* A box of the level (level_cuboids), or a place with a direction. */
typedef struct LevelCuboid {
    Vec4 axis[3]; /* 0x00 half of each side */
    Vec4 pos; /* 0x30 of its middle */
    u8 inverse[48]; /* 0x40 from a place in the level to one in the box */
    Vec4 rot; /* 0x70 */
} LevelCuboid;

#endif /* STRUCTS_CUBOID_H */
