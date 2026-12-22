#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "core/sif/reset_iop.h"
#include "core/kernel/threads_deci2.h"
#include "core/kernel/alarm.h"
#include "core/kernel/exec_patch.h"

/*
 * core_text object 0x11D960-0x11DBE8. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's EE kernel library (libkernl): diei.o (DIntr, EIntr) and
 * initsys.o (supplement_crt0, kCopy, kFindAddress, FindAddress,
 * InitSystemCallTableAddress, _InitSys). Built with Sony's 2.9-ee
 * (Makefile.sn, EE29_CORE), like the prebuilt libkernl.a.
 *
 * Offers: interrupts off and on, and the start of the kernel library. crt0
 * runs _InitSys before main. In the game, InitOnce and the movie player's
 * buffers (src/game/movie/) turn interrupts off and on.
 */

ASM_FUNC("asm/handwritten/core_text", func_0011D960);

ASM_FUNC("asm/handwritten/core_text", func_0011D9A8);

extern int FirstSemaphore;
extern int SecondSemaphore;

/* Run by _InitSys: makes the semaphores the kernel library needs. */
void supplement_crt0(void) {
    int a[8];
    int b[8];
    a[1] = 1;
    a[2] = 1;
    b[1] = 1;
    b[2] = 1;
    FirstSemaphore = create_semaphore(a);
    SecondSemaphore = create_semaphore(b);
}

/* kCopy: copies nbytes, rounded down to words, a word at a time; returns 0. Every kernel module has its own copy of
   this helper: tlbfunc_kcopy (reset_iop.c), osd_kCopy (exec_patch.c), alarm_kCopy (alarm.c) and, by bytes,
   exit_kCopy (exit.c). */
int kCopy(int *dst, int *src, unsigned int nbytes) {
    unsigned int i;
    for (i = 0; i < nbytes >> 2; i++) {
        *dst++ = *src++;
    }
    return 0;
}

/* kFindAddress (libkernl.a:initsys.o): scan the words from p up to, not
 * including, end for val; returns the matching address, or 0 if the scan
 * reaches end. */
int *kFindAddress(int *p, int *end, int val) {
    while (*p != val && p < end)
        p++;
    if (!(p < end))
        p = 0;
    return p;
}

ASM_FUNC("asm/handwritten/core_text", func_0011DA80);

LINKER_REMNANT("asm/remnants/core_text", func_0011DA90);

extern int syscall_table_address_init_bindings[];
extern int initsys_kernel_scan_address;

/* InitSystemCallTableAddress (initsys.o): finds the kernel's table of system calls. It installs kFindAddress and
   kCopy as system calls 0x83 and 0x5A (the pairs in syscall_table_address_init_bindings) and then looks for their
   addresses in the kernel's memory. A table entry is a word, so taking off 4 x the call's number gives where the table
   would start. When both give the same start it is the table, and goes in initsys_kernel_scan_address; until then the
   one that is behind looks further. The compare has to be unsigned. */
void InitSystemCallTableAddress(void) {
    unsigned int a, b;
    int p1, p2;

    initsys_set_syscall(syscall_table_address_init_bindings[0], syscall_table_address_init_bindings[1]);
    initsys_set_syscall(syscall_table_address_init_bindings[2], syscall_table_address_init_bindings[3]);

    p1 = find_address(0x80000000, 0x80080000, (void *)kFindAddress);
    p2 = find_address(0x80000000, 0x80080000, (void *)kCopy);
    a = p1 - 0x20C;
    b = p2 - 0x168;
    while (a != b) {
        if (a < b) {
            p1 = find_address(p1 + 4, 0x80080000, (void *)kFindAddress);
            a = p1 - 0x20C;
        } else {
            p2 = find_address(p2 + 4, 0x80080000, (void *)kCopy);
            b = p2 - 0x168;
        }
    }
    initsys_kernel_scan_address = a;
}

ASM_FUNC("asm/handwritten/core_text", func_0011DB98);

extern void supplement_crt0(void);
extern void InitSystemCallTableAddress(void);

/* _InitSys (initsys.o): the start of the kernel library, run once by crt0: the semaphores, the system call table, and
   the kernel patches for alarms, threads, ExecPS2 and the TLB. */
void _InitSys(void) {
    supplement_crt0();
    InitSystemCallTableAddress();
    InitAlarm();
    InitThread();
    InitExecPS2();
    InitTLBFunctions();
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0011DBE4);
