#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/gs/gs_env.h"
#include "core/gs/gs_regs.h"
#include "structs/dma_regs.h"
#include "structs/gs_packet.h"

/*
 * core_text object 0x122818-0x122AD8. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's libgraph: graph016.o (sceGsSetDefStoreImage) and graph017.o
 * (sceGsExecLoadImage), back to back. Built with Sony's 2.9-ee
 * (Makefile.sn, EE29_CORE), like the prebuilt libgraph.a.
 *
 * Offers: the packet for reading an image back, and the sending of an image
 * prepared with sceGsSetDefLoadImage.
 */


extern void scePrintf();
typedef int u128_sd __attribute__((mode(TI)));
/* sceGsSetDefStoreImage: fills the packet that reads a W x H image back from the GS at SBP. */
int sceGsSetDefStoreImage(GsStoreImage *sp, short sbp, short sbw, short spsm, short x, short y, short w, short h) {
    sp->vifcode[0] = 0;
    sp->finish = 0;
    sp->vifcode[1] = 0x06008000; /* MSKPATH3: no images from the EE meanwhile */
    sp->vifcode[2] = 0x13000000; /* FLUSHA: wait until the GIF is done */
    sp->vifcode[3] = 0x50000006; /* DIRECT: six quadwords for the GS */
    *(u128_sd *)&sp->giftag = (u128_sd)0;
    sp->giftag.NLOOP = 5;
    sp->giftag.EOP = 1;
    sp->giftag.NREG = 1;
    sp->giftag.REGS0 = GIF_REGS_AD;
    *(unsigned long *)&sp->bitbltbuf = (unsigned long)sbp | ((unsigned long)sbw << 16) | ((unsigned long)spsm << 24);
    sp->bitbltbufaddr = GS_REG_BITBLTBUF;
    sp->trxpos = (unsigned long)x | ((unsigned long)y << 16);
    sp->trxposaddr = GS_REG_TRXPOS;
    *(unsigned long *)&sp->trxreg = (unsigned long)w | ((unsigned long)h << 32);
    sp->trxregaddr = GS_REG_TRXREG;
    sp->finishaddr = GS_REG_FINISH;
    sp->trxdir = 1;
    sp->trxdiraddr = GS_REG_TRXDIR;
    CpuSync();
    return 7;
}

extern void scePrintf(void *);
extern char gs_load_image_dma_timeout_message[];

/* sceGsExecLoadImage: sends PIXELS to the GS. IMAGE is the packet from sceGsSetDefLoadImage. Waits for the GIF's DMA
 * channel, sends the six quadwords of the packet, waits again and sends the pixels; their count of quadwords is in the
 * packet's last tag. An address in the scratchpad gets the DMA's scratchpad bit. Returns -1 after GS_POLL_MAX polls in
 * total. */
int sceGsExecLoadImage(GsLoadImage *image, void *pixels) {
    unsigned int count = 0;

    while (HW_REG(DMA_GIF_CONTROL) & DMA_BUSY) {
        if (count++ > GS_POLL_MAX) {
            scePrintf(gs_load_image_dma_timeout_message);
            return -1;
        }
    }

    HW_REG(DMA_GIF_COUNT) = 6;
    if (((unsigned int)image & 0x70000000) == 0x70000000) {
        HW_REG(DMA_GIF_ADDRESS) = ((unsigned int)image & PHYSICAL_ADDRESS) | DMA_FROM_SCRATCHPAD;
    } else {
        HW_REG(DMA_GIF_ADDRESS) = (unsigned int)image & PHYSICAL_ADDRESS;
    }
    HW_REG(DMA_GIF_CONTROL) = DMA_BUSY | DMA_FROM_MEMORY;

    while (HW_REG(DMA_GIF_CONTROL) & DMA_BUSY) {
        if (count++ > GS_POLL_MAX) {
            scePrintf(gs_load_image_dma_timeout_message);
            return -1;
        }
    }

    HW_REG(DMA_GIF_COUNT) = (unsigned int)image->giftag1.NLOOP;
    if (((unsigned int)pixels & 0x70000000) == 0x70000000) {
        HW_REG(DMA_GIF_ADDRESS) = ((unsigned int)pixels & PHYSICAL_ADDRESS) | DMA_FROM_SCRATCHPAD;
    } else {
        HW_REG(DMA_GIF_ADDRESS) = (unsigned int)pixels & PHYSICAL_ADDRESS;
    }
    HW_REG(DMA_GIF_CONTROL) = DMA_BUSY | DMA_FROM_MEMORY;
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_00122AD4);
