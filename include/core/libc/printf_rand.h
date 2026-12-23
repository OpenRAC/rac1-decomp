#ifndef CORE_LIBC_PRINTF_RAND_H
#define CORE_LIBC_PRINTF_RAND_H

/* Functions defined in src/core/libc/printf_rand.c. */

#include "common.h"

extern void *_sbrk_r(void *, int);
extern int libc_isinf(double);
extern int libc_printf(void *, ...);
extern int rand(void);
extern int libc_isnan(double);
extern long reentrant_read(void *, void *, void *, void *);
extern void srand(s32);

#endif /* CORE_LIBC_PRINTF_RAND_H */
