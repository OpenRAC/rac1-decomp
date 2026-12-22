/* Moves the places on a texture along, for water and other surfaces that flow.
   Starts at 0x00259040 (was miscproc_00259040.c). */
#include "common.h"
#include "include_asm.h"

/* add_uv_scroll_offset(to, from, count, scroll): copies `count` places on a texture (two floats each) and adds the two
   floats at `scroll` to each. `to` and `from` must be on 16 bytes, as it works on two places at once. */
ASM_FUNC("asm/overlays", func_L08_00259040);
