/* The waves of the water of Novalis (level 1): the pools of water_pool_and_sand_mouse.c in this folder, where the tiles
   of a pool and their heights are explained. Written by hand in assembly, with VU0. Starts at 0x00262BB0 (was
   miscproc_00262BB0.c). */
#include "common.h"
#include "include_asm.h"

/* novalis_debug_trap: stops the program in the debugger. Nothing calls it. */
ASM_FUNC("asm/overlays", func_L01_00262BB0);

/* ripple_heights_to_scratchpad: copies the heights of a tile to the scratchpad, with a border of those next
   to it around them. */
ASM_FUNC("asm/overlays", func_L01_00262BC0);

/* ripple_lerp_buffers: mixes two tables of heights, for the time between two steps. */
ASM_FUNC("asm/overlays", func_L01_00262D28);

/* ripple_shade_vertices: gives each point of a tile its light and its place in the texture that mirrors the
   surroundings, from the slope of the water there. */
ASM_FUNC("asm/overlays", func_L01_00262DA8);

/* ripple_patch_step: moves the waves of a tile one step on: a quarter of the sum of the eight points around, less the
   height before. Where that is WaterLook.damp_above or more it gets a sixteenth smaller, so that high waves die out.
   Then the tiles next to it get its edge as their border. */
ASM_FUNC("asm/overlays", func_L01_00262FE8);

/* ripple_emit_sub_block: writes a block of a tile to the packet of the frame. */
ASM_FUNC("asm/overlays", func_L01_00263338);
