#include "common.h"
#include "core/gs/gparam.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/cdvd/read.h"
#include "core/kernel/libkernl_glue.h"
#include "core/gs/gs_regs.h"
#include "structs/dma_regs.h"

/*
 * core_text object 0x1224B0-0x122630. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's libgraph: graph008.o (sceGsPutDrawEnv) and graph011.o
 * (sceGsSyncV), back to back. Built with Sony's 2.9-ee (Makefile.sn,
 * EE29_CORE), like the prebuilt libgraph.a.
 *
 * Offers: sending the drawing settings (render/framebuf.c), and waiting for the
 * next V-sync, which the main loop, the loaders and the cutscenes do.
 */

extern void scePrintf();

extern char gs_draw_env_dma_timeout_message[];

/* sceGsPutDrawEnv: sends the drawing settings in PACKET to the GS on the GIF's DMA channel. -1 when the
   channel does not become free in time. */
int sceGsPutDrawEnv(void *packet) {
    int p = (int)packet;
    unsigned int i;

    i = 0;
    while (HW_REG(DMA_GIF_CONTROL) & DMA_BUSY) {
        if (i++ > GS_POLL_MAX) {
            scePrintf(gs_draw_env_dma_timeout_message);
            return -1;
        }
    }
    HW_REG(DMA_GIF_COUNT) = (int)(*(long *)packet & GIF_TAG_COUNT) + 1;
    if ((p & 0x70000000) == 0x70000000) {
        HW_REG(DMA_GIF_ADDRESS) = (p & PHYSICAL_ADDRESS) | DMA_FROM_SCRATCHPAD;
    } else {
        HW_REG(DMA_GIF_ADDRESS) = p & PHYSICAL_ADDRESS;
    }
    HW_REG(DMA_GIF_CONTROL) = DMA_BUSY | DMA_FROM_MEMORY;
    return 0;
}


/* sceGsSyncV: waits for the next V-sync. Returns the field (bit 13 of the GS CSR) when the display is interlaced, and
   1 otherwise. With a V-sync callback installed it waits through the kernel, which also gives the CSR. */
int sce_gs_sync_v(void) {
    GsGParam *gp = sceGsGetGParam();
    long csr;

    if (gp->vsync_callback == 0) {
        wait_vblank_start();
        if (gp->interlace != 1) {
            return 1;
        }
        return (GS_REG64(GS_CSR) >> GS_CSR_FIELD_SHIFT) & 1;
    }
    csr = (wait_vblank_csr() >> GS_CSR_FIELD_SHIFT) & 1;
    if (gp->interlace != 1) {
        return 1;
    }
    return csr;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0012262C);
