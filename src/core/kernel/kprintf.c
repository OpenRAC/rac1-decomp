#include <stdarg.h>
#include "common.h"
#include "callees.h"
#include "structs/misc.h"
#include "asm_functions/executable.h"
#include "data/executable.h"
#include "core/kernel/threads_deci2.h"
#include "core/sif/rpc.h"
#include "structs/dma_regs.h"
#include "core/kernel/semaphore.h"

/*
 * core_text object 0x119D88-0x11CCE0. Boundaries are retail's linker fill
 * (0xCDCDCDCD) between objects; see docs/history/decomp-progress.md.
 *
 * Sony's EE kernel library (libkernl), several of its modules back to
 * back: kprintf.o (kprintf and scePrintf over the print core
 * kprintf_format), sifcmd.o (the command handler tables and
 * sceSifSendCmd), sifrpc.o (the RPC packets, sceSifBindRpc,
 * sceSifCallRpc), the IOP file calls (sceOpen, sceClose, sceRead, ... over
 * a table of 32 files) and the IOP heap calls. Built with Sony's 2.9-ee
 * like the rest of the SDK (Makefile.sn, EE29_CORE).
 *
 * SIF is the link between the EE and the IOP: a command is a small packet,
 * and an RPC (remote call) is a command to a server on the IOP plus its
 * answer. libcdvd, libmc, libpad2, libdbc and 989snd all sit on the RPC
 * calls. In the game, InitOnce starts the layer, LoadIRXModule uses the IOP
 * heap, the stash (src/game/system/stash.c) has its own RPC server, and the
 * debug menu and screenshots use the files of the host PC.
 */

/* kputchar (kprintf.o): waits until the serial port is free (status 0x1000F130, bit 0x8000), writes C to its data port
   (0x1000F180) and returns it. The store is not volatile and its address goes through an empty asm, as in retail. */
int kputchar(int c) {
    unsigned char *p;

    while (*(volatile unsigned int *)0x1000F130 & 0x8000)
        ;
    __asm__("" : "=r"(p) : "0"(0x1000F180));
    *p = c;
    return c;
}

extern int deci2_buffered_byte_count;
extern char deci2_output_buffer[];

/* deci2Putchar (kprintf.o): prints on the DECI2 console. Collects characters in deci2_output_buffer and sends them at
   the end of a line or when 126 are waiting. */
void deci2Putchar(int c) {
    int count = deci2_buffered_byte_count;

    if (count >= 0x7E) {
        deci2_buffered_byte_count = 0;
        deci2_output_buffer[0x7F] = 0;
        kputs(deci2_output_buffer);
        count = deci2_buffered_byte_count;
    }
    if (c == '\n') {
        deci2_buffered_byte_count = 0;
        deci2_output_buffer[count] = c;
        deci2_output_buffer[count + 1] = 0;
        kputs(deci2_output_buffer);
    } else {
        deci2_buffered_byte_count = count + 1;
        deci2_output_buffer[count] = c;
    }
}

extern int kputchar(int c);

/* serialPutchar (kprintf.o): prints on the serial port; a line feed becomes a carriage return and a line feed. */
void serialPutchar(int c) {
    if (c == '\n') {
        kputchar(0xD);
        kputchar(0xA);
    } else {
        kputchar(c);
    }
}

/* Float printer: extract the exponent and hidden mantissa bit, retain two
   guard bits when shifting right, and round up when both are set.
   Uses the target compiler's 64-bit long and R5900 shift semantics. */
int kprintf_ftoi(unsigned long bits) {
    long exponent = (long)((bits << 1) >> 53);
    exponent -= 1075;
    if (exponent < -53)
        return 0;
    if (exponent >= 13)
        return 9999;
    bits = (bits << 12) >> 12;
    bits |= 1UL << 52;
    if (exponent < 0) {
        exponent = -exponent;
        bits >>= (int)(exponent - 2);
        if ((bits & 3) == 3)
            bits = (bits >> 2) + 1;
        else
            bits >>= 2;
    } else {
        bits <<= (int)exponent;
    }
    return (int)bits;
}

extern void (*kprintf_putchar_hook)(s32); /* where kprintf sends its characters */
extern long double_to_u64(double);
extern void kprintf(const char *, ...);

/* printfloat (libkernl.a:kprintf.o): the kprintf %f formatter. Prints a
   leading '-' through the putchar hook (kprintf_putchar_hook) if negative, then
   normalises the magnitude into [0.1, 1.0) by repeated *10 (if it
   started below 0.1) or /10 (if at or above 1.0), counting the power of
   ten removed in exp10, scales the mantissa to an integer (*1000000,
   double_to_u64, then ftoi = kprintf_ftoi) and prints it as "0.%d",
   followed by the exponent as "e+%d" or "e%d" (%d supplies the '-' for
   a negative exponent itself).
   BUG: double_to_u64 gives a whole number, but kprintf_ftoi takes the bits of
   a double. Such a small number is 0 there, so the digits are always "0.0".

   The magnitude is checked, then rescaled, in nested `if (v < 0.1)
   { while (v < 0.1) ... }`: retail keeps a separate 0.1 for each. Its
   three format strings and its constants open this object's .rodata
   (significand_format-printfloat_mantissa_scale), followed by _printf's jump table
   (jtbl_001528B0): the strings are literals so that the table lands
   16-aligned at its retail address (config/core_rodata.txt). */
void printfloat(double v) {
    int exp10 = 0;
    int digits;

    if (v < 0.0) {
        v = -v;
        kprintf_putchar_hook('-');
    }
    if (v < 0.1) {
        while (v < 0.1) {
            v = v * 10.0;
            exp10--;
        }
    } else if (v >= 1.0) {
        while (v >= 1.0) {
            v = v / 10.0;
            exp10++;
        }
    }
    digits = kprintf_ftoi(double_to_u64(v * 1000000.0));
    kprintf("0.%d", digits);
    if (exp10 >= 0) {
        kprintf("e+%d", exp10);
    } else {
        kprintf("e%d", exp10);
    }
}

extern s32 disable_interrupts(void);
extern s32 enable_interrupts_A0A0(void) __asm__("func_0011D9A8");
extern void printfloat_A0A0(double) __asm__("func_00119F38");

/* _printf: the printf of the kernel library, behind kprintf and scePrintf: walks FMT, takes each argument from the
   8-byte slots at AP and sends each character to kprintf_putchar_hook, with interrupts off meanwhile.
   Adapted from Lombyte's project (GPL-3.0): src/sdk/debug/printf_impl.c, _printf. */
int kprintf_format(const char *fmt, va_list ap) {
    char buf[32];
    char *pad;
    char *p;
    s32 mod;
    s32 n;
    unsigned long d;
    u8 ch;
    char second;
    s64 v;
    s32 ie;

    ie = disable_interrupts();
    for (; *fmt != 0; fmt++) {
        p = (char *)fmt;
        pad = 0;
        mod = 0;
        if (*fmt == '%') {
        again:
            fmt++;
            switch ((char)(*fmt - '0')) {
                case 0:
                    n = fmt[1] - '0';
                    second = fmt[2];
                    if ((u8)n < 10) {
                        if ((u32)(second - '0') < 10) {
                            n = n * 10 + (second - '0');
                            fmt += 2;
                            if (n >= 32) {
                                n = 31;
                            }
                        } else {
                            fmt += 1;
                        }
                        pad = &buf[31 - n];
                        while (n > 0) {
                            buf[31 - n] = '0';
                            n--;
                        }
                        goto again;
                    }
                    goto again;
                case 'l' - '0':
                    mod = 'l';
                    goto again;
                case 'h' - '0':
                    mod = 'h';
                    goto again;
                case 'o' - '0':
                    if (mod == 'l') {
                        v = (ap += 8, *(s64 *)(ap - 8));
                    } else if (mod == 'h') {
                        v = (ap += 8, *(u16 *)(ap - 8));
                    } else {
                        v = (ap += 8, *(u32 *)(ap - 8));
                    }
                    p = &buf[31];
                    *p = 0;
                    if (v == 0) {
                        *--p = '0';
                    } else {
                        do {
                            *--p = (v & 7) + '0';
                            v = (u64)v >> 3;
                        } while (v != 0);
                    }
                    if (pad != 0 && pad < p) {
                        p = pad;
                    }
                    while (*p != 0) {
                        kprintf_putchar_hook(*p++);
                    }
                    break;
                case 'x' - '0':
                    if (mod == 'l') {
                        v = (ap += 8, *(s64 *)(ap - 8));
                    } else if (mod == 'h') {
                        v = (ap += 8, *(u16 *)(ap - 8));
                    } else {
                        v = (ap += 8, *(u32 *)(ap - 8));
                    }
                    p = &buf[31];
                    *p = 0;
                    if (v == 0) {
                        *--p = '0';
                    } else {
                        do {
                            d = v & 0xF;
                            if (d < 10) {
                                *--p = d + '0';
                            } else {
                                *--p = d + 'a' - 10;
                            }
                            v = (u64)v >> 4;
                        } while (v != 0);
                    }
                    if (pad != 0 && pad < p) {
                        p = pad;
                    }
                    while (*p != 0) {
                        kprintf_putchar_hook(*p++);
                    }
                    break;
                case 'd' - '0':
                    if (mod == 'l') {
                        v = (ap += 8, *(s64 *)(ap - 8));
                    } else if (mod == 'h') {
                        v = (ap += 8, *(s16 *)(ap - 8));
                    } else {
                        v = (ap += 8, *(s32 *)(ap - 8));
                    }
                    p = &buf[31];
                    *p = 0;
                    if (v == 0) {
                        *--p = '0';
                    } else {
                        if (v < 0) {
                            v = -v;
                            kprintf_putchar_hook('-');
                        }
                        while (v != 0) {
                            *--p = v % 10 + '0';
                            v = v / 10;
                        }
                    }
                    if (pad != 0 && pad < p) {
                        p = pad;
                    }
                    while (*p != 0) {
                        kprintf_putchar_hook(*p++);
                    }
                    break;
                case 'u' - '0':
                    if (mod == 'l') {
                        v = (ap += 8, *(s64 *)(ap - 8));
                    } else if (mod == 'h') {
                        v = (ap += 8, *(u16 *)(ap - 8));
                    } else {
                        v = (ap += 8, *(u32 *)(ap - 8));
                    }
                    p = &buf[31];
                    *p = 0;
                    if (v == 0) {
                        *--p = '0';
                    } else {
                        do {
                            *--p = (u64)v % 10 + '0';
                            v = (u64)v / 10;
                        } while (v != 0);
                    }
                    if (pad != 0 && pad < p) {
                        p = pad;
                    }
                    while (*p != 0) {
                        kprintf_putchar_hook(*p++);
                    }
                    break;
                case 'e' - '0':
                case 'f' - '0': {
                    f32 f = (ap += 8, *(f32 *)(ap - 8));
                    if (f == 0.0f) {
                        kprintf_putchar_hook('0');
                    } else {
                        printfloat_A0A0(f);
                    }
                } break;
                case 's' - '0': {
                    char *string = (ap += 8, *(char **)(ap - 8));
                    if (*string == 0) {
                        kprintf_putchar_hook('(');
                        kprintf_putchar_hook('n');
                        kprintf_putchar_hook('u');
                        kprintf_putchar_hook('l');
                        kprintf_putchar_hook('l');
                        kprintf_putchar_hook(')');
                    } else {
                        p = string;
                        if (*p != 0) {
                            do {
                                kprintf_putchar_hook(*p++);
                            } while (*p != 0);
                        }
                    }
                    break;
                }
                case 'c' - '0':
                    v = (ap += 8, *(char *)(ap - 8));
                    kprintf_putchar_hook(v);
                    break;
                default:
                    break;
            }
        } else {
            kprintf_putchar_hook(*fmt);
        }
    }
    if (ie != 0) {
        enable_interrupts_A0A0();
    }
}

extern int kprintf_format(const char *, va_list);

/* kprintf: prints through kprintf_putchar_hook, the serial port at the start. */
void kprintf(const char *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    kprintf_format(fmt, ap);
    va_end(ap);
}

extern void deci2Putchar();

/* scePrintf: as kprintf, but on the DECI2 console: the print hook is deci2Putchar while it runs. */
int scePrintf(const char *fmt, ...) {
    va_list ap;
    void (*saved)(s32) = kprintf_putchar_hook;
    int ret;

    kprintf_putchar_hook = (void (*)(s32))deci2Putchar;
    va_start(ap, fmt);
    ret = kprintf_format(fmt, ap);
    va_end(ap);
    kprintf_putchar_hook = saved;
    return ret;
}

typedef struct {
    void (*f)(void *, void *);
    void *arg;
} Hnd;
/* The state of the SIF command layer (sif_cmd_data). */
typedef struct {
    void *pktbuf; /* 0x00: the receive buffer */
    void *cmdbuf; /* 0x04: a second buffer; only stored */
    int iopbuf; /* 0x08: the IOP's receive buffer */
    void *sys_handlers; /* 0x0C */
    int nr_sys_handlers; /* 0x10 */
    int usr_handlers; /* 0x14 */
    int nr_usr_handlers; /* 0x18 */
    int *sregs; /* 0x1C */
} CmdData;
/* A SIF command: the header, then its data. */
typedef struct {
    char header[12];
    int opt; /* 0x0C */
    void *data; /* 0x10: first word */
    int data2; /* 0x14 */
} CmdPkt;

/* SIF command handler: sets a SIF software register from the IOP. */
void sif_cmd_set_sreg_handler(void *packet, void *cmd_data) {
    int idx = (int)((CmdPkt *)packet)->data;
    int val = ((CmdPkt *)packet)->data2;
    int *arr = ((CmdData *)cmd_data)->sregs;
    arr[idx] = val;
}

/* SIF command handler: the IOP gives its receive buffer address. */
int sif_cmd_change_addr_handler(void *packet, void *cmd_data) {
    int v = (int)((CmdPkt *)packet)->data;
    ((CmdData *)cmd_data)->iopbuf = v;
    return v;
}

extern int sif_sregs[];

/* sceSifGetSreg: the value of SIF software register N. */
int sceSifGetSreg(int reg) {
    return sif_sregs[reg];
}

LINKER_REMNANT("asm/remnants/core_text", func_0011A770);

extern int sif_cmd_init_done;
extern int sif_cmd_dmac_handler_id;
extern int disable_interrupts(void);
extern void enable_interrupts(void);
extern void flush_cache(int);
extern void sce_sif_set_dchain(void);
extern int add_dmac_handler(int, void *, int);
extern void enable_dmac_atomic(int);
extern void sif_cmd_intr_handler(void);
extern unsigned char sif_cmd_receive_buffer[];
extern unsigned char sif_cmd_second_buffer[];
extern CmdData sif_cmd_data;
extern Hnd sif_system_handlers[];
extern CmdPkt sif_init_packet;

/* sceSifInitCmd: sets up the SIF command layer once: buffers, handler tables and the DMA interrupt. */
void sceSifInitCmd(void) {
    int i;
    unsigned t5, t6;
    disable_interrupts();
    if (sif_cmd_init_done != 0) {
        enable_interrupts();
        return;
    }
    sif_cmd_init_done = 1;
    t6 = (unsigned)sif_cmd_receive_buffer | UNCACHED_SEGMENT;
    t5 = (unsigned)sif_cmd_second_buffer | UNCACHED_SEGMENT;
    sif_cmd_data.pktbuf = (void *)t6;
    sif_cmd_data.cmdbuf = (void *)t5;
    sif_cmd_data.iopbuf = 0;
    sif_cmd_data.sys_handlers = sif_system_handlers;
    sif_cmd_data.nr_sys_handlers = 0x20;
    sif_cmd_data.usr_handlers = 0;
    sif_cmd_data.nr_usr_handlers = 0;
    sif_cmd_data.sregs = sif_sregs;
    for (i = 0; i < 32; i++) {
        sif_system_handlers[i].f = 0;
        sif_system_handlers[i].arg = 0;
    }
    for (i = 0; i < 32; i++) {
        sif_sregs[i] = 0;
    }
    sif_system_handlers[0].f = (void (*)(void *, void *))sif_cmd_change_addr_handler;
    sif_system_handlers[1].f = (void (*)(void *, void *))sif_cmd_set_sreg_handler;
    sif_system_handlers[0].arg = &sif_cmd_data;
    sif_system_handlers[1].arg = &sif_cmd_data;
    enable_interrupts();
    flush_cache(0);
    if (HW_REG(DMA_STATUS) & DMA_STATUS_FROM_IOP) {
        HW_REG(DMA_STATUS) = DMA_STATUS_FROM_IOP;
    }
    if (!(HW_REG(DMA_FROM_IOP_CONTROL) & DMA_BUSY)) {
        sce_sif_set_dchain();
    }
    sif_cmd_dmac_handler_id = add_dmac_handler(DMA_CHANNEL_FROM_IOP, sif_cmd_intr_handler, 0);
    enable_dmac_atomic(DMA_CHANNEL_FROM_IOP);
    sif_cmd_data.iopbuf = ((int (*)(unsigned))sce_sif_get_reg)(SIF_SYSREG_SUBADDR);
    if (sif_cmd_data.iopbuf != 0) {
        sif_init_packet.data = sif_cmd_receive_buffer;
        sceSifSendCmd(SIF_CMD_CHANGE_SADDR, (int)&sif_init_packet, 0x14, 0, 0, 0);
        return;
    }
    do {
    } while (!(sce_sif_get_reg(SIF_REG_SMFLAG) & SIF_STAT_CMDINIT));
    sif_cmd_data.iopbuf = sce_sif_get_reg(SIF_REG_SUBADDR);
    sce_sif_set_reg(SIF_SYSREG_SUBADDR, sif_cmd_data.iopbuf);
    sce_sif_set_reg(SIF_SYSREG_MAINADDR, (int)&sif_cmd_data);
    sif_init_packet.data = sif_cmd_receive_buffer;
    sif_init_packet.opt = 0;
    sceSifSendCmd(SIF_CMD_INIT_CMD, (int)&sif_init_packet, 0x14, 0, 0, 0);
}

extern int sif_cmd_dmac_handler_id;
extern int sif_cmd_init_done;

extern int disable_dmac_atomic(int);
extern int remove_dmac_handler(int, int);

/* sceSifExitCmd: takes the SIF command interrupt away and marks the layer as not set up. */
void sceSifExitCmd(void) {
    disable_dmac_atomic(0x5);
    remove_dmac_handler(0x5, sif_cmd_dmac_handler_id);
    sif_cmd_init_done = 0;
}

extern int sif_cmd_data_sys_handlers NOT_SDA;
extern int sif_cmd_data_usr_handlers NOT_SDA;

/* Sets the handler of command CID: in sif_cmd_data_usr_handlers for CID >= 0, else in sif_cmd_data_sys_handlers.
   KEPT: as in sceSifRemoveCmdHandler, the table goes in the variable of the first argument, which puts the base in
   $a0 as in retail. */
void sceSifAddCmdHandler(int cid, int handler, int handler_arg) {
    int off = cid << 3;
    if (cid < 0) {
        cid = sif_cmd_data_sys_handlers;
    } else {
        cid = sif_cmd_data_usr_handlers;
    }
    off += cid;
    *(int *)(off + 0) = handler;
    *(int *)(off + 4) = handler_arg;
}

/* sceSifRemoveCmdHandler: clears the handler of command N (system commands have the top bit set). */
void sceSifRemoveCmdHandler(int cid) {
    int offset = cid << 3;
    if (cid < 0) {
        cid = sif_cmd_data_sys_handlers;
    } else {
        cid = sif_cmd_data_usr_handlers;
    }
    offset += cid;
    *(int *)offset = 0;
}

typedef struct {
    u32 f0 : 8;
    u32 f0_8 : 24;
    u32 f4;
    u32 f8;
} SifCmd;
typedef struct {
    u32 f0;
    u32 f4;
    u32 f8;
    u32 fC;
} SifDma;
extern u32 sif_command_dma_destination[];
extern void sceSifWriteBackDCache(void *addr, s32 size);
extern s32 sce_sif_set_dma();
extern s32 i_sce_sif_set_dma();

/* _sceSifSendCmd: what sceSifSendCmd and isceSifSendCmd do. Sends a command of 16 to 112 bytes to the IOP, after a
   block of data if dst_size is not 0. mode 1: called in an interrupt; 4: write the block back from the cache first.
   Returns the DMA id, 0 when the size is wrong.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/sdk/rpc/sce_sif_send_cmd.c, _sceSifSendCmd. */
s32 sif_send_cmd_common(u32 packet, s32 mode, SifCmd *cmd, s32 size, u32 src, u32 dst, s32 dst_size) {
    SifDma tags[2];
    s32 num;
    register u32 mode44;
    register u32 addr0;

    if ((u32)(size - 0x10) >= 0x61) {
        return 0;
    }
    num = 0;
    if (dst_size > 0) {
        cmd->f0_8 = dst_size;
        tags[0].f0 = src;
        tags[0].f4 = dst;
        cmd->f4 = dst;
        tags[0].f8 = dst_size;
        tags[0].fC = 0;
        num = 1;
        if (mode & 4) {
            sceSifWriteBackDCache(src, dst_size);
        }
    } else {
        cmd->f4 = 0;
        cmd->f0_8 = 0;
    }
    addr0 = sif_command_dma_destination[0];
    tags[num].f0 = (u32)cmd;
    tags[num].f4 = addr0;
    tags[num].f8 = size;
    cmd->f0 = size;
    cmd->f8 = packet;
    tags[num].fC = 0x44;
    sceSifWriteBackDCache(cmd, size);
    num++;
    if (mode & 1) {
        return i_sce_sif_set_dma(tags, num);
    }
    return sce_sif_set_dma(tags, num);
}

/* sceSifSendCmd: sends command CID to the IOP, with an optional block of data sent ahead of it. Returns the DMA id. */

int sceSifSendCmd(int cid, int packet, int packet_size, int src_extra, int dest_extra, int size_extra) {
    return sif_send_cmd_common(cid, 0, packet, packet_size, src_extra, dest_extra, size_extra);
}

/* isceSifSendCmd: sceSifSendCmd for interrupt handlers. */
int isceSifSendCmd(int cid, int packet, int packet_size, int src_extra, int dest_extra, int size_extra) {
    return sif_send_cmd_common(cid, 0x1, packet, packet_size, src_extra, dest_extra, size_extra);
}

ASM_FUNC("asm/handwritten/core_text", func_0011AC48);

ASM_FUNC("asm/handwritten/core_text", func_0011AD70);

/*
 * The last word of sceSifWriteBackDCache (hand-written): a bare
 * `jr $31` whose delay slot is the next object's first instruction. The SDK's
 * libkernl.a gives the function 176 bytes in sifcmd.o (0x11AD70..0x11AE20),
 * this word included, after its own `last:` label's `jr $31; nop`
 * (docs/game/asm-classification.md).
 */
ASM_FUNC("asm/handwritten/core_text", func_0011AE1C);


extern int RpcCommandState NOT_SDA;
extern char sif_rpc_request_packets[];
extern char sif_rpc_reply_packets[];
extern char sif_rpc_client_table[];
extern SifRpcData sif_rpc_data_d __asm__("D_00156900");
extern int disable_interrupts(void); /* DI */
extern void enable_interrupts(void); /* EI */
extern void sceSifInitCmd(void); /* sceSifInitCmd */

extern int sce_sif_set_reg(int, int); /* sceSifSetReg */
extern void sif_rpc_request_end(struct SifRpcEndPacket *);
extern void sif_rpc_request_bind(void *, void *);
extern void sif_rpc_request_call(void *, void *);
extern void sif_rpc_request_rdata(void *, void *);

/* sceSifInitRpc: once, set up the RPC tables and command handlers. Unless
   SIF_SYSREG_RPCINIT is set already, then tell the IOP (SIF_CMD_INIT_CMD),
   wait for its answer and set that register. Adapted from
   Lombyte's project (GPL-3.0) for PAL. */
void sceSifInitRpc(int mode) {
    int *packet;

    disable_interrupts();
    if (RpcCommandState) {
        enable_interrupts();
        return;
    }
    RpcCommandState = 1;
    enable_interrupts();
    sceSifInitCmd();
    disable_interrupts();
    sif_rpc_data_d.pkt_table = (void *)((unsigned int)sif_rpc_request_packets | UNCACHED_SEGMENT);
    sif_rpc_data_d.pkt_table_len = 32;
    sif_rpc_data_d.unk_0C = 0;
    sif_rpc_data_d.unk_10 = 0;
    sif_rpc_data_d.rdata_table = (void *)((unsigned int)sif_rpc_reply_packets | UNCACHED_SEGMENT);
    sif_rpc_data_d.rdata_table_len = 32;
    sif_rpc_data_d.client_table = (void *)((unsigned int)sif_rpc_client_table | UNCACHED_SEGMENT);
    sif_rpc_data_d.client_table_len = 32;
    sif_rpc_data_d.rdata_table_idx = 0;
    sif_rpc_data_d.pid = 1;
    sceSifAddCmdHandler(SIF_CMD_RPC_END, (int)sif_rpc_request_end, (int)&sif_rpc_data_d);
    sceSifAddCmdHandler(SIF_CMD_RPC_BIND, (int)sif_rpc_request_bind, (int)&sif_rpc_data_d);
    sceSifAddCmdHandler(SIF_CMD_RPC_CALL, (int)sif_rpc_request_call, (int)&sif_rpc_data_d);
    sceSifAddCmdHandler(SIF_CMD_RPC_RDATA, (int)sif_rpc_request_rdata, (int)&sif_rpc_data_d);
    enable_interrupts();
    if (sce_sif_get_reg(SIF_SYSREG_RPCINIT)) {
        return;
    }
    packet = (int *)(sif_rpc_request_packets + 64);
    packet[3] = 1;
    sceSifSendCmd(SIF_CMD_INIT_CMD, (int)packet, 16, 0, 0, 0);
    while (sceSifGetSreg(0) == 0) {
    }
    sce_sif_set_reg(SIF_SYSREG_RPCINIT, 1);
}

extern void sceSifExitCmd(void);

/* sceSifExitRpc: stops the RPC layer. */
void sceSifExitRpc(void) {
    sceSifExitCmd();
    RpcCommandState = 0;
}

extern int disable_interrupts(void);
extern void enable_interrupts(void);

/* _rpc_get_packet: takes a free packet of the table, with interrupts off, and gives it the next id. When the
   count wraps and the id is 1, the id after it is 3. Returns 0 when every packet is in use. I is set after
   the interrupt call, and ID has an assignment in each arm, as in retail. */
void *get_available_rpc_packet(void *rpc_data) {
    SifRpcData *a = rpc_data;
    int n;
    struct SifRpcPacket *p;
    int i;
    int id;
    int v;

    disable_interrupts();
    n = a->pkt_table_len;
    i = 0;
    p = a->pkt_table;
    while (i < n) {
        if ((p->flags & 1) == 0) {
            p->flags = (i << 16) | 5;
            v = a->pid + 1;
            a->pid = v;
            if (v == 1) {
                a->pid = v + 1;
                id = 1;
            } else {
                id = v;
            }
            p->packet_address = (s32)p;
            p->request_id = id;
            enable_interrupts();
            return p;
        }
        i++;
        p++;
    }
    enable_interrupts();
    return 0;
}

/* Gives an RPC packet back to its table. */
void sif_rpc_free_packet(void *packet) {
    struct SifRpcPacket *self = packet;
    unsigned int flags = self->flags;
    self->request_id = 0;
    self->flags = flags & ~1u;
}

/* _rpc_get_fpacket: the next reply packet of the ring. */
void *sif_rpc_get_fpacket(void *rpc_data) {
    SifRpcData *p = rpc_data;
    int i = p->rdata_table_idx % p->rdata_table_len;
    struct SifRpcPacket *s = p->rdata_table + i;
    p->rdata_table_idx = i + 1;
    return s;
}

extern int i_signal_semaphore(int);

/* _request_end: SIF command handler for the end of a call or a bind. For a call (0x8000000A) runs the client's end
   callback; for a bind stores the server and its buffers in the client. Then wakes the thread that waits,
   if any, and frees the packet. The third case shares the default's body, as retail's test order needs. */
void sif_rpc_request_end(struct SifRpcEndPacket *p) {
    struct SifRpcClient *o;
    int h;

    switch (p->command) {
        case SIF_CMD_RPC_CALL:
            o = p->client;
            if (o->end_callback != 0) {
                /* KEPT: end_argument read as a plain int, not volatile */
                ((void (*)(int))o->end_callback)(*(int *)&o->end_argument);
                o = p->client;
            }
            break;
        case SIF_CMD_RPC_BIND:
            o = p->client;
            o->server = p->server;
            o->server_buffer = p->buffer;
            o->server_cbuffer = p->cbuffer;
            break;
        case SIF_CMD_RPC_RDATA:
        default:
            o = p->client;
            break;
    }
    h = o->semaphore_id;
    if (h >= 0) {
        i_signal_semaphore(h);
    }
    sif_rpc_free_packet((void *)o->packet);
    o->packet = 0;
}

/* _request_rdata: SIF command handler for a request of the IOP to read EE memory (0x8000000C). Sends the block back
   together with the end command. */
void sif_rpc_request_rdata(void *rdata, void *data) {
    int *r = (int *)rdata;
    int *rend = (int *)sif_rpc_get_fpacket(data);
    int pkt_addr = r[5];
    int recvbuf = r[7];

    rend[5] = pkt_addr;
    rend[7] = recvbuf;
    rend[8] = 0x8000000C;
    isceSifSendCmd(SIF_CMD_RPC_END, (int)rend, 0x40, r[8], r[9], r[10]);
}

/* Finds the RPC server with id KEY in the queues of ARG1. */
void *sif_rpc_search_svdata(int key, void *rpc_data) {
    struct SifQueueData *outer = ((SifRpcData *)rpc_data)->active_queue;
    while (outer != 0) {
        struct SifServeData *inner = outer->link;
        while (inner != 0) {
            if (inner->command == key) {
                return inner;
            }
            inner = inner->link;
        }
        outer = outer->next;
    }
    return 0;
}

/* _request_bind: SIF command handler for a bind from the IOP. Looks the server up by id and answers with
   its address and buffers, or zeros when there is none. Same fields as in ps2sdk's _request_bind. */
void sif_rpc_request_bind(void *bind, void *data) {
    int *b = (int *)bind;
    int *rend = (int *)sif_rpc_get_fpacket(data);
    int pkt_addr = b[5];
    int cd = b[7];
    int *sd;

    rend[7] = cd;
    rend[5] = pkt_addr;
    rend[8] = SIF_CMD_RPC_BIND;
    sd = (int *)sif_rpc_search_svdata(b[8], data);
    if (sd == 0) {
        rend[9] = 0;
        rend[10] = 0;
        rend[11] = 0;
    } else {
        rend[9] = (int)sd;
        rend[10] = sd[2];
        rend[11] = sd[5];
    }
    isceSifSendCmd(SIF_CMD_RPC_END, (int)rend, 0x40, 0, 0, 0);
}

extern char sif_rpc_data[];
extern int create_semaphore(void *); /* CreateSema */

extern int wait_semaphore(int); /* WaitSema */

/* sceSifBindRpc: connects a client to the server of that id on the IOP. It waits for the answer, but not with
   SIF_RPC_M_NOWAIT; client->server is still 0 after it when there is no such server yet. Returns less than 0 when
   nothing was sent.
   Adapted from Lombyte's project (GPL-3.0) for PAL. */
int sceSifBindRpc(void *client, int server_id, int mode) {
    struct SifRpcClient *cd = client;
    int sema_param[6];
    int sema;
    struct SifRpcPacket *packet;

    cd->command = 0;
    cd->server = 0;
    packet = (struct SifRpcPacket *)get_available_rpc_packet(sif_rpc_data);
    if (packet == 0) {
        return -1;
    }
    /* KEPT: written as plain words; volatile stores are scheduled differently. */
    *(s32 *)&cd->request_id = packet->request_id;
    *(s32 *)&cd->packet = (int)packet;
    packet->rpc_number = server_id;
    packet->packet_address = (int)packet;
    packet->client = (int)cd;
    if (mode & SIF_RPC_M_NOWAIT) {
        goto no_wait;
    }
    sema_param[1] = 1;
    sema_param[2] = 0;
    sema = create_semaphore(sema_param);
    cd->semaphore_id = sema;
    if (sema >= 0) {
        goto send;
    }
    sif_rpc_free_packet(packet);
    return -3;
send:
    if (sceSifSendCmd(SIF_CMD_RPC_BIND, (int)packet, sizeof(struct SifRpcPacket), 0, 0, 0) != 0) {
        goto wait;
    }
    sif_rpc_free_packet(packet);
    delete_semaphore(cd->semaphore_id);
    return -2;
wait:
    wait_semaphore(cd->semaphore_id);
    delete_semaphore(cd->semaphore_id);
    return 0;
no_wait:
    cd->semaphore_id = -1;
    if (sceSifSendCmd(SIF_CMD_RPC_BIND, (int)packet, sizeof(struct SifRpcPacket), 0, 0, 0) != 0) {
        return 0;
    }
    sif_rpc_free_packet(packet);
    return -2;
}

extern void iWakeupThread(int thread_id);

/* _request_call: SIF command handler for a call from the IOP (0x8000000A). Puts the request at the end of its server's
   queue, fills in the server's fields (client, call number, buffers and sizes) and wakes the thread that serves the
   queue, unless it is at work already. Same fields as in ps2sdk's _request_call. */
void sif_rpc_request_call(void *request, void *data) {
    int *req = (int *)request;
    int *sd = (int *)req[13];
    int *base = (int *)sd[16];

    if (base[3] == 0) {
        base[3] = (int)sd;
    } else {
        int *end = (int *)base[4];
        end[15] = (int)sd;
    }
    base[4] = (int)sd;
    {
        int pkt_addr = req[5];
        int client = req[7];
        sd[8] = pkt_addr;
        sd[7] = client;
    }
    sd[9] = req[8];
    sd[3] = req[9];
    sd[10] = req[10];
    sd[11] = req[11];
    sd[12] = req[12];
    sd[13] = req[4];

    if (base[0] < 0 || base[1] != 0)
        return;
    iWakeupThread(base[0]);
}
extern s32 create_semaphore();
extern s32 wait_semaphore();
extern s32 sceSifSendCmd();

extern s32 func_0011B4C8_r(struct SifRpcClient *client, s32 rpc_number, s32 mode, s32 send_buf, s32 send_size,
                           s32 recv_buf, s32 recv_size, s32 end_func, s32 end_data) __asm__("func_0011B4C8");
/* sceSifCallRpc: sends call RPC_NUMBER to the server of CLIENT; waits for the answer unless MODE asks not to.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/sdk/rpc/sce_sif_call_rpc.c, sceSifCallRpc. */
s32 func_0011B4C8_r(struct SifRpcClient *client, s32 rpc_number, s32 mode, s32 send_buf, s32 send_size, s32 recv_buf,
                    s32 recv_size, s32 end_func, s32 end_data) {
    s32 semaphore_parameters[6];
    struct SifRpcPacket *packet;
    s32 semaphore_id;
    s32 skip_cache_writeback;
    s32 request_id;
    s32 allocation_failure_result;
    packet = get_available_rpc_packet(&sif_rpc_data_d);
    allocation_failure_result = -1;
    if (packet == 0) {
        return allocation_failure_result;
    }
    request_id = packet->request_id;
    skip_cache_writeback = mode & 2;
    client->end_argument = end_data;
    client->packet = (s32)packet;
    client->request_id = request_id;
    client->end_callback = end_func;
    packet->rpc_number = rpc_number;
    packet->send_size = send_size;
    packet->receive_address = recv_buf;
    packet->receive_size = recv_size;
    packet->packet_address = (s32)packet;
    packet->server = client->server;
    packet->client = (s32)client;
    if (!skip_cache_writeback) {
        if (send_buf == recv_buf) {
            sceSifWriteBackDCache((void *)send_buf, (send_size >= recv_size) ? (send_size) : (recv_size));
        } else {
            if (send_size > 0) {
                sceSifWriteBackDCache((void *)send_buf, send_size);
            }
            if (recv_size > 0) {
                sceSifWriteBackDCache((void *)recv_buf, recv_size);
            }
        }
    }
    if (mode & SIF_RPC_M_NOWAIT) {
        if (end_func == 0) {
            packet->completion_mode = 0;
        } else {
            packet->completion_mode = 1;
        }
        client->semaphore_id = -1;
        if (sceSifSendCmd(SIF_CMD_RPC_CALL, packet, 0x40, send_buf, client->server_buffer, send_size) != 0) {
            return 0;
        } else {
            sif_rpc_free_packet(packet);
            return -2;
        }
    } else {
        semaphore_parameters[1] = 1;
        semaphore_parameters[2] = 0;
        semaphore_id = create_semaphore(semaphore_parameters);
        client->semaphore_id = semaphore_id;
        if (semaphore_id < 0) {
            sif_rpc_free_packet(packet);
            return -3;
        }
        packet->completion_mode = 1;
        if (sceSifSendCmd(SIF_CMD_RPC_CALL, packet, 0x40, send_buf, client->server_buffer, send_size) == 0) {
            delete_semaphore(client->semaphore_id);
            sif_rpc_free_packet(packet);
            return -2;
        }
        wait_semaphore(client->semaphore_id);
        delete_semaphore(client->semaphore_id);
        return 0;
    }
}

/* sceSifCheckStatRpc: 1 while the client's last call is still running: its packet is in use and still has the id of
   that call. */
int sce_sif_check_stat_rpc(void *client) {
    struct SifRpcClient *p = client;
    struct SifRpcPacket *q = (struct SifRpcPacket *)p->packet;

    if (q == 0 || p->request_id != q->request_id || !(q->flags & 1)) {
        return 0;
    }
    return 1;
}

LINKER_REMNANT("asm/remnants/core_text", func_0011B6F8);

extern int create_semaphore(void *);
extern int fio_iob_sema;
extern int fio_async_table_sema;

/* Makes the two semaphores of the file layer once: for the table of open files and for the calls that do not wait. */
void fs_iob_sema_make(void) {
    int buf[8];
    if (fio_iob_sema == -1) {
        buf[2] = 1;
        buf[1] = 1;
        buf[5] = 0;
        fio_iob_sema = create_semaphore(buf);
        fio_async_table_sema = create_semaphore(buf);
    }
}

/* An open file: the IOP's handle for it. */
struct SifFileSlot {
    s32 fd; /* 0x00: the IOP's handle */
    s32 flags; /* 0x04: 0: free */
    s32 reserved8;
    s32 reservedC;
};
extern struct SifFileSlot fio_iob[32];

/* new_iob: takes the first free entry of the table of 32 open files, under its semaphore. 0 when all are in use. */
struct SifFileSlot *fs_new_iob(void) {
    struct SifFileSlot *p;

    fs_iob_sema_make();
    wait_semaphore(fio_iob_sema);
    for (p = fio_iob; p < fio_iob + 32; p++) {
        if (p->flags == 0) {
            p->flags = 0x10000000;
            signal_semaphore(fio_iob_sema);
            return p;
        }
    }
    signal_semaphore(fio_iob_sema);
    return 0;
}

/* get_iob: the entry of open file FD, 0 when FD is out of range. */
struct SifFileSlot *fs_get_iob(unsigned int fd) {
    struct SifFileSlot *ret;
    fs_iob_sema_make();
    wait_semaphore(fio_iob_sema);
    if (fd >= 32) {
        signal_semaphore(fio_iob_sema);
        return 0;
    }
    ret = &fio_iob[fd];
    signal_semaphore(fio_iob_sema);
    return ret;
}

typedef struct {
    s32 v;
} __attribute__((packed)) Word;

typedef struct {
    Word ret;
    Word func;
    Word dest;
    Word size;
} FsRcvHead;

typedef struct {
    void *dest;
} __attribute__((packed)) FsRcvPtr;

typedef struct {
    Word dest;
    Word size;
} FsRcvBuf;

typedef struct {
    s32 n1;
    s32 n2;
    u8 *d1;
    u8 *d2;
    u8 buf1[64];
    u8 buf2[64];
} FsRcvRead;

typedef struct {
    u8 b[324];
} __attribute__((packed)) FsDirent;

typedef struct {
    u8 b[64];
} __attribute__((packed)) FsStat;

/* What the IOP sends back for a directory entry, and for a stat: where it goes, then the record */
typedef struct {
    u8 head[0x14];
    FsRcvPtr dest;
    union {
        FsDirent entry;
        FsStat stat;
    } record;
} __attribute__((packed)) FsRcvRecord;

extern volatile s32 fio_async_semas[];
extern u32 sif_file_completion_bank_index[];
extern s32 fs_double_buffered[];
extern u8 fs_receive_buffers[];
extern void *libc_memcpy(void *, const void *, u32);

/* Called when the IOP is done with a file call: copies the result to the caller, and what the call gives back. For a
   read that is only its two ends that are not 64-byte aligned, which the IOP sent apart. Then it signals `ret`, the
   semaphore of the call; a negative one is of a call that nobody waits for, and only its place in the list is freed. */
void fs_receive_handler(s32 *arg) {
    FsRcvHead h;
    FsRcvHead *src;
    FsRcvBuf *bs;
    union {
        FsRcvPtr p;
        FsRcvBuf b;
    } u;
    FsRcvRead *r;
    u8 *pkt;
    u8 *base;
    u8 *d;
    u32 *bank = sif_file_completion_bank_index;
    s32 idx;
    s32 i;
    s64 ret;
    u32 n;
    u32 addr;

    idx = fs_double_buffered[0] != 0 ? arg[3] : 0;
    *bank = idx;
    base = fs_receive_buffers;
    addr = (u32)base;
    addr += (u32)idx * 0x440;
    pkt = (u8 *)(addr | UNCACHED_SEGMENT);
    src = (FsRcvHead *)pkt;
    h.ret = src->ret;
    h.func = src->func;
    h.dest = src->dest;
    h.size = src->size;
    if (h.ret.v >= 0) {
        libc_memcpy((void *)h.dest.v, pkt + 0x10, h.size.v);
    }
    switch (h.func.v) {
        case FIO_READ:
            r = (FsRcvRead *)(pkt + 0x14);
            if (r->n1 > 0) {
                d = r->d1;
                for (i = 0; i < r->n1; i++) {
                    d[i] = r->buf1[i];
                }
            }
            if (r->n2 > 0) {
                d = r->d2;
                for (i = 0; i < r->n2; i++) {
                    d[i] = r->buf2[i];
                }
            }
            break;
        case FIO_DREAD:
            u.p = ((FsRcvRecord *)pkt)->dest;
            *(FsDirent *)u.p.dest = ((FsRcvRecord *)pkt)->record.entry;
            break;
        case FIO_GETSTAT:
            u.p = ((FsRcvRecord *)pkt)->dest;
            *(FsStat *)u.p.dest = ((FsRcvRecord *)pkt)->record.stat;
            break;
        case FIO_DEVCTL:
        case FIO_READLINK:
        case FIO_IOCTL2:
            bs = (FsRcvBuf *)(pkt + 0x14);
            u.b.dest = bs->dest;
            u.b.size = bs->size;
            n = u.b.size.v;
            if (n > 1024) {
                u.b.size.v = 1024;
                n = 1024;
            }
            libc_memcpy((void *)u.b.dest.v, pkt + 0x1C, n);
            break;
    }
    if (h.ret.v < 0) {
        u32 semaphore = 0u - (u32)h.ret.v;
        ret = (s32)semaphore;
        h.ret.v = (s32)semaphore;
        for (i = 0; i < 32; i++) {
            if (((s32 *)fio_async_semas)[i] == ret) {
                fio_async_semas[i] = -1;
                break;
            }
        }
        return;
    }
    i_signal_semaphore(h.ret.v);
}

extern int fio_wait_sema;
extern int create_semaphore(void *);

/* Makes the file call semaphore once. */
void fs_call_sema_init(void) {
    int buf[8];
    if (fio_wait_sema == -1) {
        buf[5] = 0;
        buf[2] = 1;
        buf[1] = 1;
        fio_wait_sema = create_semaphore(buf);
    }
}

extern void fs_call_sema_init(void);
extern int fio_wait_sema NOT_SDA;

/* Waits for the file call semaphore. */
int fs_call_sema_wait(void) {
    fs_call_sema_init();
    wait_semaphore(fio_wait_sema);
    return 0;
}

/* Gives the semaphore of the file calls back. */
void fs_call_sema_signal(void) {
    signal_semaphore(fio_wait_sema);
}

ASM_FUNC("asm/handwritten/core_text", func_0011BC80);

/* A callback of the file layer and its argument. */
struct RpcCb {
    void (*cb)(void *);
    void *data;
};
extern struct RpcCb fs_user_callback;
extern char fs_receive_interrupt_handler_data[];
extern struct SifRpcClient fio_rpc_client;
extern char fio_rpc_result[];
extern char *fs_init_completion_buffer_addresses[];
extern char FsResetBuffer[];
extern int FsResetState;
extern void fs_receive_handler();
extern void fs_user_callback_handler();

struct W4 {
    char b[4];
};
/* sceFsInit: connects to the IOP's file server (FILE_SERVER) once: installs the two command handlers, clears
   the table of open files and asks for the server's version (function 0xFF), where 2 means that it uses two buffers.
   Returns 0, -1 when the bind failed and -0x10001 when the call failed. */
s32 sceFsInit(void) {
    s32 r, i;
    struct SifFileSlot *p;
    struct W4 w;
    s32 *q;

    struct RpcCb *rq = &fs_user_callback;
    sceSifInitRpc(0);
    fs_user_callback.cb = 0;
    rq->data = 0;
    r = disable_interrupts();
    sceSifAddCmdHandler(0x80000011, (int)fs_receive_handler, (int)fs_receive_interrupt_handler_data);
    sceSifAddCmdHandler(0x80000013, (int)fs_user_callback_handler, (int)rq);
    if (r != 0) {
        enable_interrupts();
    }
    for (;;) {
        r = sceSifBindRpc(&fio_rpc_client, FILE_SERVER, 0);
        if (r < 0) {
            return -1;
        }
        if (fio_rpc_client.server != 0) {
            break;
        }
        for (i = 0x100000; i != -1; i--) {
        }
    }
    fs_iob_sema_make();
    wait_semaphore(fio_iob_sema);
    for (p = fio_iob; p < fio_iob + 32; p++) {
        p->flags = 0;
    }
    signal_semaphore(fio_iob_sema);
    fs_init_completion_buffer_addresses[0] = fs_receive_buffers;
    fs_init_completion_buffer_addresses[1] = fs_receive_buffers + 0x440;
    r = sif_call_rpc(&fio_rpc_client, FIO_INIT, 0, fs_init_completion_buffer_addresses, 8, fio_rpc_result, 8, 0, 0);
    if (r < 0) {
        return (s32)0xFFFEFFFF;
    }
    *(struct W4 *)FsResetBuffer = *(struct W4 *)((u32)fio_rpc_result | UNCACHED_SEGMENT);
    w = *(struct W4 *)((u32)(fio_rpc_result + 4) | UNCACHED_SEGMENT);
    fs_double_buffered[0] = (*(s32 *)&w == 2);
    FsResetState = 1;
    return 0;
}

extern char FsResetBuffer[];
extern int server_version_record_address;

/* 1 when the file server's version (FsResetBuffer) is neither this library's nor the one in its version record, and
   those two differ as well. Four characters are compared. */
int fs_version_mismatch(void) {
    char *buf = sif_lib_version_string;
    char *slot = FsResetBuffer;
    int r = 0;

    if (libc_memcmp(slot, buf, 4) != 0 && libc_memcmp(slot, server_version_record_address, 4) != 0) {
        r = libc_memcmp(buf, server_version_record_address, 4) != 0;
    }
    return r;
}

extern void libc_memset(void *, int, int);
extern int FsResetState;

/* Marks the file layer as not set up. */
int sce_fs_reset(void) {
    FsResetState = 0;
    libc_memset(FsResetBuffer, 0, 0x4);
    return 0;
}

typedef char *va_list_1BF80;
struct FsOpenRequest {
    s32 completion_semaphore;
    void *result;
    s32 result_size;
    s32 flags;
    s32 mode;
    char path[1024];
    s32 slot;
};
extern s32 FsResetState_r[] __asm__("D_0012FD94");
extern s32 fio_iob_sema_r[] __asm__("D_0012FDA0");
extern struct FsOpenRequest fs_rpc_send_buffer_r __asm__("D_00156980");
extern u8 fio_rpc_result_r[] __asm__("D_001575C0");
extern struct SifFileSlot fio_iob_r[] __asm__("D_00157E80");
extern u8 fio_rpc_client_r[] __asm__("D_00158080");
extern s32 create_semaphore_r(SemaParam *) __asm__("func_00118C70");
extern s32 delete_semaphore_r2(s32) __asm__("func_00118C80");
extern s32 fs_call_sema_signal_r(void) __asm__("func_0011BC70");
extern s32 signal_semaphore(s32);
extern s32 wait_semaphore(s32);
extern s32 fs_call_sema_wait_r(s32) __asm__("func_0011BC40");
extern s32 fs_version_mismatch(void);
extern s32 sceFsInit(void);
extern s32 sif_call_rpc(void *, s32, s32, void *, s32, void *, s32, void *, void *);

/* sceOpen: opens a file on the IOP and waits for it. Returns a descriptor, or less than 0 for an error.
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/sdk/library/sceopen.c, sceOpen. */
s32 sceOpen(const u8 *path, s32 flags, ...) {
    SemaParam semaphore_parameters;
    va_list_1BF80 arguments;
    s32 result;
    s32 path_index;
    s32 slot_mutex;
    s32 mode;
    s32 completion_semaphore;
    s32 slot_index;
    s32 return_value;
    struct SifFileSlot *file_slot;
    struct FsOpenRequest *request;

    request = &fs_rpc_send_buffer_r;
    /* The six remaining EE argument registers occupy eight bytes each. */
    arguments = __builtin_next_arg(flags) - 0x30;
    fs_call_sema_wait_r(0);
    if (FsResetState_r[0] == 0) {
        sceFsInit();
    }
    if (fs_version_mismatch() != 0) {
        fs_call_sema_signal_r();
        return -0x10004;
    }
    file_slot = fs_new_iob();
    if (file_slot == 0) {
        fs_call_sema_signal_r();
        return -0x13;
    }
    mode = *(s32 *)arguments;
    for (path_index = 0; path_index < 1024; path_index++) {
        if ((request->path[path_index] = path[path_index]) == 0) {
            break;
        }
    }
    if (path_index == 1024) {
        request->path[1023] = 0;
    }
    slot_index = file_slot - fio_iob_r;
    request->flags = (s32)(flags & 0x6FFFFFFF);
    request->mode = mode;
    semaphore_parameters.max_count = 1;
    request->slot = slot_index;
    semaphore_parameters.init_count = 0;
    semaphore_parameters.option = 0;
    completion_semaphore = create_semaphore_r(&semaphore_parameters);
    request->result = &result;
    request->completion_semaphore = completion_semaphore;
    request->result_size = 4;
    if (sif_call_rpc(fio_rpc_client_r, FIO_OPEN, 0, &fs_rpc_send_buffer_r, 0x418, fio_rpc_result_r, 4, 0, 0) < 0) {
        delete_semaphore_r2(completion_semaphore);
        fs_call_sema_signal_r();
        return -0xB;
    }
    return_value = *(u32 *)((u32)fio_rpc_result_r | UNCACHED_SEGMENT);
    fs_call_sema_signal_r();
    if (return_value == 0) {
        delete_semaphore_r2(completion_semaphore);
        return -0xB;
    }
    wait_semaphore(completion_semaphore);
    delete_semaphore_r2(completion_semaphore);
    if (result < 0) {
        wait_semaphore(fio_iob_sema_r[0]);
        file_slot->flags = 0;
        signal_semaphore(fio_iob_sema_r[0]);
        return result;
    }
    return_value = slot_index;
    wait_semaphore(fio_iob_sema_r[0]);
    slot_mutex = fio_iob_sema_r[0];
    file_slot->fd = result;
    file_slot->flags = (s32)(file_slot->flags | flags);
    signal_semaphore(slot_mutex);
    return return_value;
}


typedef struct {
    int sema;
    int result;
    int size;
    int handle;
    int slot;
} CloseState;

extern CloseState fs_rpc_send_buffer;
extern char fio_rpc_result[];
extern int wait_semaphore(int);
extern int sif_call_rpc();
extern int fs_call_sema_wait_arg(int) __asm__("func_0011BC40");

/* sceClose: close a SIF file handle, adapted from Lombyte's project (GPL-3.0) for PAL. */
int sceClose(unsigned int fd) {
    SemaParam sema;
    int result;
    int sid;
    int rpcResult;
    struct SifFileSlot *iob;
    CloseState *state = &fs_rpc_send_buffer;

    iob = fs_get_iob(fd);
    fs_call_sema_wait_arg(1);
    if (FsResetState == 0) {
        fs_call_sema_signal();
        return -1;
    }
    if (iob == 0 || iob->flags == 0) {
        fs_call_sema_signal();
        return -9;
    }
    state->handle = iob->fd;
    sema.max_count = 1;
    state->slot = iob - fio_iob;
    sema.init_count = 0;
    sema.option = 0;
    sid = create_semaphore(&sema);
    state->sema = sid;
    state->result = (int)&result;
    state->size = 4;
    rpcResult = sif_call_rpc(&fio_rpc_client, FIO_CLOSE, 0, state, 0x14, fio_rpc_result, 4, 0, 0);
    if (rpcResult < 0) {
        delete_semaphore(sid);
        fs_call_sema_signal();
        return -11;
    }
    iob->flags = 0;
    rpcResult = *(int *)((unsigned int)fio_rpc_result | UNCACHED_SEGMENT);
    fs_call_sema_signal();
    if (rpcResult == 0) {
        delete_semaphore(sid);
        return -11;
    }
    wait_semaphore(sid);
    delete_semaphore(sid);
    if (result < 0) {
        return result;
    }
    return 0;
}

struct FsSeekRequest {
    s32 completion_semaphore;
    void *result;
    s32 result_size;
    s32 fd;
    s32 offset;
    s32 origin;
    s32 slot;
};
extern struct FsSeekRequest fs_rpc_send_buffer_r2 __asm__("D_00156980");
extern volatile s32 fio_async_semas[];
extern s32 fio_async_table_sema_r[] __asm__("D_0012FDA4");
struct SifClient {
    u8 pad[40];
};
extern struct SifClient fio_rpc_client_r2 __asm__("D_00158080");
extern s32 fs_call_sema_wait_r2(s32) __asm__("func_0011BC40");
extern s32 fs_call_sema_signal_r2(void) __asm__("func_0011BC70");
extern s32 create_semaphore_r2(SemaParam *) __asm__("func_00118C70");
extern s32 delete_semaphore_r3(s32) __asm__("func_00118C80");

/* sceLseek: moves the position in an open file, and waits for it. Returns the answer of the IOP, or 0 at once if the
   file was opened not to wait (flag 0x8000).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py:
   src/sdk/library/sce_lseek.c, sceLseek. */
s32 sceLseek(s32 fd, s32 offset, s32 origin) {
    struct FsSeekRequest *request;
    struct SifFileSlot *file_slot;
    SemaParam semaphore_parameters;
    s32 result;
    s32 flags;
    s32 completion_semaphore;
    s32 async_index;
    volatile s32 *async_slot;
    s32 rpc_result;

    request = &fs_rpc_send_buffer_r2;
    file_slot = fs_get_iob(fd);
    fs_call_sema_wait_r2(4);
    if (FsResetState_r[0] == 0) {
        fs_call_sema_signal_r2();
        return -1;
    }
    if (file_slot == 0 || (flags = file_slot->flags) == 0) {
        fs_call_sema_signal_r2();
        return -9;
    }
    request->fd = file_slot->fd;
    request->offset = offset;
    request->origin = origin;
    request->slot = file_slot - fio_iob_r;
    semaphore_parameters.max_count = 1;
    semaphore_parameters.init_count = 0;
    semaphore_parameters.option = 0;
    completion_semaphore = create_semaphore_r2(&semaphore_parameters);
    request->result = &result;
    request->result_size = 4;
    fs_rpc_send_buffer_r2.completion_semaphore = completion_semaphore;
    if ((s16)flags & 0x8000) {
        wait_semaphore(fio_async_table_sema_r[0]);
        for (async_index = 0; async_index < 32; async_index++) {
            volatile s32 *async_semaphores = fio_async_semas;

            async_slot = async_semaphores + async_index;
            if (*async_slot == -1) {
                *async_slot = request->completion_semaphore;
                request->completion_semaphore = -request->completion_semaphore;
                break;
            }
        }
        signal_semaphore(fio_async_table_sema_r[0]);
    }
    if (sif_call_rpc(&fio_rpc_client_r2, FIO_LSEEK, 0, &fs_rpc_send_buffer_r2, 0x1C, fio_rpc_result_r, 4, 0, 0) < 0) {
        delete_semaphore_r3(completion_semaphore);
        fs_call_sema_signal_r2();
        return -11;
    }
    rpc_result = *(s32 *)((u32)fio_rpc_result_r | UNCACHED_SEGMENT);
    fs_call_sema_signal_r2();
    if (rpc_result == 0) {
        delete_semaphore_r3(completion_semaphore);
        return -11;
    }
    if (flags & 0x8000) {
        delete_semaphore_r3(completion_semaphore);
        return 0;
    }
    wait_semaphore(completion_semaphore);
    delete_semaphore_r3(completion_semaphore);
    return result;
}

struct FsReadRequest {
    s32 completion_semaphore;
    void *result;
    s32 result_size;
    s32 fd;
    void *buffer;
    s32 length;
    s32 reserved18;
    s32 slot;
};
extern struct FsReadRequest fs_rpc_send_buffer_r3 __asm__("D_00156980");
extern s32 fs_call_sema_wait_r3(s32) __asm__("func_0011BC40");
extern s32 fs_call_sema_signal_r3(void) __asm__("func_0011BC70");
extern s32 create_semaphore_r3(SemaParam *) __asm__("func_00118C70");
extern s32 delete_semaphore_r4(s32) __asm__("func_00118C80");
extern void sceSifWriteBackDCache(void *, s32);

/* sceRead: reads from an open file, and waits for it. Returns the answer of the IOP, or 0 at once if the file was
   opened not to wait (flag 0x8000).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/sdk/library/sceRead.c, sceRead. */
s32 sceRead(s32 fd, void *buffer, s32 length) {
    struct FsReadRequest *request;
    struct SifFileSlot *file_slot;
    SemaParam semaphore_parameters;
    s32 result;
    s32 flags;
    s32 completion_semaphore;
    s32 async_index;
    volatile s32 *async_slot;
    s32 rpc_result;

    request = &fs_rpc_send_buffer_r3;
    file_slot = fs_get_iob(fd);
    fs_call_sema_wait_r3(2);
    if (FsResetState_r[0] == 0) {
        fs_call_sema_signal_r3();
        return -1;
    }
    if (file_slot == 0 || (flags = file_slot->flags) == 0) {
        fs_call_sema_signal_r3();
        return -9;
    }
    request->fd = file_slot->fd;
    semaphore_parameters.max_count = 1;
    request->slot = file_slot - fio_iob_r;
    request->buffer = buffer;
    request->length = length;
    semaphore_parameters.init_count = 0;
    semaphore_parameters.option = 0;
    completion_semaphore = create_semaphore_r3(&semaphore_parameters);
    request->result = &result;
    request->result_size = 4;
    fs_rpc_send_buffer_r3.completion_semaphore = completion_semaphore;
    if ((s16)flags & 0x8000) {
        wait_semaphore(fio_async_table_sema_r[0]);
        for (async_index = 0; async_index < 32; async_index++) {
            volatile s32 *async_semaphores = fio_async_semas;

            async_slot = async_semaphores + async_index;
            if (*async_slot == -1) {
                *async_slot = request->completion_semaphore;
                request->completion_semaphore = -request->completion_semaphore;
                break;
            }
        }
        signal_semaphore(fio_async_table_sema_r[0]);
    }
    if (!(flags & 0x20000000)) {
        sceSifWriteBackDCache(buffer, length);
    }
    sceSifWriteBackDCache(request, 0x20);
    if (sif_call_rpc(&fio_rpc_client_r2, FIO_READ, 0, &fs_rpc_send_buffer_r3, 0x20, fio_rpc_result_r, 4, 0, 0) < 0) {
        delete_semaphore_r4(completion_semaphore);
        fs_call_sema_signal_r3();
        return -11;
    }
    rpc_result = *(s32 *)((u32)fio_rpc_result_r | UNCACHED_SEGMENT);
    fs_call_sema_signal_r3();
    if (rpc_result == 0) {
        delete_semaphore_r4(completion_semaphore);
        return -11;
    }
    if (flags & 0x8000) {
        delete_semaphore_r4(completion_semaphore);
        return 0;
    }
    wait_semaphore(completion_semaphore);
    delete_semaphore_r4(completion_semaphore);
    return result;
}

struct FsWriteRequest {
    s32 completion_semaphore;
    void *result;
    s32 result_size;
    s32 fd;
    void *buffer;
    s32 length;
    s32 prefix_length;
    u8 prefix[16];
    s32 slot;
};
extern struct FsWriteRequest fs_rpc_send_buffer_r4 __asm__("D_00156980");
extern s32 fs_call_sema_wait_r4(s32) __asm__("func_0011BC40");
extern s32 fs_call_sema_signal_r4(void) __asm__("func_0011BC70");
extern s32 create_semaphore_r4(SemaParam *) __asm__("func_00118C70");
extern s32 delete_semaphore_r5(s32) __asm__("func_00118C80");
extern s32 wait_semaphore(s32);
extern void sceSifWriteBackDCache(void *, s32);
extern s32 sif_call_rpc(void *, s32, s32, void *, s32, void *, s32, void *, void *);

/* sceWrite: writes to an open file, and waits for it. Returns the answer of the IOP, or 0 at once if the file was
   opened not to wait (flag 0x8000).
   Adapted from Lombyte's project (GPL-3.0) for PAL by OpenRAC's tools/port.py: src/sdk/library/scewrite.c, sceWrite. */
s32 sceWrite(s32 fd, u8 *buffer, s32 length) {
    struct FsWriteRequest *request;
    struct SifFileSlot *file_slot;
    SemaParam semaphore_parameters;
    s32 result;
    s32 flags;
    s32 completion_semaphore;
    s32 async_index;
    volatile s32 *async_slot;
    s32 rpc_result;
    s32 prefix_length;
    s32 prefix_index;
    u32 previous_block_address;

    request = &fs_rpc_send_buffer_r4;
    file_slot = fs_get_iob(fd);
    fs_call_sema_wait_r4(3);
    if (FsResetState_r[0] == 0) {
        fs_call_sema_signal_r4();
        return -1;
    }
    if (file_slot == 0 || (flags = file_slot->flags) == 0) {
        fs_call_sema_signal_r4();
        return -9;
    }
    request->fd = file_slot->fd;
    semaphore_parameters.max_count = 1;
    request->slot = file_slot - fio_iob_r;
    request->length = length;
    request->buffer = buffer;
    semaphore_parameters.init_count = 0;
    semaphore_parameters.option = 0;
    completion_semaphore = create_semaphore_r4(&semaphore_parameters);
    request->result = &result;
    request->result_size = 4;
    fs_rpc_send_buffer_r4.completion_semaphore = completion_semaphore;
    if ((s16)flags & 0x8000) {
        wait_semaphore(fio_async_table_sema_r[0]);
        for (async_index = 0; async_index < 32; async_index++) {
            volatile s32 *async_semaphores = fio_async_semas;

            async_slot = async_semaphores + async_index;
            if (*async_slot == -1) {
                *async_slot = request->completion_semaphore;
                request->completion_semaphore = -request->completion_semaphore;
                break;
            }
        }
        signal_semaphore(fio_async_table_sema_r[0]);
    }
    if (((u32)buffer & 0xF) == 0) {
        prefix_length = 0;
    } else {
        previous_block_address = (u32)buffer - 0x10;
        prefix_length = (((u32)buffer >> 4) << 4) - previous_block_address;
    }
    if (length < prefix_length) {
        prefix_length = length;
    }
    if (!(flags & 0x20000000)) {
        sceSifWriteBackDCache(buffer, length);
    }
    buffer = (u8 *)((u32)buffer | UNCACHED_SEGMENT);
    request->prefix_length = prefix_length;
    for (prefix_index = 0; prefix_index < prefix_length; prefix_index++) {
        request->prefix[prefix_index] = buffer[prefix_index];
    }
    if (sif_call_rpc(&fio_rpc_client_r2, FIO_WRITE, 0, &fs_rpc_send_buffer_r4, 0x30, fio_rpc_result_r, 4, 0, 0) < 0) {
        delete_semaphore_r5(completion_semaphore);
        fs_call_sema_signal_r4();
        return -11;
    }
    rpc_result = *(s32 *)((u32)fio_rpc_result_r | UNCACHED_SEGMENT);
    fs_call_sema_signal_r4();
    if (rpc_result == 0) {
        delete_semaphore_r5(completion_semaphore);
        return -11;
    }
    if (flags & 0x8000) {
        delete_semaphore_r5(completion_semaphore);
        return 0;
    }
    wait_semaphore(completion_semaphore);
    delete_semaphore_r5(completion_semaphore);
    return result;
}

LINKER_REMNANT("asm/remnants/core_text", func_0011CAE0);

extern int sceSifBindRpc(void *, int, int);
extern struct SifRpcClient iop_heap_rpc_client;
extern int iop_heap_bind_state;

/* sceSifInitIopHeap: connects to the IOP's memory server (IOP_HEAP_SERVER), trying again until it answers. -1
   when the bind fails. Built with -fno-schedule-insns, which the rest of its object is not (config/func_cflags.txt;
   docs/build/build-fidelity.md, "Removed"). */
int sce_sif_init_iop_heap(void) {
    int k;
    int r;

    for (;;) {
        r = sceSifBindRpc(&iop_heap_rpc_client, IOP_HEAP_SERVER, 0);
        if (r < 0) {
            return -1;
        }
        if (iop_heap_rpc_client.server != 0) {
            iop_heap_bind_state = 0;
            break;
        }
        for (k = 0x100000; k != -1; k--) {
        }
    }
    return 0;
}

extern int iop_heap_rpc_reply;
extern int iop_heap_rpc_arg;

/* sceSifAllocIopHeap: takes SIZE bytes of IOP memory; returns the IOP address, 0 when it fails. */
int sce_sif_alloc_iop_heap(int size) {
    if (iop_heap_bind_state < 0) {
        return 0;
    }
    iop_heap_rpc_arg = size;
    if (sif_call_rpc(&iop_heap_rpc_client, 1, 0, &iop_heap_rpc_arg, 4, &iop_heap_rpc_reply, 4, 0, 0) >= 0) {
        return iop_heap_rpc_reply;
    } else {
        return 0;
    }
}

/* sceSifFreeIopHeap (the common part): gives IOP memory back; -1 when the call fails. Defined in the old style on
   purpose: sce_sif_free_iop_heap calls it without an argument, and the one it got itself is still in place. */
/* clang-format off */
int free_sif_system_memory(address)
int address;
{
    /* clang-format on */
    if (iop_heap_bind_state < 0) {
        return 0;
    }
    iop_heap_rpc_arg = address;
    if (sif_call_rpc(&iop_heap_rpc_client, 2, 0, &iop_heap_rpc_arg, 4, &iop_heap_rpc_reply, 4, 0, 0) >= 0) {
        return iop_heap_rpc_reply;
    } else {
        return -1;
    }
}

/* sceSifFreeIopHeap: gives back the IOP memory at its argument, which it hands on unseen. */
int sce_sif_free_iop_heap(void) {
    return free_sif_system_memory();
}

LINKER_REMNANT("asm/remnants/core_text", func_0011CCD0);
