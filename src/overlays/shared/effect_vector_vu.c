/* The reflection of the surroundings on smooth surfaces. Starts at 0x002677B4 (was miscproc_002677B4.c). */
#include "common.h"
#include "include_asm.h"

/* compute_reflection_env_uvs(count, points, normals, uvs): for each point of a surface the place on a texture that
   shows the surroundings. The line from the point to the camera is mirrored at the normal, and x and y of the result
   give the place. Points and normals are three floats each. */
ASM_FUNC("asm/overlays", func_L12_002677B4);
