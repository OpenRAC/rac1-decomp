/*
 * Novalis (level 1): the corners of a water layer, in assembly for the vector unit.
 *
 * build_overlay_layer_wave_vertices is called by update_and_draw_scrolling_overlay_layers (elevator_and_birdbot.c). It
 * reads the ScrollLayerVertex list and the uvs of a layer and writes four lists to the scratchpad:
 *   0x70000000  x, y and the height: z[0] * height_mix + z[1] * (1 - height_mix)
 *   0x70001000  uv of the first texture: uv + (u0, v0) + wave * (cos, sin) of the phase
 *   0x70002000  uv of the second texture: uv + (u1, v1) - the same wave
 *   0x70003000  the colour
 * The phase of a corner is ScrollLayer.frame plus 64 times a number from 0 to 255 out of the bits of x + y. So the
 * corners do not all move at the same time.
 */
#include "common.h"
#include "include_asm.h"

ASM_FUNC("asm/overlays", func_L01_002635C8);
