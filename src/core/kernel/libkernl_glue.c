#include "common.h"
#include "callees.h"
#include "structs/libc_stat.h"
#include "structs/misc.h"
#include "core/kernel/libkernl_glue.h"
#include "asm_functions/executable.h"
#include "core/kernel/tty_queue.h"

/*
 * core_text object 0x118A40-0x119328. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's EE kernel library (libkernl), three members back to back:
 * klib.o (the syscall stubs, CreateSema ... _InitTLB), glue.o (newlib's
 * system-call glue: write, read, close, lseek, sbrk, fstat, VSync ...)
 * and cache.o (SyncDCache, InvalidDCache). Built with Sony's 2.9-ee
 * (Makefile.sn, EE29_CORE), like the prebuilt libkernl.a.
 *
 * Offers: every system call of the kernel by name (threads, semaphores,
 * interrupt handlers, alarms, SIF DMA, caches, GS mode), the input and output
 * that newlib is built on, and the data cache write-back. Users in the game:
 * the movie player (threads and semaphores), InitOnce, the IOP module loader,
 * the stash, and flush_cache in 21 files that start DMA.
 */

ASM_FUNC("asm/handwritten/core_text", func_00118A40);

ASM_FUNC("asm/handwritten/core_text", func_00118A50);

ASM_FUNC("asm/handwritten/core_text", func_00118A60);

ASM_FUNC("asm/handwritten/core_text", func_00118A70);

ASM_FUNC("asm/handwritten/core_text", func_00118A80);

ASM_FUNC("asm/handwritten/core_text", func_00118A90);

ASM_FUNC("asm/handwritten/core_text", func_00118AA0);

ASM_FUNC("asm/handwritten/core_text", func_00118AB0);

ASM_FUNC("asm/handwritten/core_text", func_00118AC0);

ASM_FUNC("asm/handwritten/core_text", func_00118AD0);

ASM_FUNC("asm/handwritten/core_text", func_00118AE0);

ASM_FUNC("asm/handwritten/core_text", func_00118AF0);

ASM_FUNC("asm/handwritten/core_text", func_00118B00);

ASM_FUNC("asm/handwritten/core_text", func_00118B10);

ASM_FUNC("asm/handwritten/core_text", func_00118B20);

ASM_FUNC("asm/handwritten/core_text", func_00118B30);

ASM_FUNC("asm/handwritten/core_text", func_00118B40);

ASM_FUNC("asm/handwritten/core_text", func_00118B50);

ASM_FUNC("asm/handwritten/core_text", func_00118B60);

ASM_FUNC("asm/handwritten/core_text", func_00118B70);

ASM_FUNC("asm/handwritten/core_text", func_00118B80);

ASM_FUNC("asm/handwritten/core_text", func_00118B90);

ASM_FUNC("asm/handwritten/core_text", func_00118BA0);

ASM_FUNC("asm/handwritten/core_text", func_00118BB0);

ASM_FUNC("asm/handwritten/core_text", func_00118BC0);

ASM_FUNC("asm/handwritten/core_text", func_00118BD0);

ASM_FUNC("asm/handwritten/core_text", func_00118BE0);

ASM_FUNC("asm/handwritten/core_text", func_00118BF0);

ASM_FUNC("asm/handwritten/core_text", func_00118C00);

ASM_FUNC("asm/handwritten/core_text", func_00118C10);

ASM_FUNC("asm/handwritten/core_text", func_00118C20);

ASM_FUNC("asm/handwritten/core_text", func_00118C30);

ASM_FUNC("asm/handwritten/core_text", func_00118C40);

ASM_FUNC("asm/handwritten/core_text", func_00118C50);

ASM_FUNC("asm/handwritten/core_text", func_00118C60);

ASM_FUNC("asm/handwritten/core_text", func_00118C70);

ASM_FUNC("asm/handwritten/core_text", func_00118C80);

ASM_FUNC("asm/handwritten/core_text", func_00118C90);

ASM_FUNC("asm/handwritten/core_text", func_00118CA0);

ASM_FUNC("asm/handwritten/core_text", func_00118CB0);

ASM_FUNC("asm/handwritten/core_text", func_00118CC0);

ASM_FUNC("asm/handwritten/core_text", func_00118CD0);

ASM_FUNC("asm/handwritten/core_text", func_00118CE0);

ASM_FUNC("asm/handwritten/core_text", func_00118CF0);

ASM_FUNC("asm/handwritten/core_text", func_00118D00);

ASM_FUNC("asm/handwritten/core_text", func_00118D10);

ASM_FUNC("asm/handwritten/core_text", func_00118D20);

ASM_FUNC("asm/handwritten/core_text", func_00118D30);

ASM_FUNC("asm/handwritten/core_text", func_00118D40);

ASM_FUNC("asm/handwritten/core_text", func_00118D50);

ASM_FUNC("asm/handwritten/core_text", func_00118D60);

ASM_FUNC("asm/handwritten/core_text", func_00118D70);

ASM_FUNC("asm/handwritten/core_text", func_00118D80);

ASM_FUNC("asm/handwritten/core_text", func_00118D90);

ASM_FUNC("asm/handwritten/core_text", func_00118DA0);

ASM_FUNC("asm/handwritten/core_text", func_00118DB0);

ASM_FUNC("asm/handwritten/core_text", func_00118DC0);

ASM_FUNC("asm/handwritten/core_text", func_00118DD0);

ASM_FUNC("asm/handwritten/core_text", func_00118DE0);

ASM_FUNC("asm/handwritten/core_text", func_00118DF0);

ASM_FUNC("asm/handwritten/core_text", func_00118E00);

ASM_FUNC("asm/handwritten/core_text", func_00118E10);

ASM_FUNC("asm/handwritten/core_text", func_00118E20);

ASM_FUNC("asm/handwritten/core_text", func_00118E30);

ASM_FUNC("asm/handwritten/core_text", func_00118E40);

ASM_FUNC("asm/handwritten/core_text", func_00118E50);

ASM_FUNC("asm/handwritten/core_text", func_00118E60);

ASM_FUNC("asm/handwritten/core_text", func_00118E70);

ASM_FUNC("asm/handwritten/core_text", func_00118E80);

ASM_FUNC("asm/handwritten/core_text", func_00118E90);

ASM_FUNC("asm/handwritten/core_text", func_00118EA0);

ASM_FUNC("asm/handwritten/core_text", func_00118EB0);

extern int tty_initialized NOT_SDA;

/* Marks the TTY as not set up. */
void tty_reset_init_flag(void) {
    tty_initialized = 0;
}

/* VSync (glue.o): waits for the start of the next V-blank. Clears its bit in INTC_STAT, waits until the bit is set
 * again, and clears it once more so the next wait starts clean. The clears run with interrupts off. */
void wait_vblank_start(void) {
    int old;

    old = disable_interrupts();
    *(volatile unsigned int *)0x1000F000 = 4;
    __asm__ __volatile__("sync");
    if (old) {
        enable_interrupts();
    }
    while ((*(volatile unsigned int *)0x1000F000 & 4) == 0) {
    }

    old = disable_interrupts();
    *(volatile unsigned int *)0x1000F000 = 4;
    __asm__ __volatile__("sync");
    if (old) {
        enable_interrupts();
    }
}

/* VSync2 (glue.o): as VSync, but also ends when the kernel sets the flag given to SetVSyncFlag, which happens when an
 * interrupt handler has already cleared the bit. Returns the GS CSR that the kernel stored with the flag. */
long wait_vblank_csr(void) {
    volatile unsigned int flag;
    volatile long result;
    int old;

    flag = 0;
    SetVSyncFlag((unsigned int *)&flag, (long *)&result);

    old = disable_interrupts();
    *(volatile unsigned int *)0x1000F000 = 4;
    __asm__ __volatile__("sync");
    if (old) {
        enable_interrupts();
    }
    while ((*(volatile unsigned int *)0x1000F000 & 4) == 0 && flag == 0) {
    }

    old = disable_interrupts();
    *(volatile unsigned int *)0x1000F000 = 4;
    __asm__ __volatile__("sync");
    if (old) {
        enable_interrupts();
    }
    return result;
}


/* write for newlib: files 1 and 2 go to the DECI2 console, which is opened on first use; others fail. */
int libc_glue_write(int fd, int buf, int len) {
    if (fd == 1 || fd == 2) {
        if (tty_initialized == 0) {
            if (sceTtyInit() == 0) {
                return -1;
            }
            tty_initialized = 1;
        }
        return sceTtyWrite(buf, len);
    }
    return -1;
}

/* read for newlib: file 0 reads the DECI2 console, which is opened on first use; others fail. */
int libc_glue_read(int fd, int buf, int size) {
    if (fd == 0) {
        if (tty_initialized == 0) {
            if (sceTtyInit() == 0) {
                return -1;
            }
            tty_initialized = 1;
        }
        return sceTtyRead(buf, size);
    }
    return -1;
}

/* close for newlib: nothing to close. */
int libc_glue_close(int fd) {
    return -1;
}

/* lseek for newlib: a console has no position. */
int libc_glue_lseek(void *a, void *b, void *c) {
    return -1;
}

ASM_FUNC("asm/handwritten/core_text", func_00119110);

/* isatty for newlib: every file is a TTY. */
int libc_glue_isatty(void) {
    return 1;
}

/* fstat for newlib: every file is a character device, with block size 0. */
int libc_glue_fstat(void *fd, void *st) {
    Stat *stat = st;
    stat->st_blksize = 0;
    stat->st_mode = S_IFCHR;
    return 0;
}

ASM_FUNC("asm/handwritten/core_text", func_001191E0);

ASM_FUNC("asm/handwritten/core_text", func_00119288);

LINKER_REMNANT("asm/remnants/core_text", func_00119308);
