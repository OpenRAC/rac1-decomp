#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "structs/dma_regs.h"
#include "core/kernel/semaphore.h"

/*
 * core_text object 0x119328-0x119868. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's EE kernel library (libkernl), three members of libkernl.a back to
 * back: intr.o (DisableIntc, EnableIntc, DisableDmac, EnableDmac), thread.o
 * (topThread, InitThread, iWakeupThread) and deci2.o (sceDeci2Open ... kputs).
 * Built with Sony's 2.9-ee (Makefile.sn, EE29_CORE), like the prebuilt
 * archive it matches.
 *
 * Offers: one interrupt or DMA interrupt on and off (used by the movie player
 * and render/vuchain.c), wake-ups of threads from interrupt handlers, and
 * DECI2, the link to the host PC of a development kit (used by tty_queue.c).
 */

ASM_FUNC("asm/handwritten/core_text", func_00119328);

ASM_FUNC("asm/handwritten/core_text", func_00119390);

ASM_FUNC("asm/handwritten/core_text", func_001193F8);

ASM_FUNC("asm/handwritten/core_text", func_00119460);

typedef struct {
    unsigned char type;
    unsigned char id;
} TopThreadEntry;

/* TopThreadEntry.type */
enum TopThreadRequest { TOP_THREAD_WAKE = 0, TOP_THREAD_ROTATE = 1, TOP_THREAD_SUSPEND = 2 };

typedef struct {
    int counter;
    unsigned int pad;
    TopThreadEntry entries[512];
} TopThreadContext;

extern int top_thread_semaphore;
extern char thread_command_error_message[];

extern int kprintf(const char *, ...);

/* topThread: carries out the requests in the queue, a ring of 512: wakes, rotates or suspends a thread.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
void topThread(void *context) {
    TopThreadContext *ctx = (TopThreadContext *)context;
    int i;
    unsigned char type;

    for (;;) {
        wait_semaphore(top_thread_semaphore);
        i = ctx->counter & 0x1FF;
        ctx->counter = i + 1;
        type = ctx->entries[i].type;
        switch (type) {
            case TOP_THREAD_WAKE:
                WakeupThread(ctx->entries[i].id);
                break;
            case TOP_THREAD_ROTATE:
                rotate_thread_ready_queue(ctx->entries[i].id);
                break;
            case TOP_THREAD_SUSPEND:
                SuspendThread(ctx->entries[i].id);
                break;
            default:
                kprintf(thread_command_error_message);
                break;
        }
    }
}

/* The kernel cannot wake, rotate or suspend a thread safely from an interrupt handler, so the i... calls put a request
   in top_thread_queue and signal top_thread_semaphore. The top thread carries it out; it has priority 0, and the
   thread that calls InitThread gets 1. */

extern void topThread(void *);
extern int top_thread_id;
extern char top_thread_stack[];
extern char gp_base[];
extern int top_thread_queue[];

typedef struct {
    int status;
    void (*entry)(void *);
    void *stack;
    int stackSize;
    void *gpReg;
    int initPriority;
    int currentPriority;
    unsigned int attr;
    unsigned int option;
    int waitType;
    int waitId;
    int wakeupCount;
} ThreadParam;

/* InitThread: makes the top thread and its semaphore once. Returns its id, or -1 when it exists or cannot be made. */
int InitThread(void) {
    ThreadParam tp;
    SemaParam sp;
    int tid;

    if (top_thread_id > 0) {
        return -1;
    }
    sp.max_count = 0xFF;
    sp.init_count = 0;
    top_thread_semaphore = create_semaphore(&sp);
    if (top_thread_semaphore < 0) {
        return -1;
    }
    tp.entry = topThread;
    tp.stack = top_thread_stack;
    tp.stackSize = 0x400;
    tp.gpReg = gp_base;
    tp.initPriority = 0;
    tid = create_thread(&tp);
    top_thread_id = tid;
    if (tid < 0) {
        delete_semaphore(top_thread_semaphore);
        return -1;
    }
    top_thread_queue[0] = 0;
    top_thread_queue[1] = 0;
    start_thread(tid, top_thread_queue);
    change_thread_priority(get_thread_id(), 1);
    return top_thread_id;
}

ASM_FUNC("asm/handwritten/core_text", func_00119678);

LINKER_REMNANT("asm/remnants/core_text", func_00119710);

extern int deci2_open_workspace;
/* Deci2Call (syscall 0x7C) returns the result. The declaration in asm_functions/executable.h says
   void, hence the alias. */
extern int Deci2Call_ret(int, void *) __asm__("func_00118E90");

/* sceDeci2Open: opens a DECI2 socket for PROTOCOL; HANDLER gets its events with OPT. Returns the socket. */
int sceDeci2Open(unsigned short protocol, void *opt, void *handler) {
    unsigned int buf[4];

    buf[0] = protocol;
    buf[1] = (unsigned int)opt;
    buf[2] = (unsigned int)handler;
    buf[3] = (unsigned int)&deci2_open_workspace | UNCACHED_SEGMENT;
    return Deci2Call_ret(1, buf);
}

LINKER_REMNANT("asm/remnants/core_text", func_00119760);

/* sceDeci2ReqSend: asks DECI2 to send on socket ARG0. */
void sceDeci2ReqSend(int socket, signed char dest) {
    int buf[4];
    buf[0] = socket;
    buf[1] = dest;
    Deci2Call(0x3, buf);
}

/* sceDeci2Poll: polls DECI2 socket ARG0. */
void sceDeci2Poll(int socket) {
    int local = socket;
    Deci2Call(0x4, &local);
}

/* isceDeci2ExRecv: receives ARG2 bytes into ARG1 on DECI2 socket ARG0 (in an interrupt handler). */
void isceDeci2ExRecv(int socket, int address, unsigned short length) {
    int buf[4];
    buf[0] = socket;
    buf[1] = address;
    buf[2] = length;
    Deci2Call(-0x5, buf);
}

/* isceDeci2ExSend: sends ARG2 bytes from ARG1 on DECI2 socket ARG0 (in an interrupt handler). */
void isceDeci2ExSend(int socket, int address, unsigned short length) {
    int buf[4];
    buf[0] = socket;
    buf[1] = address;
    buf[2] = length;
    Deci2Call(-0x6, buf);
}

LINKER_REMNANT("asm/remnants/core_text", func_00119830);

/* kputs: prints a string through DECI2. */
void kputs(int text) {
    int local = text;
    Deci2Call(0x10, &local);
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_00119864);
