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

/* TfragProc: finds the pieces of the ground that can be seen, picks how fine each is, and writes what draws them.
   Leaves lists for the three functions after it: the textures of these pieces, and the numbers of those whose light is
   to be worked out, 0xFFFF after the last. */
ASM_FUNC("asm/handwritten/text", func_002352C8);

/* ComputeTfragTextureUsage: which textures those pieces need, and for each if the full size is needed or only the half
   one. Leaves a byte for each in the scratchpad. */
ASM_FUNC("asm/handwritten/text", func_00235EF0);

/* build_tfrag_texture_dma(place in the GS): writes the upload of these textures into the packet, and keeps their places
   for PatchTfragGifs. Returns where they end in the GS; what is over its 4 MB is left out. */
ASM_FUNC("asm/handwritten/text", func_00236060);

/* LightTfrags(list): works out the light on the pieces whose numbers are in the list: the colour of each of their
   corners, from its own colour, the directional lights and up to four point lights. Writes it into the data of the
   piece. */
ASM_FUNC("asm/handwritten/text", func_002362B0);
