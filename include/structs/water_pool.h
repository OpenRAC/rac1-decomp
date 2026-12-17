#ifndef STRUCTS_WATER_POOL_H
#define STRUCTS_WATER_POOL_H

#include "common.h"

#define POOL_TILE_POINTS 16 /* points along each side of a tile */
#define POOL_NO_NEIGHBOR 255

/* The eight tiles round a tile (PoolTile.neighbor). Rows go up with y, columns with x. */
enum PoolNeighbor {
    POOL_ROW_BEFORE = 0,
    POOL_COLUMN_BEFORE = 1,
    POOL_ROW_AFTER = 2,
    POOL_COLUMN_AFTER = 3,
    POOL_CORNER_BEFORE = 4,
    POOL_CORNER_ROW_BEFORE = 5, /* the row before, the column after */
    POOL_CORNER_COLUMN_BEFORE = 6,
    POOL_CORNER_AFTER = 7
};

/* PoolTile.height: behind its own 16 rows a tile keeps copies of the points of its neighbours that touch it. */
enum PoolEdgeRow {
    POOL_EDGE_ROW_BEFORE = 16,
    POOL_EDGE_COLUMN_BEFORE = 17,
    POOL_EDGE_ROW_AFTER = 18,
    POOL_EDGE_COLUMN_AFTER = 19,
    POOL_EDGE_ROW_AFTER_2 = 20,
    POOL_EDGE_COLUMN_AFTER_2 = 21,
    POOL_EDGE_CORNERS = 22,
    POOL_ROWS = 23
};

/* One square of a pool with waves (water_patches). */
typedef struct PoolTile {
    f32 x, y; /* 0x00 */
    f32 z; /* 0x08 */
    u8 neighbor[8]; /* 0x0C numbers of the tiles next to it, POOL_NO_NEIGHBOR none */
    u8 pad14[60];
    f32 height[2][POOL_ROWS][POOL_TILE_POINTS]; /* 0x50 how high the water stands, in this frame and in the last one */
    u8 padBD0[1472];
} PoolTile;

#endif /* STRUCTS_WATER_POOL_H */
