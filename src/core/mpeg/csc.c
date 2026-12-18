#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "core/mpeg/motion_comp.h"
#include "core/mpeg/mpeg.h"
#include "structs/dma_regs.h"

/*
 * core_text object 0x12A2F0-0x12AC80. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 */

extern void _Error(void *, void *);

extern void dispatch_mpeg_callback();

/* _doCSC (libmpeg). Stack-size probe #2: a 32-byte local (two 16-byte
   compiler stack slots) instead of one, since a single int/4-int array
   both land in one slot here (frame still 0x10 short of retail's 0x70,
   see c1-c4). */
void do_csc(void *decoder, unsigned int address, int mb_count) {
    struct MpegDecoder *p = (struct MpegDecoder *)((char *)decoder);
    int r;
    int event[8];

    while (*(volatile int *)IPU_CONTROL < 0) {
    }
    r = disable_interrupts();
    HW_REG(DMA_FROM_IPU_ADDRESS) = address & 0x0FFFFFFF;
    HW_REG(DMA_FROM_IPU_COUNT) = (unsigned int)mb_count << 6;
    HW_REG(DMA_FROM_IPU_CONTROL) = 0x100;
    if (r != 0) {
        enable_interrupts();
    }
    send_ipu_command(decoder, mb_count | 0x70000000);
    event[0] = MPEG_CB_BACKGROUND;
    dispatch_mpeg_callback((int)p->mpeg, event);
    while (((HW_REG(DMA_FROM_IPU_CONTROL) >> 8) & 1) != 0) {
    }
    while (*(volatile int *)IPU_CONTROL < 0) {
    }
}

ASM_FUNC("asm/handwritten/core_text", func_0012A418);

extern int add_dmac_handler2_r(int, void *, int, void *) __asm__("func_00118AC0");
extern void enable_dmac_atomic(int);

extern char csc_handler_error_msg[];

typedef struct {
    volatile int done; /* 0x00: chunks finished (callback counts) */
    int err;           /* 0x04 */
    int size;          /* 0x08 */
    int next;          /* 0x0C */
    int total;         /* 0x10 */
} CscRec;

/* libmpeg chunked DMA copy: arm the channel-3 callback with a progress record, start the transfer, wait for all
   chunks. */
void do_csc2(void *decoder, unsigned int address, int mb_count) {
    struct MpegDecoder *p = (struct MpegDecoder *)((char *)decoder);
    int event[8];
    CscRec rec;
    CscRec *rp;
    int h;
    int r;

    rec.total = mb_count / 0x3FF + 1;
    rec.size = mb_count;
    rec.next = (address + 0xFFC00) & 0x0FFFFFFF;
    rec.err = 0;
    rec.done = 0;
    rp = &rec;
    while (*(volatile int *)IPU_CONTROL < 0) {
    }
    h = add_dmac_handler2_r(3, (void *)do_csc2_dma_handler, 0, rp);
    HW_REG(DMA_STATUS) = 8;
    enable_dmac_atomic(3);
    r = disable_interrupts();
    {
        volatile unsigned int *madr = (volatile unsigned int *)DMA_FROM_IPU_ADDRESS;
        volatile unsigned int *qwc = (volatile unsigned int *)DMA_FROM_IPU_COUNT;
        volatile unsigned int *chcr = (volatile unsigned int *)DMA_FROM_IPU_CONTROL;
        *madr = address & 0x0FFFFFFF;
        *qwc = 0xFFC0;
        *chcr = 0x100;
    }
    if (r != 0) {
        enable_interrupts();
    }
    HW_REG(IPU_COMMAND) = 0x700003FF;
    event[0] = MPEG_CB_BACKGROUND;
    dispatch_mpeg_callback(p->mpeg, event);
    while (rec.done < rec.total) {
    }
    if (rec.err != 0) {
        _Error(p, csc_handler_error_msg);
    }
    while (*(volatile int *)IPU_CONTROL < 0) {
    }
    disable_dmac_atomic(3);
    remove_dmac_handler(3, h);
}

ASM_FUNC("asm/handwritten/core_text", func_0012A718);

extern void *dispatch_mpeg_callback_result(void *, int *) __asm__("func_0012BC78");
/* Transfer the MPEG input through the IPU/SPR DMA channel, splitting large blocks. */

extern void enable_dmac_atomic(int);
extern void do_csc2(void *, unsigned int, int);
extern void csc_store_ref_image_dma_handler();

/* Converts the picture ARG1 to RGB with the IPU (CSC) and sends it to the output address, a strip of macroblocks at a
   time. */
void _csc_storeRefImage(void *decoder, int *image) {
    struct MpegDecoder *p = (struct MpegDecoder *)((char *)decoder);
    int ev[8];
    int loc[4];
    int n, small, r, addr;
    unsigned int mask;
    void *h;

    ev[0] = MPEG_CB_STOP_DMA;
    n = image[3] * image[4];
    dispatch_mpeg_callback_result(p->mpeg, ev);
    if ((HW_REG(IPU_CONTROL) & 0x4000) != 0) {
        HW_REG(IPU_CONTROL) = 0x40000000;
    }
    small = n < 0x400;
    while (*(volatile int *)IPU_CONTROL < 0) {
    }
    send_ipu_command(decoder, 0);
    addr = image[0];
    while (*(volatile int *)IPU_CONTROL < 0) {
    }
    mask = 0x0FFFFFFF;
    loc[1] = addr & mask;
    loc[0] = n * 0x18;
    if ((unsigned int)loc[0] > 0xFFFF) {
        h = add_dmac_handler2(4, (void *)csc_store_ref_image_dma_handler, 0, &loc[0]);
        HW_REG(DMA_STATUS) = 0x10;
        enable_dmac_atomic(4);
        r = disable_interrupts();
        HW_REG(DMA_TO_IPU_ADDRESS) = loc[1];
        HW_REG(DMA_TO_IPU_COUNT) = 0xFFFF;
        HW_REG(DMA_TO_IPU_CONTROL) = 0x101;
        if (r != 0) {
            enable_interrupts();
        }
        loc[1] = (loc[1] + 0xFFFF0) & mask;
        loc[0] = loc[0] - 0xFFFF;
        if (small) {
            do_csc(decoder, p->out_addr, n);
        } else {
            do_csc2(decoder, p->out_addr, n);
        }
        disable_dmac_atomic(4);
        remove_dmac_handler(4, (int)h);
    } else {
        r = disable_interrupts();
        HW_REG(DMA_TO_IPU_ADDRESS) = image[0] & mask;
        HW_REG(DMA_TO_IPU_COUNT) = loc[0];
        HW_REG(DMA_TO_IPU_CONTROL) = 0x101;
        if (r != 0) {
            enable_interrupts();
        }
        loc[0] = 0;
        if (small) {
            do_csc(decoder, p->out_addr, n);
        } else {
            do_csc2(decoder, p->out_addr, n);
        }
    }
    ev[0] = MPEG_CB_RESTART_DMA;
    dispatch_mpeg_callback_result(p->mpeg, ev);
}

extern long sysbit_flush(void *, int);

/* _sysbitInit: points the bit stream BS at the SIZE-byte ring buffer at BUFFER, reading from POSITION, and resets it.
   KEPT: the stores in retail's order. */
void sysbit_init(void *bs, int position, int buffer, int size) {
    BitStream *p = bs;
    p->len = size;
    p->start0 = (unsigned char *)position;
    p->acc = 0;
    p->bits = 0;
    p->total = 0;
    p->start = (unsigned char *)buffer;
    p->end = (unsigned char *)(buffer + size);
    p->cur = (unsigned char *)position;
    sysbit_flush(bs, 0);
}

/* Peek n high bits of the 64-bit accumulator, without consuming them.
 * As a C shift, this requires 1 <= n <= 64. GNU 2.10-ee assembles the
 * final int conversion directly into the return delay slot. */
int sysbit_show(void *bs, int n) {
    unsigned long acc = *(unsigned long *)bs;
    return (int)(acc >> (64 - n));
}

/* Consume n bits, then refill the accumulator a byte at a time from the
   ring buffer until more than 56 bits are buffered; returns the new
   total (mpeg2decode's Flush_Buffer shape). The `c` local and the
   returned total are load-bearing: they bring the function to the 40
   insns that put GCSE's hash buckets, and so PRE's registers, in
   retail's order. */
long sysbit_flush(void *bs, int n) {
    BitStream *p = bs;
    p->acc <<= n;
    p->bits -= n;
    if (p->bits <= 56) {
        do {
            unsigned int c = *p->cur++;
            p->acc |= (unsigned long)c << (56 - p->bits);
            if (p->cur >= p->end)
                p->cur = p->start;
            p->bits += 8;
        } while (p->bits <= 56);
    }
    return p->total += n;
}

/* Get n bits: peek them (sysbit_show), then consume them
   (sysbit_flush). */
int sysbit_get(void *bs, int n) {
    int r = sysbit_show(bs, n);
    sysbit_flush(bs, n);
    return r;
}

/* Get one bit, as sysbit_get. */
int sysbit_marker(void *bs) {
    int r;
    r = sysbit_show(bs, 1);
    sysbit_flush(bs, 1);
    return r;
}

/* _sysbitJump (libmpeg bit.c): skip n bytes, then refill through
   _sysbitFlush. Clearing acc and bits before the total update is the
   one statement order that matches. */
void sysbit_jump(void *bs, int n) {
    BitStream *p = bs;
    p->acc = 0;
    p->bits = 0;
    p->total += n * 8;
    p->cur = p->start0 + (p->total >> 3);
    if (p->cur >= p->end)
        p->cur -= p->len;
    sysbit_flush(p, 0);
}

/* The address of bit ARG1 of the stream, wrapped around the ring buffer. */
unsigned int sysbit_ptr(BitStream *bs, int bit_offset) {
    unsigned int v = (unsigned int)bs->start0 + (bit_offset >> 3);
    if (v >= (unsigned int)bs->end) {
        v -= bs->len;
    }
    return v;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0012AC7C);
