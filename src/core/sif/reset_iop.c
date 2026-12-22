#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "core/kernel/libkernl_glue.h"
#include "core/sif/rpc.h"

/*
 * core_text object 0x11D0D0-0x11D700. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's EE kernel library (libkernl): the IOP reset (sceSifResetIop,
 * sceSifRebootIop, "rom0:UDNL "), the kernel patch for the TLB calls
 * (InitTLBFunctions) and the TLB setup (InitTLB, init_tlb_32mb,
 * "# TLB spad=0 kernel=1:%d ..."). Built with Sony's 2.9-ee
 * (Makefile.sn, EE29_CORE).
 *
 * InitOnce restarts the IOP with the image of the game's disc, IOPRP243.IMG,
 * so the sound, pad, card and disc modules find the version they need.
 */

typedef struct {
    u64 psize : 8;
    u64 dsize : 24;
    u64 dest : 32;
    s32 cid;
    u32 opt;
} SifCmdHeader;

typedef struct {
    SifCmdHeader header;
    s32 arglen;
    s32 mode;
    char arg[80];
} SifResetPacket;

typedef struct {
    u32 data;
    u32 addr;
    s32 size;
    s32 mode;
} SifDmaData;

extern SifResetPacket sif_reset_iop_packet;

extern u32 sce_sif_get_reg_u(u32 reg) __asm__("func_00118E70");

extern void sceSifWriteBackDCache(void *p, s32 size);

/* sceSifResetIop: like sceSifRebootIop (sce_sif_reboot_iop) but with a caller
   -supplied argument string and reboot mode. Adapted from Lombyte's project (GPL-3.0)
   for PAL. */
s32 sceSifResetIop(const char *arg, s32 mode) {
    SifDmaData dma;
    u32 addr;
    s32 arglen;

    sce_sif_stop_dma();
    addr = sce_sif_get_reg_u(SIF_SYSREG_SUBADDR);
    sif_reset_iop_packet.mode = mode;
    for (arglen = 0; arg[arglen] != 0; arglen++) {
        sif_reset_iop_packet.arg[arglen] = arg[arglen];
    }
    sif_reset_iop_packet.header.dest = 0;
    sif_reset_iop_packet.arglen = arglen;
    sif_reset_iop_packet.header.cid = SIF_CMD_RESET_CMD;
    sif_reset_iop_packet.header.dsize = 0;
    sif_reset_iop_packet.header.psize = sizeof(SifResetPacket);
    dma.data = (u32)&sif_reset_iop_packet;
    dma.addr = addr;
    dma.size = sizeof(SifResetPacket);
    dma.mode = SIF_DMA_ERT | SIF_DMA_INT_O;
    sceSifWriteBackDCache(&sif_reset_iop_packet, sizeof(SifResetPacket));
    sce_sif_set_reg(SIF_REG_SMFLAG, SIF_STAT_BOOTEND);
    if (sce_sif_set_dma(&dma, 1)) {
        sce_sif_set_reg(SIF_REG_SMFLAG, SIF_STAT_SIFINIT);
        sce_sif_set_reg(SIF_REG_SMFLAG, SIF_STAT_CMDINIT);
        sce_sif_set_reg(SIF_SYSREG_RPCINIT, 0);
        sce_sif_set_reg(SIF_SYSREG_SUBADDR, 0);
        return 1;
    }
    return 0;
}

/* sceSifSyncIop: 1 when the IOP has finished its reset. */
int sce_sif_sync_iop(void) {
    if (sce_sif_get_reg(SIF_REG_SMFLAG) & SIF_STAT_BOOTEND) {
        tty_reset_init_flag();
        return 1;
    }
    return 0;
}

extern char iop_reboot_udnl_prefix[];   /* "rom0:UDNL " */
extern char iop_reboot_parameter_too_long_format[];
extern void scePrintf();
extern void sceSifInitRpc(int);
extern void sceSifExitRpc(void);

/* sceSifRebootIop: reset the IOP with "rom0:UDNL " + img (at most 80
   bytes together, with the ending 0). Adapted from Lombyte's project (GPL-3.0) for PAL. */
int sce_sif_reboot_iop(char *img) {
    char *prefix = iop_reboot_udnl_prefix;
    char param[80];
    char *p;
    char *d;

    p = img;
    while (*p) {
        p++;
    }
    if ((unsigned int)(p + 11 - img) > 80) {
        scePrintf(iop_reboot_parameter_too_long_format, img);
        return 0;
    }
    sceSifInitRpc(0);
    sceSifExitRpc();
    d = param;
    while (*prefix) {
        *d++ = *prefix++;
    }
    while (*img) {
        *d++ = *img++;
    }
    *d = 0;
    return sceSifResetIop(param, 0);
}

LINKER_REMNANT("asm/remnants/core_text", func_0011D358);

ASM_FUNC("asm/handwritten/core_text", func_0011D360);

/* kCopy of the TLB module: copies nbytes, rounded down to words, a word at a time; returns 0. */
int tlbfunc_kcopy(int *dst, int *src, unsigned int nbytes) {
    unsigned int i;
    for (i = 0; i < nbytes >> 2; i++) {
        *dst++ = *src++;
    }
    return 0;
}

ASM_FUNC("asm/handwritten/core_text", func_0011D3A8);

ASM_FUNC("asm/handwritten/core_text", func_0011D3B8);

extern int tlb_syscall_registration_pairs[];
extern char tlb_init_syscall_payload[];
extern int saved_syscall_3_handler;

/* InitTLBFunctions: puts the library's TLB code in the kernel, as InitAlarm does for alarms. Copies it to kernel memory
   (0x80075000), writes back the data cache and clears the instruction cache, and installs the system calls of
   tlb_syscall_registration_pairs. From the fourth pair on, the new get-entry call gives the function for the number.
   Keeps the function of system call 3 in saved_syscall_3_handler. */
typedef struct {
    int number;
    int handler;
} SyscallPair;

#define TLB_CODE_IN_KERNEL 0x80075000
#define TLB_CODE_SIZE 816

extern void set_syscall_v(int, int) __asm__("func_0011D3B8");

/* set_syscall is reached through its void declaration here: it returns nothing. */
int InitTLBFunctions(void) {
    int *pairs = tlb_syscall_registration_pairs;
    SyscallPair *p;
    unsigned int i;
    int old;
    int r;

    set_syscall_v(pairs[0], pairs[1]);
    kcopy((void *)TLB_CODE_IN_KERNEL, tlb_init_syscall_payload, TLB_CODE_SIZE);
    flush_cache(0);
    flush_cache(2);
    set_syscall_v(pairs[2], pairs[3]);
    set_syscall_v(pairs[4], pairs[5]);

    p = (SyscallPair *)(pairs + 6);
    for (i = 3; i < 8; i++) {
        old = get_entry_address(p->number);
        set_syscall_v(p->number, old);
        p++;
    }

    r = get_entry_address(3);
    saved_syscall_3_handler = r;
    return r;
}

ASM_FUNC("asm/handwritten/core_text", func_0011D490);

/* InitTLB: sets up the TLB for the size of the memory: this library's layout (init_tlb_32mb) for the 32 MB of a retail
   console, the kernel's own routine otherwise (development kits have more). */
int InitTLB(void) {
    if (get_memory_size() == 32 * 1024 * 1024) {
        return init_tlb_32mb();
    } else {
        return kernel_init_tlb();
    }
}

ASM_FUNC("asm/handwritten/core_text", func_0011D4E0);

INCLUDE_ASM("asm/nonmatchings/core_text", func_0011D6D4);
