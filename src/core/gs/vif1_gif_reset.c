#include "common.h"
#include "structs/misc.h"
#include "core/gs/gs_regs.h"
#include "structs/dma_regs.h"

/*
 * core_text object 0x1207B8-0x1208E8. It follows libgcc's fp-bit.o, which
 * ends at 0x1207B8 once its dead-stripped functions are accounted for (see
 * tools/strip_dead.py); the end is retail's linker fill (0xCDCDCDCD).
 *
 * Library not identified: libgraph's sceGsResetPath and sceGsSyncPath do the
 * same work (assumed to be these, or copies).
 *
 * Users in the game: InitOnce, the main loop, the loaders and the drawing
 * code, before they change something that may still be in use.
 */

typedef unsigned int u128_t __attribute__((mode(TI)));
extern u128_t vif1_reset_fifo_qword_0;
extern u128_t vif1_reset_fifo_qword_1;

/* Resets VIF1, VU1 and the GIF. The two quadwords are commands for VIF1 that
   set its cycle to 4, 4 and its mask, mode, base, offset and top to 0, and let PATH3 work. */
void sceGsResetPath(void) {
    HW_REG(VIF1_RESET) = 1;
    HW_REG(VIF1_ERROR) = 2;
    __asm__ __volatile__("move $4, $0\n\tsync\n\t"
                         "cfc2.ni $4, $vi28\n\tnop\n\tori $4, $4, 0x200\n\tctc2.ni $4, $vi28\n\tsync.p\n"
                         "1:\n\tcfc2.ni $4, $vi29\n\tnop\n\tnop\n\tnop\n\tandi $4, $4, 0x100\n\tbnez $4, 1b\n\t"
                         "addiu $4, $0, 0x404\n\tctc2.ni $4, $vi28\n\tnop"
                         :
                         :
                         : "$4");
    *(volatile u128_t *)VIF1_FIFO = vif1_reset_fifo_qword_0;
    *(volatile u128_t *)VIF1_FIFO = vif1_reset_fifo_qword_1;
    HW_REG(GIF_CONTROL) = 1;
}

/* Waits until the DMA channels to VIF1 and the GIF, VIF1, VU1 and the GIF are all idle. */
int wait_for_graphics_pipeline_idle(void) {
    int busy;
    int stat;

    do {
        busy = 0;
        if (HW_REG(DMA_VIF1_CONTROL) & DMA_BUSY) {
            busy = 1;
        }
        if (HW_REG(DMA_GIF_CONTROL) & DMA_BUSY) {
            busy |= 2;
        }
        if (HW_REG(VIF1_STATUS) & 3) {
            busy |= 4;
        }
        __asm__ __volatile__("cfc2.ni %0, $vi29\n\tnop" : "=r"(stat));
        if (stat & 0x100) {
            busy |= 8;
        }
        if (HW_REG(GIF_STATUS) & 0xC00) {
            busy |= 0x10;
        }
    } while (busy);
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_001208E4);
