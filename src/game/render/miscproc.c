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

/* DmaToSpr(from, count, to): starts to copy `count` times 16 bytes to the place `to` in the scratchpad, and does not
   wait. */
ASM_FUNC("asm/handwritten/text", func_0020C210);

/* DmaToSprSync: waits until that is done. */
ASM_FUNC("asm/handwritten/text", func_0020C230);

/* InitDma: turns the DMA controller on, with nothing left to do on the channels of the VIFs, the GIF, the IPU and the
   scratchpad. */
ASM_FUNC("asm/handwritten/text", func_0020C268);

/* flush_pending_texture_uploads: writes the textures that wait in pending_texture_uploads, and their palettes, into the
   packet at g_render_packet_cursor. The GS gets them when the packet gets there. The list is not made empty here. */
ASM_FUNC("asm/handwritten/text", func_0020C2F8);

/* fast_decompress(packed, to): unpacks WAD data and returns how many bytes that gave. Data that does not start with
   "WAD" stops the game (a trap). It works through the scratchpad, with the two functions after it. */
ASM_FUNC("asm/handwritten/text", func_0020C468);

/* fast_decompress_spr_dma_start: starts to copy the next 8 KB to the other half of the scratchpad. In registers, for
   fast_decompress only. */
ASM_FUNC("asm/handwritten/text", func_0020C738);

/* fast_decompress_spr_dma_wait: waits for that copy. */
ASM_FUNC("asm/handwritten/text", func_0020C758);
