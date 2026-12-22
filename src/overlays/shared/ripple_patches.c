/*
 * Two calls that set the tiles of a pool with waves up (structs/water_pool.h). Starts at 0x002B8C00.
 * water_pool_and_sand_mouse.c moves and draws them. The code of a level that has such water calls both when it starts:
 * Novalis, Rilgar, Umbris, Pokitaru, Hoven and Gemlik.
 */
#include "common.h"
#include "include_asm.h"
#include "structs/water_pool.h"

extern void libc_memset(void *, int, int);

/* Makes the water of `count` tiles flat, and sets how their two textures move. */
void pool_init_tiles(PoolTile *tiles, int count) {
    int i;
    for (i = 0; i < count; i++) {
        int j;
        for (j = 0; j < 3; j++) {
            libc_memset(tiles[i].height[j][0], 0, POOL_TILE_POINTS * POOL_TILE_POINTS * 4);
            libc_memset(tiles[i].height[j][POOL_EDGE_ROW_BEFORE], 0, POOL_TILE_POINTS * 4);
            libc_memset(tiles[i].height[j][POOL_EDGE_COLUMN_BEFORE], 0, POOL_TILE_POINTS * 4);
            libc_memset(tiles[i].height[j][POOL_EDGE_ROW_AFTER], 0, POOL_TILE_POINTS * 4);
            libc_memset(tiles[i].height[j][POOL_EDGE_ROW_AFTER_2], 0, POOL_TILE_POINTS * 4);
            libc_memset(tiles[i].height[j][POOL_EDGE_COLUMN_AFTER], 0, POOL_TILE_POINTS * 4);
            libc_memset(tiles[i].height[j][POOL_EDGE_COLUMN_AFTER_2], 0, POOL_TILE_POINTS * 4);
            libc_memset(tiles[i].height[j][POOL_EDGE_CORNERS], 0, 24);
        }
        tiles[i].wobble_angle[0] = DEG(90);
        tiles[i].wobble_angle[1] = -DEG(90);
        tiles[i].wobble_speed[0] = 0.02f;
        tiles[i].wobble_speed[1] = -0.031f;
        tiles[i].wobble = 0.03f;
        *(int *)&tiles[i].scroll[0] = 0;
        *(int *)&tiles[i].scroll[1] = 0;
        tiles[i].scroll_speed[0] = -0.0016f;
        tiles[i].scroll_speed[1] = -0.0016f;
        tiles[i].flat_edges = 0;
    }
}

extern float pool_layout[]; /* PoolLayout */
extern int truncate_float_to_s32(float);

/* Works out what the drawing code needs of a tile, in 1024ths: the place of its first point, one below the water, and
   its size twice (the 16 bytes that `out` points to). */
void pool_bind_tile(PoolTile *tile, int *out) {
    out[0] = truncate_float_to_s32((tile->x + pool_layout[POOL_FIRST_X]) * 1024.0f);
    out[1] = truncate_float_to_s32((tile->y + pool_layout[POOL_FIRST_Y]) * 1024.0f);
    out[2] = truncate_float_to_s32((tile->z - 1.0f) * 1024.0f);
    ((short *)out)[6] = truncate_float_to_s32(pool_layout[0] * 1024.0f);
    ((short *)out)[7] = truncate_float_to_s32(pool_layout[0] * 1024.0f);
}
