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

/* TieProc: finds the ties that can be seen, and writes the packets that draw them, each in one of the three models of
   its class: the further away, the simpler. Not the classes with TIE_CLASS_HIDDEN. Leaves in the scratchpad the numbers
   of those whose light is to be worked out, 0xFFFF after the last, and how near the nearest of each class is. */
ASM_FUNC("asm/handwritten/text", func_00236F00);

/* BuildTieTextureDma(place in the GS): writes the upload of the textures of the ties that are drawn into the packet:
   the half size always, the full size only when one of the class is near. Lists the classes and the places of the
   textures for PatchTieGifs. Returns where the textures end in the GS; what is over its 4 MB is left out. */
ASM_FUNC("asm/handwritten/text", func_002383D8);

/* LightTies(list): works out the light on the ties whose numbers are in the list of TieProc: 64 colours for each, from
   its own colours, its directional lights and up to four point lights. */
ASM_FUNC("asm/handwritten/text", func_00238688);
