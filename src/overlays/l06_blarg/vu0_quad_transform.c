/* Level 06 (Blarg Station): draws the strands of the force fields and of the electric fences, written by hand for the
   VU0. See docs/game/blarg_station.md. Starts at 0x00216B38 (was drawquad_00216B38.c). */
#include "common.h"
#include "include_asm.h"

/* blarg_draw_strand_strip(StrandStrip *strip, float matrix[4][4]): draws four strands as bands with a texture, straight
   into the chain for the VU1. Who calls it has set the texture and the blending. StrandStrip is in
   hangar_door_and_gas_vents.c; `points` has point_count points for each strand, one strand after the other, and
   `timers` one timer for each.
   For each strand, from the last one to the first:
   1. Two corners for each point, 0.05 below and 0.05 above it, go through the matrix into the scratchpad. Their place
      in the texture is u_start and u_step more for each point, across the band 0 and 1.
   2. The colour of the whole strand comes from its timer: `color` when that is at fade_ticks, and the nearer it is to
      `life` or to 0 the more of `color_at_ends`.
   3. The chain gets the header, the places in the texture, the colours and the corners, each part filled up to 16
      bytes, and the call of the VU1 program. */
ASM_FUNC("asm/overlays", func_L06_00216B38);
