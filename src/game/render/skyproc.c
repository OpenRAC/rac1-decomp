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

/* SkySpriteProc: draws sparks and stars of the sky. */
ASM_FUNC("asm/handwritten/text", func_0022CEB8);

/* _ssp_load_tex: gives one of their textures a place in the memory of the GS. */
ASM_FUNC("asm/handwritten/text", func_0022D1DC);

/* sky_transform_vertices: moves the corners of a part of a shell to the screen, in the scratchpad. 0: draw this
   part. */
ASM_FUNC("asm/handwritten/text", func_0022D2AC);

/* sky_build_gif_gouraud: the packet of a part that has only colours. */
ASM_FUNC("asm/handwritten/text", func_0022D3F8);

/* sky_build_gif_textured: the packet of a part with a texture. */
ASM_FUNC("asm/handwritten/text", func_0022D520);

/* sky_queue_texture_upload: gives a texture of the sky a place in the memory of the GS and queues it. */
ASM_FUNC("asm/handwritten/text", func_0022D6B4);

/* sky_bsphere_check: can this part be on the screen? */
ASM_FUNC("asm/handwritten/text", func_0022D7E0);
