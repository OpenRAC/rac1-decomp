/* A test of the sky for many points at once. Written by hand in assembly, with VU0. Starts at 0x0028D958 (was
   skyproc_0028D958.c). */
#include "common.h"
#include "include_asm.h"

/* sky_point_screen_cull: writes a byte for each ball around a point of the sky: 1 when it can be seen, else 0. The
   points are 32 bytes apart; w is the radius. */
ASM_FUNC("asm/overlays", func_L00_0028D958);

/* The rest of its loop: a ball that is outside of the screen. */
INCLUDE_ASM("asm/overlays", func_L00_0028DA28);
