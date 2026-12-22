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

/* create_part(type): alloc_part_slot with 0 as its second argument, or NULL when there is no room.
   This stays assembly: retail sets the argument with `addi`, and the compiler only writes `addiu`. */
ASM_FUNC("asm/handwritten/text", func_00218928);

/* alloc_part_slot(type, 0): the first free one of the 2048 particles, with its type set, or NULL. The second argument
   is not used: the code for it, that takes from the end, cannot be reached.
   BUG: it sets only the first 32 bytes to zero, as it writes three times to the same 16. The own data of the type is
   still that of the particle before. */
ASM_FUNC("asm/handwritten/text", func_00218930);

LINKER_REMNANT("asm/remnants/text", func_00218A78);

/* UpdateParts: once a frame, calls the update function of its type for each particle that is not gone. */
ASM_FUNC("asm/handwritten/text", func_00218A80);

/* PartProc: writes the packets that draw the particles that are in the picture and within their draw_range, the
   furthest first. Queues their textures. Bit 5 of `shape` says after it if a particle was drawn. */
ASM_FUNC("asm/handwritten/text", func_00218B10);

/* _part_load_tex: gives a texture of the particles, 32 by 32, a place in the memory of the GS and queues its upload. In
   registers, for PartProc only. */
ASM_FUNC("asm/handwritten/text", func_00219704);

LINKER_REMNANT("asm/remnants/text", func_00219778);
