/* Level 07 (Umbris): uncovers a piece of the map at once. See docs/game/umbris.md.
   Starts at 0x00270BE0 (was map_00270BE0.c). */
#include "common.h"
#include "include_asm.h"
#include "structs/map.h"
#include "overlays/shared/map_menu_filters.h"

/* map_menu_state of this level; the name comes from before it was known */
extern MapState umbris_map_menu_state;

#define MAP_ROW_BYTES_SHIFT 6 /* 512 points in a row, 8 in a byte */
#define SQUARE_SHIFT 5 /* a square has 32 points on each side */
#define SQUARES_IN_ROW_SHIFT 4

/* Uncovers the points of a rectangle of the map, as if the hero had been there. taxi_platform.c does it for the place
   of the last scene. KEPT: it also has the square of each point unpacked, which nothing here needs. */
void uncover_map_rectangle(int x, int y0, int width, int height) {
    int y = y0;
    for (; y < y0 + height; y++) {
        int first_square = (y >> SQUARE_SHIFT) << SQUARES_IN_ROW_SHIFT;
        int column;
        for (column = x; column < x + width; column++) {
            unsigned char *hidden = umbris_map_menu_state.hidden + (y << MAP_ROW_BYTES_SHIFT) + column / 8;
            if (*hidden != 0) {
                int bit = 1 << (column & 7);
                if (*hidden & bit) {
                    ensure_menu_cache_entry((column >> SQUARE_SHIFT) + first_square);
                    *hidden = *hidden & ~bit;
                }
            }
        }
    }
}
