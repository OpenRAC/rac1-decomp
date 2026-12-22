#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/gs/gs_env.h"
#include "core/gs/gs_regs.h"
#include "structs/gs_packet.h"

/*
 * core_text object 0x122630-0x122818. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's libgraph, graph015.o (sceGsSetDefLoadImage). Built with Sony's
 * 2.9-ee (Makefile.sn, EE29_CORE), like the prebuilt libgraph.a.
 *
 * Offers: the packet that sends an image from memory to the GS. Used by the
 * loaders, the pause menu, the cutscenes and the level start.
 */

extern void scePrintf(void *);
extern char gs_load_image_too_big_msg[];

typedef int u128_li __attribute__((mode(TI)));
/* sceGsSetDefLoadImage: fills the DMA packet that sends a W x H image to the GS at DBP; the size depends on the pixel
   format. */
int sceGsSetDefLoadImage(GsLoadImage *lp, short dbp, short dbw, short dpsm, short x, short y, short w, short h) {
    int size = 0;

    switch (dpsm) {
        case PSM_CT32:
        case PSM_Z32:
            size = (w * h) >> 2;
            break;
        case PSM_CT24:
        case PSM_Z24:
            size = (w * h * 3) >> 4;
            break;
        case PSM_CT16:
        case PSM_CT16S:
        case PSM_Z16:
        case PSM_Z16S:
            size = (w * h) >> 3;
            break;
        case PSM_T8:
        case PSM_T8H:
            size = (w * h) >> 4;
            break;
        case PSM_T4:
        case PSM_T4HL:
        case PSM_T4HH:
            size = (w * h) >> 5;
            break;
    }
    if (size > GIF_TAG_COUNT) {
        scePrintf(gs_load_image_too_big_msg);
        return 0;
    }
    *(u128_li *)&lp->giftag0 = (u128_li)0;
    lp->giftag0.NLOOP = 4;
    lp->giftag0.NREG = 1;
    lp->giftag0.REGS0 = GIF_REGS_AD;
    lp->bitbltbuf = ((unsigned long)dbp << 32) | ((unsigned long)dbw << 48) | ((unsigned long)dpsm << 56);
    lp->bitbltbufaddr = GS_REG_BITBLTBUF;
    lp->trxpos = ((unsigned long)x << 32) | ((unsigned long)y << 48);
    lp->trxposaddr = GS_REG_TRXPOS;
    lp->trxreg = (unsigned long)w | ((unsigned long)h << 32);
    lp->trxregaddr = GS_REG_TRXREG;
    lp->trxdir = 0;
    lp->trxdiraddr = GS_REG_TRXDIR;
    *(u128_li *)&lp->giftag1 = (u128_li)0;
    lp->giftag1.NLOOP = size;
    lp->giftag1.EOP = 1;
    lp->giftag1.FLG = GIF_FLG_IMAGE;
    CpuSync();
    return 6;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_00122814);
