#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "core/sif/reset_iop.h"

/*
 * core_text object 0x11DD68-0x11DDD0. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's EE kernel library (libkernl), exit.o: kCopy (the byte
 * version), a TLB re-init stub and Exit. Built with Sony's 2.9-ee
 * (Makefile.sn, EE29_CORE), like the prebuilt libkernl.a, which emits
 * both of its tail calls natively. Only crt0's _exit calls Exit.
 */

/* kCopy of exit.o: copies n bytes one at a time; returns 0. */
int exit_kCopy(char *dst, char *src, unsigned int n) {
    unsigned int i;
    for (i = 0; i < n; i++) {
        *dst++ = *src++;
    }
    return 0;
}

/* Sets the TLB up again, as the kernel expects it when a program ends. */
void exit_reinit_tlb(void) {
    InitTLB();
}

/* Exit: sets the TLB up again, then leaves the program through the kernel's own Exit call. */

void Exit(int status) {
    exit_reinit_tlb();
    kernel_exit(status);
}

LINKER_REMNANT("asm/remnants/core_text", func_0011DDC8);
