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

/* ShrubProc: finds the shrubs that can be seen, and writes the packets that draw them: near ones with their model, far
   ones as a flat picture, and both while one fades into the other. Leaves in the scratchpad the numbers of those whose
   light is to be worked out, 0xFFFF after the last, and how near the nearest of each class is. */
ASM_FUNC("asm/handwritten/text", func_00229F00);

/* BuildShrubTextureDma(place in the GS): writes the upload of the textures of the shrubs that are drawn into the
   packet: the half size always, the full size only when one of the class is near. Lists the classes and the places of
   the textures for patch_shrub_gifs. Returns where the textures end in the GS; what is over its 4 MB is left out. */
ASM_FUNC("asm/handwritten/text", func_0022B648);

/* LightShrubs(list): works out the light on the shrubs whose numbers are in the list of ShrubProc: 24 colours for each,
   one for each direction in ShrubClass.normals, from its directional and point lights. */
ASM_FUNC("asm/handwritten/text", func_0022B8F8);
