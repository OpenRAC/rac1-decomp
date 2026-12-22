#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "core/kernel/threads_deci2.h"
#include "structs/dma_regs.h"

/*
 * core_text object 0x119868-0x119D88. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's EE kernel library (libkernl), tty.o: the deci2 TTY queue and
 * protocol handler (sceTtyHandler, sceTtyWrite, sceTtyRead, sceTtyInit).
 * Built with Sony's 2.9-ee (Makefile.sn, EE29_CORE), like the prebuilt
 * libkernl.a.
 *
 * Used only by newlib's read and write (libkernl_glue.c): text for the console
 * of a development kit. A retail console has no host to show it.
 */

/* The TTY input ring: its bytes follow the header. */
struct TtyRing {
    int size;
    int count;
    char *rp;
    char *wp;
};

extern struct TtyRing InitBlockData NOT_SDA; /* and its bytes after it */

/* Sets up the TTY ring buffer of ARG0 bytes: empty, read and write at the start. */
struct TtyRing *tty_queue_init(int size) {
    struct TtyRing *self = &InitBlockData;
    InitBlockData.size = size;
    self->count = 0;
    self->wp = (char *)(self + 1);
    self->rp = (char *)(self + 1);
    return self;
}

/* Moves the write pointer of the ring on by one byte. */
void tty_queue_write_advance(struct TtyRing *self) {
    char *p;
    self->count += 1;
    p = self->wp + 1;
    self->wp = p;
    if (p == (char *)(self + 1) + self->size) {
        self->wp = (char *)(self + 1);
    }
}

/* Moves the read pointer of the ring on by one byte. */
void tty_queue_read_advance(struct TtyRing *self) {
    char *p;
    self->count -= 1;
    p = self->rp + 1;
    self->rp = p;
    if (p == (char *)(self + 1) + self->size) {
        self->rp = (char *)(self + 1);
    }
}

typedef struct {
    unsigned short len;
} TtyHdr;

/* The DECI2 TTY state (tty_info). */
typedef struct {
    volatile int sock; /* from sceDeci2Open */
    volatile int wlen; /* bytes of the packet being sent */
    volatile int rlen; /* bytes of the packet received so far */
    volatile int busy; /* a send is running */
    char *wbuf; /* the send packet, uncached */
    char *rbuf; /* the receive packet, uncached */
    struct TtyRing *queue; /* the input ring */
} TtyHandlerState;

/* A DECI2 TTY packet: the DECI2 header, then the TTY id, then the text. */
struct TtyPacket {
    u16 len; /* 0x00: of the whole packet */
    u16 reserved; /* 0x02 */
    u16 protocol; /* 0x04: DECI2_PROTO_TTY */
    u8 source; /* 0x06: 'E', the EE */
    s8 dest; /* 0x07: 'H', the host */
    u32 id; /* 0x08 */
    u8 data[244]; /* 0x0C */
};

#define DECI2_PROTO_TTY 0x210

extern void kprintf(const char *, ...);

extern char tty_packet_size_error_message[];
extern char tty_receive_error_message[];
extern char tty_send_error_format[];
extern char tty_pending_send_bytes_error_format[];

/* What DECI2, the link to the development computer, calls a handler for. */
enum Deci2Event { DECI2_READ = 1, DECI2_READ_DONE = 2, DECI2_WRITE = 3, DECI2_WRITE_DONE = 4 };

/* sceTtyHandler: the DECI2 event callback. */
void sceTtyHandler(int event, int param, TtyHandlerState *ti) {
    int n;

    switch (event) {
        case DECI2_READ:
        case DECI2_READ_DONE:
            if (param != 0) {
                if ((unsigned int)(ti->rlen + param) > 320) {
                    kprintf(tty_packet_size_error_message);
                }
                {
                    int off = ti->rlen;

                    n = isceDeci2ExRecv(ti->sock, ti->rbuf + off, param);
                }
                if (n < 0) {
                    kprintf(tty_receive_error_message);
                }
                ti->rlen += n;
            } else {
                TtyHdr *h = (TtyHdr *)ti->rbuf;

                for (n = 12; /* after the header */ n < h->len; n++) {
                    *ti->queue->wp = ti->rbuf[n];
                    tty_queue_write_advance(ti->queue);
                }
                ti->rlen = 0;
            }
            break;
        case DECI2_WRITE: {
            int w = isceDeci2ExSend(ti->sock, ti->wbuf, ti->wlen);

            if (w < 0) {
                kprintf(tty_send_error_format, w);
                ti->busy = 0;
            } else {
                ti->wbuf += w;
                ti->wlen -= w;
            }
            break;
        }
        case DECI2_WRITE_DONE:
            if (ti->wlen != 0) {
                kprintf(tty_pending_send_bytes_error_format, ti->wlen);
            }
            ti->busy = 0;
            break;
    }
}

extern TtyHandlerState tty_info;
extern u8 tty_send_packet[];

/* sceTtyWrite: sends text to the console of the development kit, with a return before each new line, and waits until
   it is gone. At most 256 bytes at a time. Returns how many characters it took, or -1.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/sdk/debug/sce_tty_write.c, sceTtyWrite. */
s32 sceTtyWrite(s8 *text, s32 text_len) {
    s32 written_count; /* characters consumed -> return value */
    s32 remaining; /* countdown, hits -1 after len+1 tests */
    s32 window_bytes; /* bytes resident in the payload window */
    s8 *src; /* source cursor */
    struct TtyPacket *mmio;
    u8 *dst; /* payload cursor */

    written_count = 0;
    remaining = text_len;
    window_bytes = 0;
    src = text;
    if (tty_info.busy == 0) {
        disable_interrupts();
        tty_info.busy = 1;
        mmio = (struct TtyPacket *)((u32)tty_send_packet | UNCACHED_SEGMENT);
        tty_info.wbuf = (char *)mmio;
        dst = mmio->data;
        do {
            remaining = remaining - 1;
            if (remaining == -1) {
                break;
            }
            if (*src == '\n') {
                *dst = '\r';
                window_bytes = window_bytes + 1;
                dst = dst + 1;
                if (window_bytes >= 256) {
                    break;
                }
            }
            *dst = (u8)*src;
            window_bytes = window_bytes + 1;
            src = src + 1;
            dst = dst + 1;
            written_count = written_count + 1;
        } while (window_bytes < 256);
        tty_info.wlen = window_bytes + 12;
        mmio->len = tty_info.wlen;
        if (sceDeci2ReqSend(tty_info.sock, mmio->dest) < 0) {
            *(s32 *)&tty_info.busy = 0;
            enable_interrupts();
            return -1;
        }
        if (tty_info.busy != 0) {
            do {
                sceDeci2Poll(tty_info.sock);
            } while (tty_info.busy != 0);
        }
        enable_interrupts();
        return written_count;
    }
    return -1;
}


extern struct TtyRing *tty_read_input_queues;

/* sceTtyRead: block for each byte until the handler queues one; stop
   after a newline. */
int sceTtyRead(char *buf, int len) {
    int i;

    for (i = 0; i < len; i++) {
        while (((volatile struct TtyRing *)tty_read_input_queues)->count == 0) {
        }
        {
            TtyHandlerState *t = &tty_info;

            buf[i] = *t->queue->rp;
            tty_queue_read_advance(t->queue);
        }
        if (buf[i] == '\n' || buf[i] == '\r') {
            return i + 1;
        }
    }
    return i;
}

extern u8 tty_receive_packet[];

extern s32 sceDeci2Open();
extern void sceTtyHandler();
/* Opens the TTY DECI2 endpoint and fills in the header of the packet it sends, through its uncached address. */
s32 sceTtyInit(void) {
    TtyHandlerState *state = &tty_info;
    struct TtyPacket *p;
    struct TtyPacket *q;
    u32 mask;
    s32 protocol;
    s32 source;

    flush_cache(0);
    state->sock = sceDeci2Open(DECI2_PROTO_TTY, state, &sceTtyHandler);
    if (state->sock < 0) {
        return 0;
    }
    state->busy = 0;
    mask = UNCACHED_SEGMENT;
    q = (struct TtyPacket *)((u32)tty_receive_packet | mask);
    state->wlen = 0;
    p = (struct TtyPacket *)((u32)tty_send_packet | mask);
    state->rlen = 0;
    state->rbuf = (char *)q;
    state->wbuf = (char *)p;
    protocol = DECI2_PROTO_TTY;
    source = 'E';
    p->reserved = 0;
    p->protocol = protocol;
    p->source = source;
    p->dest = 'H';
    p->id = 0;
    state->queue = tty_queue_init(256);
    return 1;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_00119D84);
