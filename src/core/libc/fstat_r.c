#include "common.h"
#include "structs/misc.h"
#include "data/executable.h"

/*
 * core_text object 0x114000-0x114060. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * newlib's fstatr.o (_fstat_r; the SDK's libc.a). Built with Sony's
 * 2.9-ee (Makefile.sn, EE29_CORE), like libc.a.
 *
 * Used only by __smakebuf (lseek_malloc.c).
 */

int _fstat_r(int *errOut, void *fd, void *st) {
    int r;
    SbrkErrno = 0;
    r = libc_glue_fstat(fd, st);
    if (r == -1 && SbrkErrno != 0) {
        *errOut = SbrkErrno;
    }
    return r;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_0011405C);
