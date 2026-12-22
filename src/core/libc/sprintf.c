#include <stdarg.h>
#include "common.h"
#include "structs/misc.h"
#include "core/newlib_types.h"
#include "core/libc/vfprintf.h"

/*
 * core_text object 0x116248-0x1162B8: the C library's sprintf.c. Retail
 * leaves no linker fill after it (it ends 8-byte aligned), so the object
 * boundary at 0x1162B8 comes from the code: sprintf matches only under
 * Sony's 2.9-ee (Makefile.sn, EE29_CORE), and the stdio functions after
 * it (stdio_ops.c) only under the game's 2.95.3 (2.9-ee turns __sclose
 * into a tail call, which retail's is not).
 *
 * The game's text formatting: 15 files use it (menus, counters, file names).
 */

extern void *_impure_ptr NOT_SDA; /* _impure_ptr */

/* sprintf: vfprintf into a string FILE of unbounded size, then terminate
   the string. */
int sprintf(char *str, const char *fmt, ...) {
    int ret;
    va_list ap;
    FILE_nl f;

    f._flags = __SWR | __SSTR;
    f._bf._base = f._p = (unsigned char *)str;
    f._bf._size = f._w = 0x7FFFFFFF;
    f._data = _impure_ptr;
    va_start(ap, fmt);
    ret = vfprintf(&f, fmt, ap);
    va_end(ap);
    *f._p = 0;
    return ret;
}
