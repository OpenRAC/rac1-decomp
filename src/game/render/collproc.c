/*
 * Collision with the level and with mobys, in assembly: the test of a line (coll_line_fix).
 * The collision data of a level is a grid of cells.
 *
 * collproc.cpp in the original source; text 0x1EFD70-0x1F0F30. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "structs/records.h"
#include "structs/misc.h"


/* coll_grid_cell_lookup: finds a cell of the collision grid in three nested tables of (first, count): z, then y, then
   x. Only for coll_line_fix, as it takes and gives registers of its own: x, y and z of the cell in $1 to $3 (a cell is
   4 units wide), the mesh in $24. $1 is then where the list of the cell starts << 8, and its size in 16 bytes, or 0. */
ASM_FUNC("asm/handwritten/text", func_001EFD70);

/* coll_line_fix(from, to, flags, except, hit): does the line between two points hit something? Returns 1 or 0. The hit
   nearest to `from` is left in the globals that the levels have as a CollisionHit (structs/collision.h; coll_hit_pos is
   its point). The same code as coll_line of the levels, where the rest is told (collision_queries.c). */
ASM_FUNC("asm/handwritten/text", func_001EFE10);

/* collision_hit_material: what sort of ground the last test hit (GROUND_*, enums/ground_type.h). -1 for type 31, and
   when it hit a shape of a moby. */
ASM_FUNC("asm/handwritten/text", func_001F0F00);
