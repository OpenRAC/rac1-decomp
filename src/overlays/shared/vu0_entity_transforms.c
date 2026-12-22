/* Helpers of Aridia (level 2) for grids of water and for pictures that change into each other. Written by hand in
   assembly, with VU0. Starts at 0x00250720 (was miscproc_00250720.c). */
#include "common.h"
#include "include_asm.h"

/* textured_grid_transform_cells: moves the corners of a grid to the screen and says which cells can be seen. */
ASM_FUNC("asm/overlays", func_L02_00250720);

/* textured_grid_build_gif_packet: writes the cells that can be seen to the packet of the frame. */
ASM_FUNC("asm/overlays", func_L02_00250A58);

/* vu0_lerp_vertex_table_pairs(out, pixels, palette, pixels_2, palette_2, count, part): mixes two pictures of count
   pixels, with a palette of 256 colours, into one with full colours. The liquid of Gaspar uses it (sky_shells.c).
   BUG: it never reads palette_2: both pictures get the colours of the first palette. */
ASM_FUNC("asm/overlays", func_L02_00250C78);
