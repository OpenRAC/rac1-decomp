#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"

/*
 * core_text object 0x119328-0x119868. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's EE kernel library (libkernl), three members of libkernl.a back to
 * back: intr.o (DisableIntc/EnableIntc/DisableDmac/EnableDmac), thread.o
 * (topThread, InitThread = InitThread, iWakeupThread) and deci2.o
 * (sceDeci2Open ... kputs). Built with Sony's 2.9-ee (Makefile.sn,
 * EE29_CORE), like the prebuilt archive it matches.
 */

ASM_FUNC("asm/handwritten/core_text", func_00119328);

ASM_FUNC("asm/handwritten/core_text", func_00119390);

ASM_FUNC("asm/handwritten/core_text", func_001193F8);

ASM_FUNC("asm/handwritten/core_text", func_00119460);

typedef struct {
    unsigned char type;
    unsigned char id;
} TopThreadEntry;

typedef struct {
    int counter;
    unsigned int pad;
    TopThreadEntry entries[512];
} TopThreadContext;

extern int top_thread_semaphore;
extern char thread_command_error_message[];

extern int kprintf(const char *, ...);

/* topThread: kernel service dispatcher. Adapted from Lombyte's project (GPL-3.0) for PAL. */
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
            case 0:
                WakeupThread(ctx->entries[i].id);
                break;
            case 1:
                rotate_thread_ready_queue(ctx->entries[i].id);
                break;
            case 2:
                SuspendThread(ctx->entries[i].id);
                break;
            default:
                kprintf(thread_command_error_message);
                break;
        }
    }
}

/*
 * InitThread: start the kernel-side service thread once. Bail with -1 if
 * the thread id top_thread_id is already > 0; CreateSema (create_semaphore,
 * maxCount 0xFF, initCount 0) into top_thread_semaphore; CreateThread
 * (create_thread) with entry topThread, stack top_thread_stack,
 * stackSize 0x400, gpReg &_gp (gp_base), initPriority 0, its id into
 * top_thread_id (DeleteSema and -1 on failure); clear top_thread_queue[0..1],
 * StartThread(tid, top_thread_queue), ChangeThreadPriority(GetThreadId(), 1);
 * return top_thread_id (re-read). Exact under 2.9-ee.
 *
 * Levers: Sony's real kernel.h structs -- ThreadParam is 12 ints with
 * `status` first (entry at +4, stack +8, stackSize +0xC, gpReg +0x10,
 * initPriority +0x14), SemaParam 6 ints -- which put the thread at sp+0
 * and the semaphore at sp+0x30 in a 0x80 frame (the old decode had a
 * 9-int struct with entry first); and the CreateSema result stored to
 * the global and the global tested, which gives retail's test of $v0
 * with the store in the bltz slot. Under 2.95.3 the CreateThread failure
 * block is laid out after the success path (48/212, same size).
 */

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

typedef struct {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    unsigned int attr;
    unsigned int option;
} SemaParam;

/* InitThread: makes the top thread and its semaphore once. Returns -1 when done already. */
int InitThread(void) {
    ThreadParam tp;
    SemaParam sp;
    int tid;

    if (top_thread_id > 0) {
        return -1;
    }
    sp.maxCount = 0xFF;
    sp.initCount = 0;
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
/* Deci2Call (syscall 0x7C) returns the result; the file's later
   `extern void Deci2Call(int, void *)` drops it, hence the alias. */
extern int Deci2Call_ret(int, void *) __asm__("func_00118E90");

/* libkernel sceDeci2Open(protocol, opt, handler): Deci2Call(1, {protocol,
   opt, handler, uncached &deci2_open_workspace}). Returning the call's value is
   what gives retail's schedule (tag complete before the stores, the &buf
   move ahead of the $ra save); the void spelling is 30/68. */
/* sceDeci2Open: returns Deci2Call's int result (Deci2Call is
   Deci2Call, declared void in this file, so it is reached through an
   alias). */
int sceDeci2Open(unsigned short protocol, void *opt, void *handler) {
    unsigned int buf[4];

    buf[0] = protocol;
    buf[1] = (unsigned int)opt;
    buf[2] = (unsigned int)handler;
    buf[3] = (unsigned int)&deci2_open_workspace | 0x20000000;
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
