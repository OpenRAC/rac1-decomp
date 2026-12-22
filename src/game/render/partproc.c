/*
 * The particles, in assembly: getting one, moving all of them, drawing all of them. partupd.c makes one sort of
 * them in C; the other sorts are in the level code.
 *
 * partproc.cpp in the original source; text 0x218928-0x219780. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"

/* create_part: alloc_part_slot with 0 as its second argument, or NULL when there is no room.
   This stays assembly: retail sets the argument with `addi`, and the compiler only writes `addiu`. */
ASM_FUNC("asm/handwritten/text", func_00218928);

/* alloc_part_slot: a free particle, set to zero (assumed), or NULL. */
ASM_FUNC("asm/handwritten/text", func_00218930);

LINKER_REMNANT("asm/remnants/text", func_00218A78);

/* UpdateParts: moves all particles, once a frame. */
ASM_FUNC("asm/handwritten/text", func_00218A80);

/* PartProc: writes the packets that draw the particles. */
ASM_FUNC("asm/handwritten/text", func_00218B10);

/* _part_load_tex: gives a texture of the particles a place in the memory of the GS. */
ASM_FUNC("asm/handwritten/text", func_00219704);

LINKER_REMNANT("asm/remnants/text", func_00219778);
