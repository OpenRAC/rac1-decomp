/* The liquid of Gaspar and other surfaces with two layers. Starts at 0x0021F9C8 (was drawquad_0021F9C8.c). */
#include "common.h"
#include "include_asm.h"

/* emit_textured_strip_packet(count, points, colours, uvs, uvs_2, clip): as draw_env_overlay_mesh (glint_effects.c), a
   strip of triangles, but it draws the strip a second time with the other places on the texture. */
ASM_FUNC("asm/overlays", func_L01_0021F9C8);
