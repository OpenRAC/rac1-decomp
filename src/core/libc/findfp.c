#include "common.h"
#include "structs/misc.h"
#include "core/newlib_types.h"
#include "core/libc/stdio_ops.h"
#include "core/libc/fvwrite_fwalk.h"
#include "core/libc/exit_fflush.h"

/*
 * core_text object 0x113A70-0x113B70. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * newlib's findfp.o (std, _cleanup_r, __sinit; the SDK's libc.a): the set-up
 * of stdin, stdout and stderr. Built with Sony's 2.9-ee (Makefile.sn,
 * EE29_CORE), like libc.a. Used only inside newlib, on the first print.
 */

void findfp_std(void *file, int flags, int fd, int reent) {
    FILE_nl *self = (FILE_nl *)file;
    self->_data = (void *)reent;
    self->_flags = flags;
    self->_file = fd;
    self->_read = (int (*)(void *, char *, int))__sread;
    self->_write = (int (*)(void *, const char *, int))__swrite;
    self->_seek = (long (*)(void *, long, int))__sseek;
    self->_close = (int (*)(void *))__sclose;
    self->_r = 0;
    self->_w = 0;
    self->_bf._base = 0;
    self->_lbfsize = 0;
    self->_cookie = self;
    self->_p = 0;
}

/* _cleanup_r: writes out every open file when the program ends. */
void _cleanup_r(void *reent) {
    _fwalk(reent, libc_fflush);
}

LINKER_REMNANT("asm/remnants/core_text", func_00113AD8);

/* __sinit: sets up stdin, stdout and stderr in the reent struct, puts them at the head of the list of files, and sets
   _cleanup_r as what exit has to run. */
void __sinit(void *reent) {
    struct _reent_nl *p = reent;
    FILE_nl *n0 = &p->__sf[0];

    p->__cleanup = (void (*)(struct _reent_nl *))_cleanup_r;
    p->__sdidinit = 1;
    findfp_std(n0, 4, 0, (int)p);
    findfp_std(&p->__sf[1], 9, 1, (int)p);
    findfp_std(&p->__sf[2], 10, 2, (int)p);
    p->__sglue._iobs = n0;
    p->__sglue._niobs = 3;
    p->__sglue._next = 0;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_00113B6C);
