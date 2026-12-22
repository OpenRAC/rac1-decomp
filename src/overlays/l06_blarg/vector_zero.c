/* Level 06 (Blarg Station): one more vector function, written by hand for the VU0.
   Starts at 0x002172B0 (was fastfunc_002172B0.c). */
#include "common.h"
#include "include_asm.h"

/* set_vec_to_origin_point(Vec4 *out): out = 0, 0, 0, 1. The force fields and the electric fences start the points of
   their strands with it. clear_u64_value makes all four 0. */
ASM_FUNC("asm/overlays", func_L06_002172B0);
