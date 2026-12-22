/*
 * The parts of the sky, in assembly. The C around it is in skyfunc.c.
 *
 * skyproc.cpp in the original source; text 0x22CEB8-0x22D8C0. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"

/* SkySpriteProc: writes the packets that draw all Sky.stars that are in the picture, and marks which are. One with a
   negative texture is not drawn. */
ASM_FUNC("asm/handwritten/text", func_0022CEB8);

/* _ssp_load_tex: gives one of their textures a place in the memory of the GS and queues it, the first time that it is
   needed. In registers, for SkySpriteProc only. */
ASM_FUNC("asm/handwritten/text", func_0022D1DC);

/* sky_transform_vertices(vertices, out, count): moves the vertices of a part of a shell to the screen, 16 bytes each,
   in the scratchpad: the place, the alpha, and on which sides it is out of the picture. 0: draw this part; if not, all
   are out on the same side. */
ASM_FUNC("asm/handwritten/text", func_0022D2AC);

/* sky_build_gif_gouraud(count, faces, colours, vertices): writes the triangles of a part that has only colours into the
   packet, but not those that are out of the picture. */
ASM_FUNC("asm/handwritten/text", func_0022D3F8);

/* sky_build_gif_textured(count, faces, places in the texture, vertices): the same for a part with textures. The fourth
   byte of a face is the number of its texture. */
ASM_FUNC("asm/handwritten/text", func_0022D520);

/* sky_queue_texture_upload: gives a texture of the sky a place in the memory of the GS and queues it, the first time
   that it is needed. Not a function: the code above jumps here and it jumps back. */
ASM_FUNC("asm/handwritten/text", func_0022D6B4);

/* sky_bsphere_check(parts, count, out): can each part be on the screen? A byte for each, 1 or 0. */
ASM_FUNC("asm/handwritten/text", func_0022D7E0);
