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

/* One square of a pool with waves (level_pool_draw_tiles). */
typedef struct PoolTile {
    f32 x, y; /* 0x00 */
    f32 z; /* 0x08 */
    u8 neighbor[8]; /* 0x0C numbers of the tiles next to it, POOL_NO_NEIGHBOR none */
    u32 texture; /* 0x14 */
    u32 second_texture; /* 0x18 drawn over it */
    u8 second_alpha; /* 0x1C 128 is all of it */
    u8 alpha; /* 0x1D */
    u16 blocks; /* 0x1E which blocks of 4 by 4 points are there, one bit for each; 0: the tile is not there */
    f32 scroll[2]; /* 0x20 of the textures, 0 to 1 */
    f32 scroll_speed[2]; /* 0x28 per frame */
    f32 wobble_angle[2]; /* 0x30 of each texture */
    f32 wobble_speed[2]; /* 0x38 */
    f32 wobble; /* 0x40 how far it moves the textures */
    u32 flat_edges; /* 0x44 POOL_FLAT_* */
    u8 pad48[8];
    f32 height[3][POOL_ROWS][POOL_TILE_POINTS]; /* 0x50 how high the water stands: in this step, in the last one, and
                                                    between the two for the picture */
} PoolTile;

typedef char pool_tile_size[(sizeof(PoolTile) == 4496) ? 1 : -1];

/* PoolTile.flat_edges: on this side the waves stay at the height of the pool. */
#define POOL_FLAT_FIRST_ROW 1
#define POOL_FLAT_LAST_COLUMN 2
#define POOL_FLAT_LAST_ROW 4
#define POOL_FLAT_FIRST_COLUMN 8

/* What is where in l00_pool_height_grid_layout and pool_layout. A tile has its place in its middle. */
enum PoolLayout {
    POOL_FIRST_X = 2, /* from there to the first point */
    POOL_FIRST_Y = 3,
    POOL_STEP_X = 4, /* from one point to the next */
    POOL_STEP_Y = 5,
    POOL_WAVE_RATE = 8 /* steps of the waves in a frame, at most 1 */
};

#endif /* STRUCTS_WATER_POOL_H */
