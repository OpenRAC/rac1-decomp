/* No code: here the original program only has fill bytes (0xCD) between the end of one function and the next
   multiple of 16. The table in tools/overlay_boundary_fixes.py lists the places. Starts at 0x00216EE4 (was
   drawquad_00216EE4.c). */
#include "common.h"
#include "include_asm.h"
