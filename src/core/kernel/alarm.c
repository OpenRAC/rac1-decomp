#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"

/*
 * core_text object 0x11DDD0-0x11DF10. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's EE kernel library (libkernl), alarm.o: InitAlarm, which replaces
 * the kernel's alarm calls (SetAlarm and its relatives) with the library's
 * own. Only _InitSys (supplement_crt0.c) calls it. The users of alarms are
 * libcdvd and libmc, for short waits.
 */

ASM_FUNC("asm/handwritten/core_text", func_0011DDD0);

ASM_FUNC("asm/handwritten/core_text", func_0011DDE0);

/* kCopy of alarm.o: copies nbytes, rounded down to words, a word at a time; returns 0. */
int alarm_kCopy(int *dst, int *src, unsigned int nbytes) {
    unsigned int i;
    for (i = 0; i < nbytes >> 2; i++) {
        *dst++ = *src++;
    }
    return 0;
}

ASM_FUNC("asm/handwritten/core_text", func_0011DE28);

extern int alarm_syscall_patch_pairs[];
extern char alarm_kernel_patch_payload[];
extern char alarm_call_trampoline_payload[];

typedef struct {
    int number; /* of the system call */
    int entry; /* its function */
} SyscallPatch;

/* InitAlarm: puts the library's alarm code in the kernel. Nothing to do when the compare interrupt of timer 3 (T3_MODE,
   0x10001810, bit 8) is on already. Otherwise copies the code to kernel memory (0x80076000) and a small trampoline to
   low memory (0x82000), writes back the data cache and clears the instruction cache, and installs the system calls of
   alarm_syscall_patch_pairs. From the third pair on, the new get-entry call gives the function for the number. */
void InitAlarm(void) {
    int *t;
    SyscallPatch *p;
    unsigned int i;
    int old;

    if (*(volatile unsigned int *)0x10001810 & 0x100) {
        return;
    }

    t = alarm_syscall_patch_pairs;
    alarm_set_syscall(t[0], t[1]);
    alarm_kernel_copy((void *)0x80076000, alarm_kernel_patch_payload, 0x740);
    alarm_kernel_copy((void *)0x82000, alarm_call_trampoline_payload, 0x28);
    flush_cache(0);
    flush_cache(2);
    alarm_set_syscall(t[2], t[3]);

    p = (SyscallPatch *)(t + 4);
    for (i = 2; i < 8; i++) {
        old = alarm_get_syscall_entry(p->number);
        alarm_set_syscall(p->number, old);
        p++;
    }
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0011DF0C);
