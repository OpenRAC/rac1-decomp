#include "common.h"
#include "core/gs/gparam.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/cdvd/read.h"
#include "core/kernel/libkernl_glue.h"

/*
 * core_text object 0x1224B0-0x122630. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's libgraph: graph008.o (sceGsPutDrawEnv) and graph011.o
 * (sceGsSyncV), back to back. Built with Sony's 2.9-ee (Makefile.sn,
 * EE29_CORE), like the prebuilt libgraph.a.
 */

extern void scePrintf();

extern char gs_draw_env_dma_timeout_message[];

/* Kicks a DMA transfer on the GIF channel (D2 at 0x1000A000), waiting
   for the channel with a timeout. Every register access is volatile. */
int sceGsPutDrawEnv(void *packet) {
    int p = (int)packet;
    unsigned int i;

    i = 0;
    while (*(volatile int *)0x1000A000 & 0x100) {
        if (i++ > 0x1000000) {
            scePrintf(gs_draw_env_dma_timeout_message);
            return -1;
        }
    }
    *(volatile int *)0x1000A020 = (int)(*(long *)packet & 0x7FFF) + 1;
    if ((p & 0x70000000) == 0x70000000) {
        *(volatile int *)0x1000A010 = (p & 0x0FFFFFFF) | 0x80000000;
    } else {
        *(volatile int *)0x1000A010 = p & 0x0FFFFFFF;
    }
    *(volatile int *)0x1000A000 = 0x101;
    return 0;
}


/* Returns the current field, bit 13 of the GS CSR (read directly at
   0x12001000, or through wait_vblank_csr), when the display is
   interlaced, and 1 otherwise. In the second arm the bit is taken from
   the call's result before the interlace test, as retail does. */
int sce_gs_sync_v(void) {
    GsGParam *gp = sceGsGetGParam();
    long csr;

    if (gp->vsync_callback == 0) {
        wait_vblank_start();
        if (gp->interlace != 1) {
            return 1;
        }
        return (*(volatile unsigned long *)0x12001000 >> 13) & 1;
    }
    csr = (wait_vblank_csr() >> 13) & 1;
    if (gp->interlace != 1) {
        return 1;
    }
    return csr;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0012262C);
