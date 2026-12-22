#include "common.h"
#include "callees.h"
#include "core/mpeg/mpeg.h"
#include "core/mpeg/ipu.h"

/*
 * core_text object 0x12CC70-0x12CC90. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Two default callbacks of libmpeg, which sceMpegCreate sets: they stop and
 * restart the DMA to the IPU through libipu (ipu.c), with the registers kept
 * in the decoder. The game's movie player sets its own. Built with Sony's
 * 2.9-ee (Makefile.sn, EE29_CORE).
 */

/* The MPEG_CB_STOP_DMA callback of the decoder. */
void mpeg_stop_ipu_dma(struct sceMpeg *mpeg) {
    sce_ipu_stop_dma(&mpeg->sys->ipu_dma_state);
}

/* The MPEG_CB_RESTART_DMA callback of the decoder. */
void mpeg_restart_ipu_dma(struct sceMpeg *mpeg) {
    sce_ipu_restart_dma(&mpeg->sys->ipu_dma_state);
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0012CC8C);
