#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "core/gs/gs_env.h"
#include "core/gs/gs_regs.h"
#include "structs/dma_regs.h"

/*
 * core_text object 0x122AD8-0x123168. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's libgraph, graph018.o (sceGsExecStoreImage). Built with Sony's
 * 2.9-ee (Makefile.sn, EE29_CORE), like the prebuilt libgraph.a.
 *
 * Offers: reading an image back from video memory. Used by the cutscenes and
 * shared/draw_buffers_and_walker_gait.c.
 */

extern void scePrintf();

typedef int u128_si __attribute__((mode(TI)));
extern char gs_store_image_dma1_timeout_msg[];
extern char gs_store_image_gs_timeout_msg[];
extern char gs_store_image_readback_timeout_msg[];
extern char gs_store_image_vif1_short_msg[];
extern u128_si gs_store_image_vif1_restore_qword;

/* sceGsExecStoreImage: reads the image of SP from the GS into DSTADDR, through VIF1 and the FIFO. */
int sceGsExecStoreImage(GsStoreImage *sp, u128_si *dstaddr) {
    unsigned int cnt = 0;
    int nfull = 0, nrem = 0, nbyte = 0, nrest = 0;
    int w, h, psm, bytes, i, old, n;
    int h2;
    union {
        u128_si q;
        unsigned char c[16];
    } buf;

    w = sp->trxreg.RRW;
    h = sp->trxreg.RRH;
    psm = sp->bitbltbuf.SPSM;
    h2 = 0;
    switch (psm) {
        case PSM_CT32:
        case PSM_Z32:
            bytes = w * h * 4;
            nbyte = bytes & 0xF;
            nfull = (bytes >> 4) & ~7u;
            nrem = (bytes >> 4) & 7;
            if (!nbyte) {
                h2 = h;
                nrest = 0;
            } else {
                h2 = (h + 3) & ~3;
                n = w * h2;
                nrest = (n >> 2) - nfull - nrem - 1;
            }
            break;
        case PSM_CT24:
        case PSM_Z24:
            bytes = w * h * 3;
            nbyte = bytes & 0xF;
            nfull = (bytes >> 4) & ~7u;
            nrem = (bytes >> 4) & 7;
            if (!nbyte) {
                h2 = h;
                nrest = 0;
            } else {
                h2 = (h + 15) & ~15;
                n = w * h2;
                n = ((n * 3) >> 4) - nfull;
                nrest = n - nrem - 1;
            }
            break;
        case PSM_CT16:
        case PSM_CT16S:
        case PSM_Z16:
        case PSM_Z16S:
            bytes = w * h * 2;
            nbyte = bytes & 0xF;
            nrem = (bytes >> 4) & 7;
            nfull = (bytes >> 4) & ~7u;
            if (!nbyte) {
                h2 = h;
                nrest = 0;
            } else {
                h2 = (h + 7) & ~7u;
                n = w * h2;
                nrest = (n >> 3) - nfull - nrem - 1;
            }
            break;
        case PSM_T8:
        case PSM_T8H:
            bytes = w * h;
            nbyte = bytes & 0xF;
            nrem = (bytes >> 4) & 7;
            nfull = (bytes >> 4) & ~7u;
            if (!nbyte) {
                h2 = h;
                nrest = 0;
            } else {
                h2 = (h + 7) & ~7u;
                n = w * h2;
                nrest = (n >> 4) - nfull - nrem - 1;
            }
            break;
        case PSM_T4:
        case PSM_T4HL:
        case PSM_T4HH:
            bytes = (w * h) >> 1;
            nbyte = bytes & 0xF;
            nrem = (bytes >> 4) & 7;
            nfull = (bytes >> 4) & ~7u;
            if (!nbyte) {
                h2 = h;
                nrest = 0;
            } else {
                h2 = (h + 7) & ~7u;
                n = w * h2;
                nrest = (n >> 5) - nfull - nrem - 1;
            }
            break;
    }

    if (nbyte) {
        *(long *)((unsigned int)&sp->trxreg | UNCACHED_SEGMENT) = (long)(int)sp->trxreg.RRW | ((long)h2 << 32);
    }

    while (HW_REG(DMA_VIF1_CONTROL) & DMA_BUSY) {
        if (cnt++ > GS_POLL_MAX) {
            scePrintf(gs_store_image_dma1_timeout_msg);
            return -1;
        }
    }

    old = gs_put_imr(gs_get_imr() | 0x200);
    GS_REG64(GS_CSR) = GS_CSR_FINISH;
    HW_REG(DMA_VIF1_COUNT) = 7;
    if (((unsigned int)sp & 0x70000000) == 0x70000000) {
        HW_REG(DMA_VIF1_ADDRESS) = ((unsigned int)sp & PHYSICAL_ADDRESS) | DMA_FROM_SCRATCHPAD;
    } else {
        HW_REG(DMA_VIF1_ADDRESS) = (unsigned int)sp & PHYSICAL_ADDRESS;
    }
    HW_REG(DMA_VIF1_CONTROL) = DMA_BUSY | DMA_FROM_MEMORY;
    while (HW_REG(DMA_VIF1_CONTROL) & DMA_BUSY) {
        if (cnt++ > GS_POLL_MAX) {
            scePrintf(gs_store_image_dma1_timeout_msg);
            return -1;
        }
    }

    while (!(GS_REG64(GS_CSR) & GS_CSR_FINISH)) {
        if (cnt++ > GS_POLL_MAX) {
            scePrintf(gs_store_image_gs_timeout_msg);
            *(volatile u128_si *)VIF1_FIFO = gs_store_image_vif1_restore_qword;
            return -1;
        }
    }

    HW_REG(VIF1_STATUS) = VIF1_FROM_GS;
    GS_REG64(GS_BUSDIR) = 1;

    if (nfull) {
        HW_REG(DMA_VIF1_COUNT) = nfull;
        if (((unsigned int)dstaddr & 0x70000000) == 0x70000000) {
            HW_REG(DMA_VIF1_ADDRESS) = ((unsigned int)dstaddr & PHYSICAL_ADDRESS) | DMA_FROM_SCRATCHPAD;
        } else {
            HW_REG(DMA_VIF1_ADDRESS) = (unsigned int)dstaddr & PHYSICAL_ADDRESS;
        }
        HW_REG(DMA_VIF1_CONTROL) = DMA_BUSY;
        while (HW_REG(DMA_VIF1_CONTROL) & DMA_BUSY) {
            if (cnt++ > GS_POLL_MAX) {
                scePrintf(gs_store_image_readback_timeout_msg);
                GS_REG64(GS_CSR) = GS_CSR_FLUSH;
                GS_REG64(GS_BUSDIR) = 0;
                HW_REG(GIF_CONTROL) = 1;
                HW_REG(VIF1_RESET) = 1;
                return -1;
            }
        }
    }

    for (i = 0; i < nrem; i++) {
        while (!(HW_REG(VIF1_STATUS) & VIF1_FIFO_COUNT)) {
            if (cnt++ > GS_POLL_MAX) {
                scePrintf(gs_store_image_vif1_short_msg);
                GS_REG64(GS_CSR) = GS_CSR_FLUSH;
                GS_REG64(GS_BUSDIR) = 0;
                HW_REG(GIF_CONTROL) = 1;
                HW_REG(VIF1_RESET) = 1;
                return -1;
            }
        }
        dstaddr[nfull + i] = *(volatile u128_si *)VIF1_FIFO;
    }

    if (nbyte) {
        while (!(HW_REG(VIF1_STATUS) & VIF1_FIFO_COUNT)) {
            if (cnt++ > GS_POLL_MAX) {
                scePrintf(gs_store_image_vif1_short_msg);
                GS_REG64(GS_CSR) = GS_CSR_FLUSH;
                GS_REG64(GS_BUSDIR) = 0;
                HW_REG(GIF_CONTROL) = 1;
                HW_REG(VIF1_RESET) = 1;
                return -1;
            }
        }
        buf.q = *(volatile u128_si *)VIF1_FIFO;
        for (i = 0; i < nbyte; i++) {
            ((unsigned char *)&dstaddr[nfull + nrem])[i] = buf.c[i];
        }
        for (i = 0; i < nrest; i++) {
            while (!(HW_REG(VIF1_STATUS) & VIF1_FIFO_COUNT)) {
                if (cnt++ > GS_POLL_MAX) {
                    scePrintf(gs_store_image_vif1_short_msg);
                    GS_REG64(GS_CSR) = GS_CSR_FLUSH;
                    GS_REG64(GS_BUSDIR) = 0;
                    HW_REG(GIF_CONTROL) = 1;
                    HW_REG(VIF1_RESET) = 1;
                    return -1;
                }
            }
            buf.q = *(volatile u128_si *)VIF1_FIFO;
        }
    }

    HW_REG(VIF1_STATUS) = 0;
    GS_REG64(GS_BUSDIR) = 0;
    gs_put_imr(old);
    {
        u128_si t = gs_store_image_vif1_restore_qword;
        GS_REG64(GS_CSR) = GS_CSR_FINISH;
        *(volatile u128_si *)VIF1_FIFO = t;
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_00123164);
