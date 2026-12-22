#include "common.h"
#include "structs/misc.h"
#include "core/newlib_types.h"
#include "core/startup/crt0.h"
#include "core/libc/findfp.h"

/*
 * core_text object 0x1138B8-0x113A70. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * newlib (the SDK's libc.a): exit.o (exit) and fflush.o (fflush), back
 * to back. Built with Sony's 2.9-ee (Makefile.sn, EE29_CORE), like
 * libc.a; both are newlib's own text.
 *
 * Only libmc calls exit, when its version does not fit the IOP module's.
 */

/* newlib's stdio types (sys/reent.h, 1999-2000), under local names. */

/* _impure_ptr, typed; the declaration in scope above is `void *`. */
extern struct _reent_nl *_impure_ptr NOT_SDA;

/* exit, newlib's text: runs the functions given to atexit, last one first, then the clean-up of stdio, then _exit. */
void libc_exit(int code) {
    register struct _atexit_nl *p;
    register int n;

    for (p = _impure_ptr->_atexit; p; p = p->_next)
        for (n = p->_ind; --n >= 0;)
            (*p->_fns[n])();
    if (_impure_ptr->__cleanup)
        (*_impure_ptr->__cleanup)(_impure_ptr);
    crt0_exit(code);
}

extern int _fwalk(struct _reent_nl *, int (*)(FILE_nl *));

/* fflush, newlib's text: writes out what FP has waiting; every open file when FP is NULL. */
int libc_fflush(FILE_nl *fp) {
    register unsigned char *p;
    register int n, t;

    if (fp == 0)
        return _fwalk(_impure_ptr, libc_fflush);

    do {
        if ((fp)->_data == 0)
            (fp)->_data = _impure_ptr;
        if (!(fp)->_data->__sdidinit)
            __sinit((fp)->_data);
    } while (0);

    t = fp->_flags;
    if ((t & __SWR) == 0 || (p = fp->_bf._base) == 0)
        return 0;
    n = fp->_p - p;             /* write this much */

    /*
     * Set these immediately to avoid problems with longjmp
     * and to allow exchange buffering (via setvbuf) in user
     * write function.
     */
    fp->_p = p;
    fp->_w = t & (__SLBF | __SNBF) ? 0 : fp->_bf._size;

    while (n > 0) {
        t = (*fp->_write)(fp->_cookie, (char *)p, n);
        if (t <= 0) {
            fp->_flags |= __SERR;
            return -1;              /* EOF */
        }
        p += t;
        n -= t;
    }
    return 0;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_00113A6C);
