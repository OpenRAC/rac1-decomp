#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"

/*
 * core_text object 0x11DBE8-0x11DD68. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's EE kernel library (libkernl), libosd.o: PatchIsNeeded and
 * InitExecPS2, with their own stubs for two system calls. On the first
 * consoles the kernel's ExecPS2 has a fault, and this puts a repaired one in
 * kernel memory (public ps2sdk notes say the same of its own patch). Only
 * _InitSys (supplement_crt0.c) calls it.
 */

ASM_FUNC("asm/handwritten/core_text", func_0011DBE8);

ASM_FUNC("asm/handwritten/core_text", func_0011DBF8);

/* kCopy of libosd.o: copies nbytes, rounded down to words, a word at a time; returns 0. */
int osd_kCopy(int *dst, int *src, unsigned int nbytes) {
    unsigned int i;
    for (i = 0; i < nbytes >> 2; i++) {
        *dst++ = *src++;
    }
    return 0;
}

ASM_FUNC("asm/handwritten/core_text", func_0011DC40);

/* PatchIsNeeded: is this one of the first kernels? Bits 13-15 of the system settings word (ConfigParam) hold a version
   that those kernels do not keep: write 1 there, read it back and restore the old word. 1 when it reads back as 0. */
int PatchIsNeeded(void) {
    unsigned int saved;
    unsigned int cur;
    get_osd_config_param(&saved);
    cur = (saved & 0xFFFF1FFF) | 0x2000;
    set_osd_config_param(&cur);
    get_osd_config_param(&cur);
    set_osd_config_param(&saved);
    return ((cur >> 13) & 7) == 0;
}

extern int exec_ps2_syscall_patch_pairs[];
extern char exec_ps2_patch_data[];
extern int PatchIsNeeded(void);

typedef struct {
    int num;
    int fn;
} SysEnt;

/* InitExecPS2: on a kernel that needs it, copies the repaired routine to kernel memory at 0x80074000 and installs the
   {number, function} pairs of exec_ps2_syscall_patch_pairs as system calls. The function of the third pair is what
   the new get-entry call returns for its number. */
void InitExecPS2(void) {
    SysEnt *t;
    unsigned int i;

    if (PatchIsNeeded() == 0) {
        return;
    }
    t = (SysEnt *)exec_ps2_syscall_patch_pairs;
    osd_set_syscall(t[0].num, t[0].fn);
    osd_kernel_copy((int)0x80074000, exec_ps2_patch_data, 0x7A8);
    flush_cache(0);
    flush_cache(2);
    osd_set_syscall(t[1].num, t[1].fn);
    for (i = 2; i < 3; i++) {
        osd_set_syscall(t[i].num, osd_get_syscall_entry(t[i].num));
    }
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0011DD64);
