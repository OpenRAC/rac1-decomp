/* The textures of the ground: a copy of build_tfrag_texture_dma (src/game/render/tfragproc.c) in the level programs.
   Written by hand in assembly. Starts at 0x002963D8 (was tfragproc_002963D8.c). */
#include "common.h"
#include "include_asm.h"

/* BuildTfragTextureDma: queues the textures that the visible pieces of the ground need, each large, small or both, as a
   byte for each texture in the scratchpad says. It stops when the memory of the GS is full. */
ASM_FUNC("asm/overlays", func_L00_002963D8);

/* The rest of that function: what it does when the memory is full. */
INCLUDE_ASM("asm/overlays", func_L00_00296620);
