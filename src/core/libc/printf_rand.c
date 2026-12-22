#include <stdarg.h>
#include "common.h"
#include "core/newlib_types.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/libc/vfprintf.h"
#include "core/kernel/libkernl_glue.h"
#include "data/executable.h"

/*
 * core_text object 0x116070-0x116248. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * newlib (the SDK's libc.a), six members back to back: printf.o, rand.o
 * (srand, rand), readr.o (_read_r), two of fdlibm's number tests
 * (isinf and isnan by what they do; one is named libc_isinf here)
 * and sbrkr.o (_sbrk_r). Built with Sony's 2.9-ee (Makefile.sn, EE29_CORE),
 * like libc.a.
 *
 * rand is the game's random numbers, called in 35 files; the seed is set at
 * the start of a level and by the sky. printf is called only by 989snd.
 */

extern void *_impure_ptr NOT_SDA;

LINKER_REMNANT("asm/remnants/core_text", func_00116070);

/* printf: vfprintf to stdout. _REENT is read once into a local, as in retail. */
int libc_printf(const char *fmt, ...) {
    int ret;
    va_list ap;
    struct _reent_nl *r = _impure_ptr;

    r->_stdout->_data = r;
    va_start(ap, fmt);
    ret = vfprintf(r->_stdout, fmt, ap);
    va_end(ap);
    return ret;
}

/* srand: sets the rand seed of _impure_ptr. */
void srand(int seed) {
    ((struct _reent_nl *)_impure_ptr)->_rand_next = seed;
}

/* rand: the next random number, from _rand_next of the reent struct: 0 to 0x7FFFFFFF. */
int rand(void) {
    return (((struct _reent_nl *)_impure_ptr)->_rand_next =
                ((struct _reent_nl *)_impure_ptr)->_rand_next * 1103515245 + 12345) &
           0x7FFFFFFF;
}

/* newlib _read_r: read, with its errno put in *ERROUT. */
int reentrant_read(int *errOut, void *a, void *b, void *c) {
    int r;
    SbrkErrno = 0;
    r = libc_glue_read(a, b, c);
    if (r == -1 && SbrkErrno != 0) {
        *errOut = SbrkErrno;
    }
    return r;
}

/*
 * The two functions below are fdlibm's, as newlib carries them:
 *
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 *
 * The do { } while (0) in each is fdlibm's own EXTRACT_WORDS macro, written out.
 */
typedef union {
    f64 value;
    struct {
        u32 lsw;
        u32 msw;
    } parts;
} ieee_double_shape_type;

/* Whether a double is infinite, by its bits.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/runtime/newlib/double_is_not_nan.c, double_is_not_nan. */
s32 libc_isinf(f64 x) {
    s32 hx;
    s32 lx;
    ieee_double_shape_type ew_u;

    do {
        ew_u.value = x;
        hx = ew_u.parts.msw;
        lx = ew_u.parts.lsw;
    } while (0);
    hx &= 0x7fffffff;
    hx |= (u32)(lx | (-lx)) >> 31;
    hx = 0x7ff00000 - hx;
    return 1 - (s32)(((u32)(hx | (-hx))) >> 31);
}

/* Whether a double is not a number, by its bits.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/math/classify_float_bits.c, ClassifyDoubleNaN. */
s32 libc_isnan(f64 x) {
    s32 hx;
    s32 lx;
    ieee_double_shape_type ew_u;

    do {
        ew_u.value = x;
        hx = ew_u.parts.msw;
        lx = ew_u.parts.lsw;
    } while (0);
    hx &= 0x7fffffff;
    hx |= (u32)(lx | (-lx)) >> 31;
    hx = 0x7ff00000 - hx;
    return (u32)hx >> 31;
}

/* newlib _sbrk_r: sbrk, with its errno put in *ERROUT. */
int _sbrk_r(int *errOut, int incr) {
    unsigned int r;
    SbrkErrno = 0;
    r = libc_glue_sbrk(incr);
    if (r == (unsigned int)-1 && SbrkErrno != 0) {
        *errOut = SbrkErrno;
    }
    return r;
}

INCLUDE_ASM("asm/nonmatchings/core_text", func_00116244);
