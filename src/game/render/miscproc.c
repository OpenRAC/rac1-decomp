/*
 * Copies through the DMA controller, and unpacking. In assembly.
 *
 * miscproc.cpp in the original source; text 0x20C210-0x20C7A0. Name and boundary from the NTSC split of this game,
 * mapped to PAL by matching function sizes (docs/history/decomp-progress.md). Compiled as C for now.
 */
#include "common.h"
#include "callees.h"
#include "structs/records.h"
#include "structs/misc.h"

/* All of this file was written by hand in assembly: it uses the register that a compiler leaves to the assembler, and
   fills caches and registers in ways that C has no words for. */

/* DmaToSpr: starts to copy memory to the scratchpad. */
ASM_FUNC("asm/handwritten/text", func_0020C210);

/* DmaToSprSync: waits for that. */
ASM_FUNC("asm/handwritten/text", func_0020C230);

/* InitDma: sets the DMA controller up. */
ASM_FUNC("asm/handwritten/text", func_0020C268);

/* flush_pending_texture_uploads: sends the textures that are waiting to the memory of the GS. */
ASM_FUNC("asm/handwritten/text", func_0020C2F8);

/* fast_decompress: unpacks WAD data and returns how many packed bytes were used. It works through the scratchpad,
   with the two functions after it. */
ASM_FUNC("asm/handwritten/text", func_0020C468);

/* fast_decompress_spr_dma_start: starts to copy the next 8 KB to one half of the scratchpad. */
ASM_FUNC("asm/handwritten/text", func_0020C738);

/* fast_decompress_spr_dma_wait: waits for that copy (assumed from the name). */
ASM_FUNC("asm/handwritten/text", func_0020C758);
