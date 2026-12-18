#ifndef CORE_LIBC_STDIO_OPS_H
#define CORE_LIBC_STDIO_OPS_H

/* Functions defined in src/core/libc/stdio_ops.c. */

#include "common.h"

extern int __sclose(void *);
extern int __sread(void *, void *, void *);
extern long __sseek(void *, void *, void *);
extern int __swrite(void *, void *, void *);

#endif /* CORE_LIBC_STDIO_OPS_H */
