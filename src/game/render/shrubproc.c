/*
 * The shrubs: small objects of a level that nothing collides with (assumed). In assembly; the C around it is in
 * shrubfunc.c.
 *
 * shrubproc.cpp in the original source; text 0x229F00-0x22BEB0. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"

/* ShrubProc: finds the shrubs that can be seen, and writes the packets that draw them. */
ASM_FUNC("asm/handwritten/text", func_00229F00);

/* BuildShrubTextureDma: queues the textures of the shrubs that are drawn. Returns how many bytes. */
ASM_FUNC("asm/handwritten/text", func_0022B648);

/* LightShrubs: works out the light on the shrubs that are drawn. */
ASM_FUNC("asm/handwritten/text", func_0022B8F8);
