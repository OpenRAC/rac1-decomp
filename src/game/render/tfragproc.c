/*
 * The ground of a level (tfrags, terrain fragments), in assembly. The C around it is in tfragfunc.c.
 *
 * tfragproc.cpp in the original source; text 0x2352C8-0x236958. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"

/* TfragProc: finds the pieces of the ground that can be seen, picks how fine each is, and writes what draws them. */
ASM_FUNC("asm/handwritten/text", func_002352C8);

/* ComputeTfragTextureUsage: which textures those pieces need. */
ASM_FUNC("asm/handwritten/text", func_00235EF0);

/* build_tfrag_texture_dma: queues these textures. Returns how many bytes. */
ASM_FUNC("asm/handwritten/text", func_00236060);

/* LightTfrags: works out the light on these pieces. */
ASM_FUNC("asm/handwritten/text", func_002362B0);
