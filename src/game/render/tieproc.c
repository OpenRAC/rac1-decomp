/*
 * The ties, in assembly: the large objects of a level that never move, such as buildings. The C around it is in
 * tiefunc.c.
 *
 * tieproc.cpp in the original source; text 0x236F00-0x238D88. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"

/* TieProc: finds the ties that can be seen, and writes the packets that draw them. */
ASM_FUNC("asm/handwritten/text", func_00236F00);

/* BuildTieTextureDma: queues the textures of the ties that are drawn. Returns how many bytes. */
ASM_FUNC("asm/handwritten/text", func_002383D8);

/* LightTies: works out the light on the ties that are drawn. */
ASM_FUNC("asm/handwritten/text", func_00238688);
