/* A timer in seconds. Batalia, Hoven, Oltanis, Quartu and Fleet have it. Starts at 0x00211A38 (was
   fastfunc_00211A38.c). */
#include "common.h"
#include "include_asm.h"

/* update_float_countdown: takes the time of this frame off the timer. Returns 0 while it still runs, -2 in the frame in
   which it ends, and -1 when it was over already. Written by hand in assembly. */
ASM_FUNC("asm/overlays", func_L08_00211A38);

/* The rest of that function: the timer goes on. */
INCLUDE_ASM("asm/overlays", func_L08_00211A68);
