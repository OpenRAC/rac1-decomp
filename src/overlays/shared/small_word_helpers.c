/* Small helpers for arrays of words, for the orbit camera: its five values are ORBIT_YAW and the others of
   camera.h. Starts at 0x001EB430 (was stub_001EB430.c). */
#include "common.h"
#include "include_asm.h"
#include "asm_functions/executable.h"

/* Clears five words.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/sdk/debug/001eb0b0.c, FUN_L00_001eb0b0. */
void zero_five_words(s32 *words) {
    words[0] = 0;
    words[1] = 0;
    words[2] = 0;
    words[3] = 0;
    words[4] = 0;
}

/* The rest of that function, which the split of the program counts as one of its own. */
INCLUDE_ASM("asm/overlays", func_L00_001EB438);

/* Clears the fourth word. Nothing calls it. */
void ClearWordIndex3(int *words) {
    words[3] = 0;
}

/* Copies the five values of an orbit camera, turned by YAW: the first one is an angle.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/overlays/shared/sdk/debug/001eb0b0.c, FUN_L00_001eb0c8. */
void copy_five_floats_with_rotation_offset(f32 *to, f32 *from, f32 yaw) {
    to[0] = FastAddRots(from[0], yaw);
    to[1] = from[1];
    to[2] = from[2];
    to[3] = from[3];
    to[4] = from[4];
}
