#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "core/newlib_types.h"
#include "core/libc/stdio_ops.h"
#include "core/libc/lseek_malloc.h"
#include "core/libc/close_dtoa.h"
#include "core/libc/printf_rand.h"
#include "core/libc/write_wsetup.h"

/*
 * core_text object 0x1162B8-0x116CC0: the C library's stdio internals
 * (__sread, __swrite, __sseek, __sclose, ...), built with the game's
 * 2.95.3. The object starts where sprintf.c (00116248.c) ends; see the
 * note there.
 *
 * The string functions in between are used by the game (strcpy, strlen,
 * strcmp, strchr, strncpy); the stdio ones only by newlib.
 */

extern long __sseek(void *, void *, void *);
extern int __sclose(void *);

/* newlib's __sread: read for a FILE; moves the offset on, or marks it as unknown after an error. The call goes through
   a declaration that returns a long, as retail's caller saw it, while the function itself returns an int. */

int __sread(void *file, void *buf, void *n) {
    FILE_nl *s = (FILE_nl *)file;
    int r = reentrant_read((int *)s->_data, (void *)(int)s->_file, buf, n);
    if (r >= 0) {
        s->_offset += r;
    } else {
        s->_flags = (unsigned short)s->_flags & 0xEFFF;
    }
    return r;
}

/* newlib's __swrite: write for a FILE; a file opened to append goes to its end first. Calls _write_r through a
   declaration that returns a long, as __sread does. */

int __swrite(void *file, void *buf, void *n) {
    FILE_nl *s = file;
    if ((unsigned short)s->_flags & __SAPP) {
        _lseek_r(s->_data, (void *)(int)s->_file, (void *)0, (void *)2);
    }
    *(unsigned short *)&s->_flags &= 0xEFFF;
    return _write_r(s->_data, (void *)(int)s->_file, buf, n);
}

/* __sseek returns the long itself, and its error arm comes first, as in retail. */
extern long _lseek_r_long(int *errOut, void *a, void *b, void *c) __asm__("func_00114518");

/* newlib __sseek: lseek for a FILE; keeps the offset when it worked. */
long __sseek(void *file, void *offset, void *whence) {
    FILE_nl *s = (FILE_nl *)file;
    long r = _lseek_r_long((int *)s->_data, (void *)(int)s->_file, offset, whence);
    if (r == -1) {
        s->_flags = (unsigned short)s->_flags & 0xEFFF;
    } else {
        s->_offset = r;
        s->_flags = (unsigned short)s->_flags | __SOFF;
    }
    return r;
}

/* newlib's __sclose: close for a FILE. */
int __sclose(void *file) {
    FILE_nl *self = file;
    return _close_r(self->_data, self->_file);
}

ASM_FUNC("asm/handwritten/core_text", func_00116428);

ASM_FUNC("asm/handwritten/core_text", func_001165B8);

ASM_FUNC("asm/handwritten/core_text", func_001166FC);

ASM_FUNC("asm/handwritten/core_text", func_00116810);

ASM_FUNC("asm/handwritten/core_text", func_00116948);

ASM_FUNC("asm/handwritten/core_text", func_00116B00);

INCLUDE_ASM("asm/nonmatchings/core_text", func_00116CBC);
