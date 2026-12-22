/*
 * Collision with the level, in assembly: the test of a line, which the rest of the game reaches as coll_line_fix.
 * The collision data of a level is a grid of cells.
 *
 * collproc.cpp in the original source; text 0x1EFD70-0x1F0F30. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/records.h"
#include "structs/misc.h"


/* coll_grid_cell_lookup: finds a cell of the collision grid in three nested tables of (first, count), or 0 when
   there is none. */
ASM_FUNC("asm/handwritten/text", func_001EFD70);

/* coll_line_fix: does the line between two points hit something? What was hit and where is left in globals
   (coll_hit_pos). */
ASM_FUNC("asm/handwritten/text", func_001EFE10);

/* collision_hit_material: the material of what the last test hit. */
ASM_FUNC("asm/handwritten/text", func_001F0F00);
