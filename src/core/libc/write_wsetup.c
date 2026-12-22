#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/kernel/libkernl_glue.h"
#include "data/executable.h"
#include "core/newlib_types.h"
#include "core/libc/findfp.h"
#include "core/libc/free_malloc_trim.h"
#include "core/libc/lseek_malloc.h"

/*
 * core_text object 0x1188C8-0x118A40. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * newlib (the SDK's libc.a): writer.o (_write_r) and wsetup.o
 * (__swsetup), back to back. Built with Sony's 2.9-ee (Makefile.sn,
 * EE29_CORE), like libc.a.
 *
 * Used only inside newlib.
 */

int _write_r(int *errOut, void *fd, void *buf, void *len) {
    int r;
    SbrkErrno = 0;
    r = libc_glue_write(fd, buf, len);
    if (r == -1 && SbrkErrno != 0) {
        *errOut = SbrkErrno;
    }
    return r;
}

/* newlib's stdio types (sys/reent.h, 1999-2000), under local names. */

/* _impure_ptr, typed; the declaration in scope above is `void *`. */
extern struct _reent_nl *_impure_ptr NOT_SDA;

/*
 * __swsetup, newlib's text (stdio/wsetup.c): makes a FILE ready for its
 * first write. FREEUB and HASUB are written out.
 */
int libc_swsetup(FILE_nl *fp) {
    /* Make sure stdio is set up. */

    do {
        if ((fp)->_data == 0)
            (fp)->_data = _impure_ptr;
        if (!(fp)->_data->__sdidinit)
            __sinit((fp)->_data);
    } while (0);

    /*
     * If we are not writing, we had better be reading and writing.
     */

    if ((fp->_flags & __SWR) == 0) {
        if ((fp->_flags & __SRW) == 0)
            return -1;                      /* EOF */
        if (fp->_flags & __SRD) {
            /* clobber any ungetc data */
            if (((fp)->_ub._base != 0))     /* HASUB */
            {                               /* FREEUB */
                if ((fp)->_ub._base != (fp)->_ubuf)
                    _free_r(fp->_data, (char *)(fp)->_ub._base);
                (fp)->_ub._base = 0;
            }
            fp->_flags &= ~(__SRD | __SEOF);
            fp->_r = 0;
            fp->_p = fp->_bf._base;
        }
        fp->_flags |= __SWR;
    }

    /*
     * Make a buffer if necessary, then set _w.
     */
    if (fp->_bf._base == 0)
        __smakebuf(fp);

    if (fp->_flags & __SLBF) {
        /*
         * It is line buffered, so make _lbfsize be -_bufsize
         * for the putc() macro.  We will change _lbfsize back
         * to 0 whenever we turn off __SWR.
         */
        fp->_w = 0;
        fp->_lbfsize = -fp->_bf._size;
    } else
        fp->_w = fp->_flags & __SNBF ? 0 : fp->_bf._size;

    return 0;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_00118A34);
