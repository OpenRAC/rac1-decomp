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
 *
 * Sony's MPEG library (libmpeg), built with Sony's 2.9-ee (Makefile.sn,
 * EE29_CORE). First the colour conversion of a decoded picture: the IPU turns
 * macroblocks of YCbCr into RGB (command CSC), and DMA channel 3, "from
 * IPU", writes them to memory. Then the bit reader (sysbit_...) that demux.c
 * takes the PSS stream apart with. Both are used only inside the library.
 */

extern void _Error(void *, void *);

extern void dispatch_mpeg_callback();

/* _doCSC: converts MB_COUNT macroblocks to RGB at ADDRESS in one go; at most 1023 fit in the command. Runs the
   MPEG_CB_BACKGROUND callback while the IPU works, then waits for the end. */
void do_csc(void *decoder_arg, unsigned int address, int mb_count) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)((char *)decoder_arg);
    int interrupts_were_on;
    int event[8];

    while (*(volatile int *)IPU_CONTROL < 0) {
    }
    interrupts_were_on = disable_interrupts();
    HW_REG(DMA_FROM_IPU_ADDRESS) = address & 0x0FFFFFFF;
    HW_REG(DMA_FROM_IPU_COUNT) = (unsigned int)mb_count << 6;
    HW_REG(DMA_FROM_IPU_CONTROL) = 0x100;
    if (interrupts_were_on != 0) {
        enable_interrupts();
    }
    send_ipu_command(decoder_arg, mb_count | 0x70000000);
    event[0] = MPEG_CB_BACKGROUND;
    dispatch_mpeg_callback((int)decoder->mpeg, event);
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

/* _doCSC2: as do_csc for a larger picture: in pieces of 1023 macroblocks. The interrupt handler of the DMA from the IPU
   starts each next piece and counts in REC; this waits until all are done. */
void do_csc2(void *decoder_arg, unsigned int address, int mb_count) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)((char *)decoder_arg);
    int event[8];
    CscRec rec;
    CscRec *rp;
    int handler_id;
    int interrupts_were_on;

    rec.total = mb_count / 0x3FF + 1;
    rec.size = mb_count;
    rec.next = (address + 0xFFC00) & 0x0FFFFFFF;
    rec.err = 0;
    rec.done = 0;
    rp = &rec;
    while (*(volatile int *)IPU_CONTROL < 0) {
    }
    handler_id = add_dmac_handler2_r(3, (void *)do_csc2_dma_handler, 0, rp);
    HW_REG(DMA_STATUS) = 8;
    enable_dmac_atomic(3);
    interrupts_were_on = disable_interrupts();
    {
        volatile unsigned int *madr = (volatile unsigned int *)DMA_FROM_IPU_ADDRESS;
        volatile unsigned int *qwc = (volatile unsigned int *)DMA_FROM_IPU_COUNT;
        volatile unsigned int *chcr = (volatile unsigned int *)DMA_FROM_IPU_CONTROL;
        *madr = address & 0x0FFFFFFF;
        *qwc = 0xFFC0;
        *chcr = 0x100;
    }
    if (interrupts_were_on != 0) {
        enable_interrupts();
    }
    HW_REG(IPU_COMMAND) = 0x700003FF;
    event[0] = MPEG_CB_BACKGROUND;
    dispatch_mpeg_callback(decoder->mpeg, event);
    while (rec.done < rec.total) {
    }
    if (rec.err != 0) {
        _Error(decoder, csc_handler_error_msg);
    }
    while (*(volatile int *)IPU_CONTROL < 0) {
    }
    disable_dmac_atomic(3);
    remove_dmac_handler(3, handler_id);
}

ASM_FUNC("asm/handwritten/core_text", func_0012A718);

extern void *dispatch_mpeg_callback_result(void *, int *) __asm__("func_0012BC78");

extern void enable_dmac_atomic(int);
extern void do_csc2(void *, unsigned int, int);
extern void csc_store_ref_image_dma_handler();

/* Converts the picture IMAGE to RGB with the IPU (CSC), into out_addr. The whole picture goes to the IPU by DMA, in
   pieces of 0xFFFF quadwords when it is larger; do_csc or do_csc2 (0x400 macroblocks or more) takes what comes out. */
void _csc_storeRefImage(void *decoder_arg, int *image) {
    struct MpegDecoder *decoder = (struct MpegDecoder *)((char *)decoder_arg);
    int event[8];
    int to_ipu[4];
    int mb_count, small, interrupts_were_on, addr;
    unsigned int mask;
    void *handler_id;

    event[0] = MPEG_CB_STOP_DMA;
    mb_count = image[3] * image[4];
    dispatch_mpeg_callback_result(decoder->mpeg, event);
    if ((HW_REG(IPU_CONTROL) & 0x4000) != 0) {
        HW_REG(IPU_CONTROL) = 0x40000000;
    }
    small = mb_count < 0x400;
    while (*(volatile int *)IPU_CONTROL < 0) {
    }
    send_ipu_command(decoder_arg, 0);
    addr = image[0];
    while (*(volatile int *)IPU_CONTROL < 0) {
    }
    mask = 0x0FFFFFFF;
    to_ipu[1] = addr & mask;
    to_ipu[0] = mb_count * 0x18;
    if ((unsigned int)to_ipu[0] > 0xFFFF) {
        handler_id = add_dmac_handler2(4, (void *)csc_store_ref_image_dma_handler, 0, &to_ipu[0]);
        HW_REG(DMA_STATUS) = 0x10;
        enable_dmac_atomic(4);
        interrupts_were_on = disable_interrupts();
        HW_REG(DMA_TO_IPU_ADDRESS) = to_ipu[1];
        HW_REG(DMA_TO_IPU_COUNT) = 0xFFFF;
        HW_REG(DMA_TO_IPU_CONTROL) = 0x101;
        if (interrupts_were_on != 0) {
            enable_interrupts();
        }
        to_ipu[1] = (to_ipu[1] + 0xFFFF0) & mask;
        to_ipu[0] = to_ipu[0] - 0xFFFF;
        if (small) {
            do_csc(decoder_arg, decoder->out_addr, mb_count);
        } else {
            do_csc2(decoder_arg, decoder->out_addr, mb_count);
        }
        disable_dmac_atomic(4);
        remove_dmac_handler(4, (int)handler_id);
    } else {
        interrupts_were_on = disable_interrupts();
        HW_REG(DMA_TO_IPU_ADDRESS) = image[0] & mask;
        HW_REG(DMA_TO_IPU_COUNT) = to_ipu[0];
        HW_REG(DMA_TO_IPU_CONTROL) = 0x101;
        if (interrupts_were_on != 0) {
            enable_interrupts();
        }
        to_ipu[0] = 0;
        if (small) {
            do_csc(decoder_arg, decoder->out_addr, mb_count);
        } else {
            do_csc2(decoder_arg, decoder->out_addr, mb_count);
        }
    }
    event[0] = MPEG_CB_RESTART_DMA;
    dispatch_mpeg_callback_result(decoder->mpeg, event);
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

/* The next n bits (1 to 64) without taking them. */
int sysbit_show(void *bs, int n) {
    unsigned long acc = *(unsigned long *)bs;
    return (int)(acc >> (64 - n));
}

/* Takes n bits, then fills the accumulator from the ring buffer a byte at a time until more than 56 bits are there.
   Returns the new total of bits taken. */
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

/* Takes the next n bits and returns them. */
int sysbit_get(void *bs, int n) {
    int r = sysbit_show(bs, n);
    sysbit_flush(bs, n);
    return r;
}

/* Takes one bit: a marker bit. */
int sysbit_marker(void *bs) {
    int r;
    r = sysbit_show(bs, 1);
    sysbit_flush(bs, 1);
    return r;
}

/* _sysbitJump: skips n bytes and fills the accumulator again from there. */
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

/* The address of bit BIT_OFFSET of the stream, wrapped around the ring buffer. */
unsigned int sysbit_ptr(BitStream *bs, int bit_offset) {
    unsigned int v = (unsigned int)bs->start0 + (bit_offset >> 3);
    if (v >= (unsigned int)bs->end) {
        v -= bs->len;
    }
    return v;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0012AC7C);
