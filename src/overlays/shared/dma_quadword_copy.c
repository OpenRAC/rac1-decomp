/* Parts of miscproc.c (src/game/render) in the level programs: the queue of textures, and the wait for a DMA channel.
   Written by hand in assembly. Starts at 0x0024E798 (was miscproc_0024E798.c). */
#include "common.h"
#include "include_asm.h"

/* flush_queued_texture_uploads: writes a transfer for each queued picture and its palette to the packet of the
   frame, so that the GS has them before they are drawn. An entry without a palette sends only the picture. */
ASM_FUNC("asm/overlays", func_L00_0024E798);

/* Not a function of the game: the return of the function above, which jumps here when the queue is empty. */
void miscproc_empty_function(void) {
    __asm__ volatile("nop");
    __asm__ volatile("nop");
}

/* dma_wait_channel_str: waits until a DMA channel has nothing to do. The address of its control register is in $3,
   where only assembly can put it. */
ASM_FUNC("asm/overlays", func_L00_0024EBF8);

/* debug_trap: stops the program in the debugger. Nothing calls it. */
ASM_FUNC("asm/overlays", func_L00_0024EC20);
