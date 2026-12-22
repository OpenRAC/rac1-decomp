#include "common.h"
#include "core/gs/gparam.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "core/cdvd/read.h"
#include "core/gs/gs_regs.h"
#include "structs/dma_regs.h"

/*
 * core_text object 0x123168-0x1236F0. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Two Sony libraries back to back, both built with Sony's 2.9-ee
 * (Makefile.sn, EE29_CORE): the last of libgraph's modules
 * (sceGsSyncVCallback; it ends 8-byte aligned, so no fill separates the two)
 * and the start of libdma (sceDmaGetChan, sceDmaReset, sceDmaPutEnv,
 * sceDmaPause, ..., "libdma: sync timeout").
 *
 * Users in the game: InitOnce and the main loop (callback and reset), and
 * render/vuchain.c, which sends the frame's drawing chain.
 */

extern void scePrintf();

/* sceGsSyncVCallback: installs FUNC as the handler of the V-sync start interrupt, or removes it when FUNC is 0. The
 * handler and its id are kept in libgraph's GParam block, which sceGsSyncV looks at. Returns the previous handler. */
int sceGsSyncVCallback(void *func) {
    GsGParam *g = sceGsGetGParam();
    int lvl = INTC_VBLANK_START;
    int prev = (int)g->vsync_callback;

    if (func == 0) {
        disable_intc_atomic(lvl);
        remove_intc_handler(lvl, g->vsync_handler_id);
        g->vsync_handler_id = 0;
        g->vsync_callback = 0;
    } else {
        if (prev != 0) {
            disable_intc_atomic(lvl);
            remove_intc_handler(lvl, g->vsync_handler_id);
        }
        g->vsync_callback = func;
        g->vsync_handler_id = add_intc_handler(lvl, func, -1);
        enable_intc_atomic(lvl);
    }
    return prev;
}

extern int sceDmaPause(void *);
extern char dma_sync_timeout_msg[];

/* Waits until a DMA channel stops (bit 8 of its CHCR). After GS_POLL_MAX polls it reports "libdma: sync timeout" and
 * pauses the channel on every further poll. The count goes down before the test. */
void dma_wait_channel(void *channel) {
    int n = GS_POLL_MAX;

    while ((*(volatile int *)channel & DMA_BUSY) != 0) {
        if (--n < 0) {
            scePrintf(dma_sync_timeout_msg);
            sceDmaPause(channel);
        }
    }
}

LINKER_REMNANT("asm/remnants/core_text", func_00123278);

/* A scratchpad address (0x7xxxxxxx) as DMA wants it: with the SPR bit set. */
int dma_scratchpad_address(int address) {
    if ((unsigned int)address >> 28 == 7) {
        address &= 0x0FFFFFFF;
        address |= 0x80000000;
    }
    return address;
}

/* Clears n bytes at dst. */
void dma_memclr(char *dst, int n) {
    while (n-- != 0) {
        *dst++ = 0;
    }
}

extern int DmaChannels[];

/* sceDmaGetChan: the registers of DMA channel ID, 0 for an id past the ten channels. */
int sce_dma_get_chan(unsigned int id) {
    if (id < 0xA) {
        return DmaChannels[id];
    }
    return 0;
}

extern int DmaChannelsUsed[];
extern int sceDmaPutEnv(void *);

/* sceDmaReset: clears the registers of the channels marked in DmaChannelsUsed, clears the status and mask bits in
 * D_STAT (not those of the SIF channels 5 to 7), and puts default settings in with sceDmaPutEnv. MODE 1
 * turns the DMA on again. Returns the old enable bit.
 * The two stores to D_STAT are not volatile, as in retail. */
int sceDmaReset(int mode) {
    char buf[20];
    int flag;
    int i;

    flag = HW_REG(DMA_CONTROL) & 1;

    for (i = 0; i < 10; i++) {
        if (DmaChannelsUsed[i] != 0) {
            sceDmaChan *channel = (sceDmaChan *)DmaChannels[i];
            channel->chcr = 0;
            channel->tadr = 0;
            channel->madr = 0;
            channel->asr1 = 0;
            channel->asr0 = 0;
            channel->sadr = 0;
        }
    }

    *(unsigned int *)DMA_STATUS = 0xFF1F;
    *(unsigned int *)DMA_STATUS = HW_REG(DMA_STATUS) & 0xFF1F0000;

    dma_memclr(buf, 0x14);
    sceDmaPutEnv(buf);

    if (mode == 1) {
        HW_REG(DMA_CONTROL) = HW_REG(DMA_CONTROL) | 1;
    }
    return flag;
}

typedef struct {
    unsigned char sts;
    unsigned char std;
    unsigned char mfd;
    unsigned char rcyc;
    unsigned short express;
    unsigned short notify;
    unsigned short sqwc;
    unsigned short tqwc;
    void *rbadr;
    unsigned int rbmsk;
} sceDmaEnv;
extern unsigned char dma_sts_channel_codes[];
extern unsigned char dma_std_control_encodings[];
extern unsigned char dma_mfd_control_encodings[];
extern sceDmaEnv dma_last_applied_environment;

/* sceDmaPutEnv: writes the settings that all DMA channels share to the DMAC, and keeps a copy. Returns -1 to -4 for
   the first setting that is out of range.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
int sceDmaPutEnv(void *env_arg) {
    sceDmaEnv *env = env_arg;
    unsigned int ctrl;
    unsigned int pcr;
    unsigned int sqwc;
    unsigned int rbor;
    unsigned int rbsr;

    ctrl = HW_REG(DMA_CONTROL);
    pcr = HW_REG(DMA_PRIORITY);
    sqwc = HW_REG(DMA_SKIP);
    rbor = HW_REG(DMA_RING_ADDRESS);
    rbsr = HW_REG(DMA_RING_SIZE);
    if (env->sts >= 10) {
        return -1;
    }
    if (env->std >= 10) {
        return -2;
    }
    if (env->mfd >= 10) {
        return -3;
    }
    if (env->rcyc >= 7) {
        return -4;
    }
    ctrl = (ctrl & ~0x30) | (dma_sts_channel_codes[env->sts] << 4);
    ctrl = (ctrl & ~0xC0) | (dma_std_control_encodings[env->std] << 6);
    ctrl = (ctrl & ~0xC) | (dma_mfd_control_encodings[env->mfd] << 2);
    if (env->rcyc != 0) {
        ctrl |= 2;
        ctrl = (ctrl & ~0x300) | ((env->rcyc - 1) << 8);
    } else {
        ctrl &= ~2;
    }
    pcr = (env->express << 16) | env->notify;
    sqwc = (env->tqwc << 16) | env->sqwc;
    rbor = (unsigned int)env->rbadr;
    rbsr = env->rbmsk;
    HW_REG(DMA_CONTROL) = ctrl;
    HW_REG(DMA_PRIORITY) = pcr;
    HW_REG(DMA_SKIP) = sqwc;
    HW_REG(DMA_RING_ADDRESS) = rbor;
    HW_REG(DMA_RING_SIZE) = rbsr;
    dma_last_applied_environment = *env;
    return 0;
}

LINKER_REMNANT("asm/remnants/core_text", func_001235C0);

extern int dma_scratchpad_address(int);
extern void dma_wait_channel(void *);

/* sceDmaSend: starts a source chain. Waits for the channel, sets the address of the first tag unless it is -1, clears
   the count and starts the channel in chain mode. BUG: the test for -1 reads the old address in the channel, not
   ADDRESS (assumed). */
void sce_dma_send(sceDmaChan *channel, int address) {
    int tag = dma_scratchpad_address(address);

    dma_wait_channel(channel);
    if ((unsigned int)channel->tadr != 0xFFFFFFFFU) {
        channel->tadr = tag;
    }
    channel->qwc = 0;
    channel->chcr = (channel->chcr & ~0xC) | DMA_BUSY | DMA_CHAIN_FROM_MEMORY;
}

LINKER_REMNANT("asm/remnants/core_text", func_00123630);

/* sceDmaPause: stops a channel by clearing the start bit of its CHCR, with interrupts off and all DMA held meanwhile
 * (D_ENABLEW), as the hardware asks for. The read of D_CTRL is there for its delay only (assumed). Returns the old
 * CHCR. */
int sceDmaPause(void *channel) {
    volatile unsigned int *d = channel;
    int en;
    unsigned int prev, old;
    en = disable_interrupts();
    prev = HW_REG(DMA_HOLD_READ);
    if ((prev & DMA_HOLD_ALL) == 0) {
        HW_REG(DMA_HOLD_WRITE) = prev | DMA_HOLD_ALL;
    }
    HW_REG(DMA_CONTROL);
    old = *d;
    *d = old & ~DMA_BUSY;
    HW_REG(DMA_HOLD_WRITE) = prev;
    if (en != 0) {
        enable_interrupts();
    }
    return old;
}

LINKER_REMNANT("asm/remnants/core_text", func_001236E8);
